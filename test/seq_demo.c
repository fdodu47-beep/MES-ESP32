/*
 * PC-Test des Sequencers: spielt alle Beispiel-Patterns mit ihrem Sound je
 * 2 Durchläufe und schreibt eine WAV-Datei. Prüft auf hängende Stimmen.
 *
 *   gcc -O2 -DSYNTH_HOST -I../main seq_demo.c ../main/synth.c ../main/seq.c \
 *       ../main/seq_factory.c ../main/presets_factory.c -lm -o seq_demo
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "synth.h"
#include "seq.h"
#include "presets_factory.h"

#define SR SYNTH_SAMPLE_RATE
#define BLOCK 48

static int16_t *g_buf; static long g_n, g_cap; static double g_peak;

static void run(double sec)
{
    long blocks = (long)(sec * SR / BLOCK);
    for (long b = 0; b < blocks; b++) {
        if (g_n + BLOCK > g_cap) { g_cap = g_cap ? g_cap * 2 : SR * 8; g_buf = realloc(g_buf, g_cap * 4); }
        seq_process(BLOCK);
        synth_render(g_buf + g_n * 2, BLOCK);
        for (int i = 0; i < BLOCK * 2; i++) { double a = fabs(g_buf[g_n * 2 + i] / 32768.0); if (a > g_peak) g_peak = a; }
        g_n += BLOCK;
    }
}

int main(int argc, char **argv)
{
    synth_init();
    seq_init();
    int bad = 0;
    for (int i = 0; i < seq_factory_count(); i++) {
        seq_pattern_t p;
        seq_factory_get(i, &p);
        preset_factory_apply(p.preset);
        seq_load(&p);
        seq_play(true);
        double bar = 60.0 / p.bpm * 4.0;
        run(bar * 2);
        seq_play(false);
        run(0.05);
        int hanging_now = synth_active_voices();
        run(3.0);                                   /* Ausklingen */
        int v = synth_active_voices();
        printf("%-14s %3.0f BPM  Sound: %-12s  Stimmen nach Stop: %d, nach 3 s: %d\n",
               p.name, p.bpm, preset_factory_name(p.preset), hanging_now, v);
        if (v) bad++;
        synth_panic(); run(0.05);
    }
    const char *path = argc > 1 ? argv[1] : "seq_demo.wav";
    FILE *f = fopen(path, "wb");
    unsigned data = (unsigned)g_n * 4, v32; unsigned short v16;
    fwrite("RIFF", 1, 4, f); v32 = 36 + data; fwrite(&v32, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v32 = 16; fwrite(&v32, 4, 1, f); v16 = 1; fwrite(&v16, 2, 1, f); v16 = 2; fwrite(&v16, 2, 1, f);
    v32 = SR; fwrite(&v32, 4, 1, f); v32 = SR * 4; fwrite(&v32, 4, 1, f); v16 = 4; fwrite(&v16, 2, 1, f); v16 = 16; fwrite(&v16, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(g_buf, 4, g_n, f); fclose(f);
    printf("Demo: %.1f s, Spitzenpegel %.1f dBFS -> %s\n", (double)g_n / SR, 20 * log10(g_peak + 1e-9), path);
    return bad ? 2 : 0;
}
