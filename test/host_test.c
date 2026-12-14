/*
 * PC-Test der Synth-Engine: rendert eine kurze Demo in eine WAV-Datei und
 * prüft auf NaN, Übersteuerung und hängende Stimmen.
 *
 *   gcc -O2 -DSYNTH_HOST -I../main host_test.c ../main/synth.c -lm -o host_test
 *   ./host_test demo.wav
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "synth.h"
unsigned synth_host_bad(void);

#define SR SYNTH_SAMPLE_RATE
#define BLOCK 48

static void wr32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void wr16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }

static int16_t *g_buf; static long g_frames, g_cap;
static long g_clips; static double g_peak;

static void render_sec(double sec)
{
    long n = (long)(sec * SR / BLOCK) * BLOCK;
    if (g_frames + n > g_cap) { g_cap = (g_frames + n) * 2; g_buf = realloc(g_buf, g_cap * 4); }
    for (long i = 0; i < n; i += BLOCK) {
        int16_t *o = g_buf + (g_frames + i) * 2;
        synth_render(o, BLOCK);
        for (int j = 0; j < BLOCK * 2; j++) {
            double a = abs(o[j]) / 32767.0;
            if (a > g_peak) g_peak = a;
            if (a > 0.999) g_clips++;
        }
    }
    g_frames += n;
}

static void chord(const int *notes, int n, int vel, double hold, double after)
{
    for (int i = 0; i < n; i++) synth_midi(0x90, notes[i], vel);
    render_sec(hold);
    for (int i = 0; i < n; i++) synth_midi(0x80, notes[i], 0);
    render_sec(after);
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "demo.wav";
    synth_init();

    /* 1) Pad: Standardklang, Akkordfolge */
    synth_set_param(P_AENV_A, 0.25f); synth_set_param(P_AENV_R, 0.8f);
    synth_set_param(P_CUTOFF, 900); synth_set_param(P_FLT_ENV, 1.5f);
    synth_set_param(P_LFO_FILTER, 0.4f); synth_set_param(P_LFO_RATE, 0.4f);
    int c1[] = {48, 60, 63, 67}, c2[] = {44, 56, 60, 63}, c3[] = {46, 58, 62, 65};
    chord(c1, 4, 90, 1.4, 0.1); chord(c2, 4, 90, 1.4, 0.1); chord(c3, 4, 90, 1.6, 1.2);

    /* 2) Bass-Sequenz mit Resonanz */
    synth_reset_defaults();
    synth_set_param(P_OSC2_SEMI, -12); synth_set_param(P_AENV_S, 0.0f); synth_set_param(P_AENV_D, 0.25f);
    synth_set_param(P_CUTOFF, 250); synth_set_param(P_RESO, 0.75f); synth_set_param(P_FLT_ENV, 4.f);
    synth_set_param(P_FENV_D, 0.18f); synth_set_param(P_FENV_S, 0.f); synth_set_param(P_DLY_MIX, 0.15f);
    int seq[] = {36, 36, 48, 36, 39, 36, 43, 46};
    for (int r = 0; r < 2; r++)
        for (int i = 0; i < 8; i++) { synth_midi(0x90, seq[i], i % 2 ? 70 : 120); render_sec(0.12); synth_midi(0x80, seq[i], 0); render_sec(0.06); }
    render_sec(0.8);

    /* 3) Lead mit Vibrato (Modwheel), Pitchbend und Delay */
    synth_reset_defaults();
    synth_set_param(P_OSC1_WAVE, 1); synth_set_param(P_OSC2_WAVE, 0); synth_set_param(P_PW, 0.3f);
    synth_set_param(P_CUTOFF, 2500); synth_set_param(P_DLY_MIX, 0.4f); synth_set_param(P_DLY_FB, 0.5f);
    synth_midi(0xB0, 1, 100);
    int mel[] = {72, 74, 75, 79, 77, 75};
    for (int i = 0; i < 6; i++) { synth_midi(0x90, mel[i], 100); render_sec(0.28); synth_midi(0x80, mel[i], 0); render_sec(0.02); }
    synth_midi(0x90, 72, 100);
    for (int b = 0; b <= 16; b++) { int v = 8192 - b * 256; synth_midi(0xE0, v & 0x7F, v >> 7); render_sec(0.03); }
    synth_midi(0x80, 72, 0); synth_midi(0xE0, 0, 64); synth_midi(0xB0, 1, 0);
    render_sec(2.0);

    /* 4) Stresstest: 16 Noten gleichzeitig (Voice-Stealing), Rauschen, alle Filtertypen */
    synth_reset_defaults();
    synth_set_param(P_NOISE, 0.3f); synth_set_param(P_RESO, 1.0f);
    for (int t = 0; t < 3; t++) {
        synth_set_param(P_FLT_TYPE, t);
        for (int n = 40; n < 56; n++) synth_midi(0x90, n, 127);
        render_sec(0.4);
        synth_midi(0xB0, 123, 0);
        render_sec(0.6);
    }
    synth_panic(); render_sec(0.1);
    int hanging = synth_active_voices();

    /* 5) Stimmenlimit: bei 2 erklingen höchstens 2 Stimmen; Qualitätsstufe (1–2) liefert gültige Werte */
    int limit_bad = 0;
    int16_t tmp[BLOCK * 2];   /* nicht ins Demo aufnehmen */
    for (int e = 0; e < NUM_ENGINES; e++) {
        if (e == ENG_MONO || e == ENG_ACID || e == ENG_DRUM || e == ENG_AMB) continue;   /* mono bzw. Körner zählen mit */
        for (int lim = 2; lim >= 0; lim -= 2) {
            synth_reset_defaults();
            synth_set_param(P_ENGINE, e);
            synth_set_voice_limit(lim);
            for (int n = 48; n < 54; n++) synth_midi(0x90, n, 110);
            for (int b = 0; b < SR * 15 / 100 / BLOCK; b++) synth_render(tmp, BLOCK);
            int nv = synth_active_voices();
            if (lim == 2 && nv > 2) { printf("Stimmenlimit verletzt: Engine %d spielt %d Stimmen\n", e, nv); limit_bad++; }
            if (lim == 0 && nv < 3) { printf("Ohne Limit zu wenige Stimmen: Engine %d spielt %d\n", e, nv); limit_bad++; }
            synth_panic(); for (int b = 0; b < SR / 20 / BLOCK; b++) synth_render(tmp, BLOCK);
        }
    }
    synth_set_voice_limit(0);
    if (synth_host_bad()) { printf("Ungültige Werte im Signal: %u\n", synth_host_bad()); limit_bad++; }
    printf("Stimmenlimit: %s\n", limit_bad ? "FEHLER" : "OK");

    /* Laufzeitmessung: 8 Stimmen, 10 s Audio */
    synth_reset_defaults();
    for (int n = 48; n < 56; n++) synth_midi(0x90, n, 100);
    int16_t blk[BLOCK * 2];
    clock_t t0 = clock();
    for (int i = 0; i < 10 * SR / BLOCK; i++) synth_render(blk, BLOCK);
    double cpu = (double)(clock() - t0) / CLOCKS_PER_SEC;

    /* WAV schreiben */
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return 1; }
    uint32_t data = (uint32_t)g_frames * 4;
    fwrite("RIFF", 1, 4, f); wr32(f, 36 + data); fwrite("WAVEfmt ", 1, 8, f);
    wr32(f, 16); wr16(f, 1); wr16(f, 2); wr32(f, SR); wr32(f, SR * 4); wr16(f, 4); wr16(f, 16);
    fwrite("data", 1, 4, f); wr32(f, data); fwrite(g_buf, 4, g_frames, f); fclose(f);

    printf("Demo: %.1f s -> %s\n", (double)g_frames / SR, path);
    printf("Spitzenpegel: %.3f (%.1f dBFS), Samples an der Grenze: %ld\n", g_peak, 20 * log10(g_peak + 1e-12), g_clips);
    printf("Hängende Stimmen nach Panic: %d\n", hanging);
    printf("PC-Rechenzeit für 10 s mit 8 Stimmen: %.3f s (%.1f %% Echtzeit)\n", cpu, cpu * 10);
    return hanging ? 2 : limit_bad ? 3 : 0;
}
