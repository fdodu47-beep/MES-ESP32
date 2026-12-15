/*
 * PC-Test der Demo-Songs: spielt alle Songs wie im Gerät (Audio-Block 1 ms) und prüft Länge,
 * Noten (alle passen zu Split/Oktave), Pegel und gültigen Ausgang. Mit Ordner-Argument schreibt
 * er je Song eine WAV-Datei (Stereo, 48 kHz).
 *   gcc -O2 -DSYNTH_HOST -Imain test/demo_test.c main/demo.c main/synth.c main/eng_*.c main/seq.c \
 *       main/seq_factory.c main/presets_factory.c -lm -o demo_test
 *   ./demo_test [ordner]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "synth.h"
#include "seq.h"
#include "demo.h"

unsigned synth_host_bad(void);
#define SR SYNTH_SAMPLE_RATE
#define BLK 48

static void wav(const char *path, const int16_t *b, long n)
{
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return; }
    unsigned data = (unsigned)n * 4, v32; unsigned short v16;
    fwrite("RIFF", 1, 4, f); v32 = 36 + data; fwrite(&v32, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v32 = 16; fwrite(&v32, 4, 1, f); v16 = 1; fwrite(&v16, 2, 1, f); v16 = 2; fwrite(&v16, 2, 1, f);
    v32 = SR; fwrite(&v32, 4, 1, f); v32 = SR * 4; fwrite(&v32, 4, 1, f); v16 = 4; fwrite(&v16, 2, 1, f);
    v16 = 16; fwrite(&v16, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(b, 4, n, f); fclose(f);
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : NULL;
    extern int demo_host_mute;
    if (argc > 2) demo_host_mute = atoi(argv[2]);   /* Analyse: Spuren stumm schalten (Bitmaske) */
    int fail = 0;
    synth_init();
    seq_init();
    /* Ausgangszustand, der nach jedem Song wieder da sein muss */
    synth_set_param(P_ENGINE, ENG_FM);
    synth_set_param(P_CUTOFF + 2, 0.5f);
    float before[NUM_PARAMS], after[NUM_PARAMS];
    synth_get_all(before);

    for (int s = 0; s < demo_count(); s++) {
        long cap = (long)((demo_length(s) + 5) * SR), n = 0;
        int16_t *buf = calloc((size_t)cap, 4);
        if (!demo_start(s)) { printf("%s: Start fehlgeschlagen\n", demo_name(s)); return 1; }
        clock_t c0 = clock();
        long clip = 0;
        double sum = 0;
        int peak = 0, maxv = 0;
        double seg[64] = {0};
        while (demo_current() == s && n + BLK <= cap) {
            demo_process(BLK);
            synth_render(buf + n * 2, BLK);
            for (int i = 0; i < BLK * 2; i++) {
                int v = abs(buf[n * 2 + i]);
                if (v > peak) peak = v;
                if (v >= 32000) clip++;
                double x = buf[n * 2 + i] / 32768.0;
                sum += x * x;
                int k = (int)((n + i / 2) / (SR * 10));
                if (k < 64) seg[k] += x * x;
            }
            n += BLK;
            if (synth_active_voices() > maxv) maxv = synth_active_voices();
            if (demo_poll()) break;
        }
        double cpu = (double)(clock() - c0) / CLOCKS_PER_SEC, sec = (double)n / SR;
        int bad = demo_bad_notes();
        unsigned hb = synth_host_bad();
        printf("%-13s %-11s %5.1f s (soll %5.1f)  %5d Ereignisse  Pegel RMS %5.1f dBFS, Spitze %5.1f dBFS, %ld nahe Vollaussteuerung, "
               "PC-Rechenzeit %.2f x Echtzeit%s%s\n", demo_name(s), demo_genre(s), sec, demo_length(s), demo_event_count(),
               20 * log10(sqrt(sum / (n * 2.0)) + 1e-12), 20 * log10(peak / 32768.0 + 1e-12), clip, cpu / sec,
               bad ? "  FALSCHE NOTEN" : "", hb ? "  UNGÜLTIGER AUSGANG" : "");
        printf("   höchstens %d Stimmen; je 10 s (dBFS):", maxv);
        for (int k = 0; k < 64 && k * 10 < sec; k++) printf(" %.0f", 10 * log10(seg[k] / (SR * 20.0) + 1e-12));
        printf("\n");
        if (bad || hb || fabs(sec - demo_length(s)) > 1.0 || sec < 110 || sec > 185) fail = 1;
        if (dir) {
            char path[512];
            snprintf(path, sizeof(path), "%s/demo-%d.wav", dir, s + 1);
            wav(path, buf, n);
        }
        free(buf);
        /* nach dem Ende: voriger Klang wieder da */
        synth_get_all(after);
        if (memcmp(before, after, sizeof(before))) { printf("   Klang nach dem Demo nicht wiederhergestellt\n"); fail = 1; }
    }
    /* Abbruch mitten im Song */
    demo_start(0);
    for (int i = 0; i < 2000; i++) { demo_process(BLK); int16_t b[BLK * 2]; synth_render(b, BLK); }
    demo_stop();
    for (int i = 0; i < 10 && !demo_poll(); i++) { demo_process(BLK); int16_t b[BLK * 2]; synth_render(b, BLK); }
    synth_get_all(after);
    if (demo_current() != -1 || memcmp(before, after, sizeof(before))) { printf("Abbruch: Zustand falsch\n"); fail = 1; }
    printf(fail ? "FEHLER\n" : "OK\n");
    return fail;
}
