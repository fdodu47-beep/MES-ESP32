/*
 * PC-Test: spielt jeden Werksklang kurz an und prüft Pegel, Übersteuerung und
 * hängende Töne. Optional WAV-Ausgabe aller Klänge hintereinander.
 *   gcc -O2 -DSYNTH_HOST -Imain test/presets_check.c main/synth.c main/eng_*.c main/presets_factory.c -lm -o presets_check
 *   ./presets_check [alle.wav]
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "synth.h"
#include "presets_factory.h"
unsigned synth_host_bad(void);

#define SR SYNTH_SAMPLE_RATE
#define BLOCK 48
static int16_t *g_buf; static long g_n, g_cap;

static int g_store = 1;
static double run(double sec, double *rms)
{
    long n = (long)(sec * SR / BLOCK);
    double pk = 0, sum = 0;
    for (long b = 0; b < n; b++) {
        if (g_n + BLOCK > g_cap) { g_cap = g_cap ? g_cap * 2 : SR * 60; g_buf = realloc(g_buf, g_cap * 4); }
        int16_t *o = g_buf + g_n * 2;
        synth_render(o, BLOCK);
        for (int i = 0; i < BLOCK * 2; i++) { double a = fabs(o[i] / 32768.0); if (a > pk) pk = a; sum += a * a; }
        if (g_store) g_n += BLOCK;
    }
    if (rms) *rms = sqrt(sum / (n * BLOCK * 2.0));
    return pk;
}

int main(int argc, char **argv)
{
    synth_init();
    int bad = 0;
    const char *only = getenv("MES_BANK");      /* optional: nur eine Bank prüfen (Engine-Nummer) */
    for (int b = 0; b < NUM_ENGINES; b++)
        if (!only || atoi(only) == b)
        for (int s = 0; s < preset_factory_bank_count(b); s++) {
            int idx = PRESET_INDEX(b, s);
            preset_factory_apply(idx);
            double rms, pk;
            if (b == ENG_DRUM) {
                int dn[] = {36, 42, 38, 42, 36, 46, 39, 49};
                pk = 0; rms = 0;
                for (int i = 0; i < 8; i++) { double r; synth_midi(0x90, dn[i], 110); double q = run(0.15, &r); if (q > pk) pk = q; rms += r * r / 8; }
                rms = sqrt(rms);
            } else if (b == ENG_AMB) {
                /* Ambient: lange Einschwingzeiten - erst nach dem Attack messen */
                synth_midi(0x90, 45, 100); synth_midi(0x90, 52, 90);
                g_store = 0; run(10.0, NULL); g_store = 1;
                pk = run(4.0, &rms);
                synth_midi(0x80, 45, 0); synth_midi(0x80, 52, 0);
            } else {
                int mono = (b == ENG_MONO || b == ENG_ACID);
                int ch[] = {48, 55, 60, 64};
                for (int i = 0; i < (mono ? 1 : 4); i++) synth_midi(0x90, ch[i], 100);
                pk = run(1.0, &rms);
                for (int i = 0; i < 4; i++) synth_midi(0x80, ch[i], 0);
            }
            double tail = run(0.6, NULL);
            if (tail > pk) pk = tail;
            synth_midi(0xB0, 123, 0);
            g_store = 0;
            run(b == ENG_AMB ? 45.0 : 20.0, NULL);   /* längste Ausklänge: Kirchenglocke 12 s, Ambient-Release bis 30 s */
            g_store = 1;
            int hang = synth_active_voices();
            const char *flag = synth_host_bad() ? "UNGÜLTIG" : pk > 0.97 ? "ZU LAUT" : pk < 0.04 ? "ZU LEISE" : hang ? "HÄNGT" : "";
            if (flag[0]) bad++;
            printf("%-16s %2d %-18s Spitze %4.2f  RMS %5.1f dB %s\n", synth_engine_name(b), s + 1, preset_factory_name(idx),
                   pk, 20 * log10(rms + 1e-9), flag);
            synth_midi(0xB0, 120, 0);
            run(0.05, NULL);
        }
    if (argc > 1) {
        FILE *f = fopen(argv[1], "wb");
        unsigned data = (unsigned)g_n * 4, v32; unsigned short v16;
        fwrite("RIFF", 1, 4, f); v32 = 36 + data; fwrite(&v32, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
        v32 = 16; fwrite(&v32, 4, 1, f); v16 = 1; fwrite(&v16, 2, 1, f); v16 = 2; fwrite(&v16, 2, 1, f);
        v32 = SR; fwrite(&v32, 4, 1, f); v32 = SR * 4; fwrite(&v32, 4, 1, f); v16 = 4; fwrite(&v16, 2, 1, f); v16 = 16; fwrite(&v16, 2, 1, f);
        fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(g_buf, 4, g_n, f); fclose(f);
    }
    printf("%d auffällige Klänge\n", bad);
    return bad ? 1 : 0;
}
