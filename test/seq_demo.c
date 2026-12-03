/*
 * PC-Test des Sequencers: spielt alle Werks-Patterns aller Engine-Bänke mit
 * ihrem Sound und prüft auf hängende Stimmen. In die WAV-Datei kommen die
 * ersten zwei Patterns jeder Bank mit je 2 Durchläufen.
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

static int16_t *g_buf; static long g_n, g_cap; static double g_peak; static int g_store = 1;

static void run(double sec)
{
    long blocks = (long)(sec * SR / BLOCK);
    for (long b = 0; b < blocks; b++) {
        if (g_n + BLOCK > g_cap) { g_cap = g_cap ? g_cap * 2 : SR * 8; g_buf = realloc(g_buf, g_cap * 4); }
        seq_process(BLOCK);
        synth_render(g_buf + g_n * 2, BLOCK);
        for (int i = 0; i < BLOCK * 2; i++) { double a = fabs(g_buf[g_n * 2 + i] / 32768.0); if (a > g_peak) g_peak = a; }
        if (g_store) g_n += BLOCK;
    }
}

int main(int argc, char **argv)
{
    synth_init();
    seq_init();
    int bad = 0;
    int total = 0;
    for (int b = 0; b < NUM_ENGINES; b++)
    for (int k = 0; k < seq_factory_bank_count(b); k++) {
        seq_pattern_t p;
        if (!seq_factory_get(SEQ_INDEX(b, k), &p)) continue;
        total++;
        if (p.preset / PRESET_BANK_SIZE != b) { printf("FEHLER: %s hat einen Sound aus einer anderen Bank\n", p.name); bad++; }
        g_store = k < 2;
        preset_factory_apply(p.preset);
        seq_load(&p);
        seq_play(true);
        double bar = 60.0 / p.bpm * 4.0;
        run(bar * (g_store ? 2 : 1));
        seq_play(false);
        run(0.05);
        int hanging_now = synth_active_voices();
        /* Ausklingen abwarten: höchstens 45 s (Kirchenglocke 12 s, lange Releases, Ambient bis 30 s) */
        int v = 1;
        for (double t = 0; t < 45.0 && v; t += 1.0) { run(1.0); v = synth_active_voices(); }
        if (g_store || v)
            printf("%-16s %3d %-19s %3.0f BPM  Sound: %-18s  Stimmen nach Stop: %d, danach: %d%s\n", synth_engine_name(b), k + 1,
                   p.name, p.bpm, preset_factory_name(p.preset), hanging_now, v, v ? "  HÄNGT" : "");
        if (v) bad++;
        synth_panic(); run(0.05);
    }
    g_store = 1;
    printf("%d Patterns geprüft, %d auffällig\n", total, bad);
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
