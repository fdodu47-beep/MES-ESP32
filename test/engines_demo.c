/*
 * PC-Test der Engines: spielt mit jeder Engine eine kurze Phrase, schreibt
 * alles in eine WAV-Datei und prüft Pegel, NaN, hängende Töne und Rechenzeit.
 *
 *   gcc -O2 -DSYNTH_HOST -Imain test/engines_demo.c main/synth.c main/eng_*.c -lm -o engines_demo
 *   ./engines_demo engines.wav
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "synth.h"

#define SR SYNTH_SAMPLE_RATE
#define BLOCK 48

static int16_t *g_buf; static long g_frames, g_cap;
static double g_peak; static long g_clips; static int g_bad;

static void render(double sec)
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

static void on(int n, int v) { synth_midi(0x90, n, v); }
static void off(int n) { synth_midi(0x80, n, 0); }

static void set(int id, float v) { synth_set_param(id, v); }

static void check(const char *name, long from)
{
    double sum = 0; long n = (g_frames - from) * 2;
    double pk = 0;
    for (long i = from * 2; i < g_frames * 2; i++) { double a = g_buf[i] / 32767.0; sum += a * a; if (fabs(a) > pk) pk = fabs(a); }
    double rms = sqrt(sum / (n ? n : 1));
    printf("%-11s Spitze %5.2f  RMS %5.3f (%5.1f dBFS)\n", name, pk, rms, 20 * log10(rms + 1e-9));
    if (pk < 0.05) { printf("  FEHLER: zu leise\n"); g_bad++; }
}

static void settle(void)
{
    synth_midi(0xB0, 123, 0);
    render(1.5);
    if (synth_active_voices()) { printf("  FEHLER: %d Stimmen hängen\n", synth_active_voices()); g_bad++; }
}

/* 16tel bei 126 BPM */
#define STEP (60.0 / 126.0 / 4.0)

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "engines.wav";
    synth_init();
    long t0;

    /* ---- Poly VA (Referenz) ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_VA);
    set(P_CUTOFF, 1200); set(P_AENV_R, 0.5f); set(P_CHORUS_MODE, 1);
    { int c[] = {48, 55, 60, 64};
      for (int i = 0; i < 4; i++) on(c[i], 100);
      render(1.2);
      for (int i = 0; i < 4; i++) off(c[i]);
      render(0.6); }
    check("Poly VA", t0); settle();

    /* ---- Mono 3-OSC: Lead mit Glide, dann Bass ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_MONO);
    set(M_CUTOFF, 900); set(M_EMPH, 0.45f); set(M_CONTOUR, 3); set(M_FD, 0.4f); set(M_FS, 0.4f);
    set(M_GLIDE_MODE, 2); set(M_GLIDE, 0.12f); set(M_O2_FREQ, 0.1f); set(M_MIX2, 0.9f);
    set(M_MODAMT, 0.25f); set(M_MOD_OSC, 1); set(M_O3_RANGE, 0); set(M_O3_FREQ, -1); set(M_DECAY_SW, 1); set(M_AD, 0.6f);
    set(P_DLY_MIX, 0.25f);
    { int mel[] = {60, 63, 67, 70, 72, 70, 67, 75};
      for (int i = 0; i < 8; i++) { on(mel[i], 100); render(0.3); if (i % 2) off(mel[i - 1]); }
      off(mel[7]); off(mel[6]); render(1.0); }
    set(M_O1_RANGE, 1); set(M_O2_RANGE, 0); set(M_GLIDE_MODE, 0); set(M_MODAMT, 0); set(M_CUTOFF, 300);
    set(M_EMPH, 0.6f); set(M_FS, 0); set(M_FD, 0.25f); set(P_DRIVE, 0.4f);
    { int b[] = {36, 36, 48, 36, 39, 36, 46, 43};
      for (int i = 0; i < 8; i++) { on(b[i], 110); render(STEP * 0.6); off(b[i]); render(STEP * 0.4 + STEP); } }
    check("Mono 3-OSC", t0); settle();

    /* ---- Acid Bass: 303-Pattern mit Accent und Slide ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_ACID);
    set(A_CUTOFF, 260); set(A_RESO, 0.82f); set(A_ENVMOD, 0.6f); set(A_DECAY, 0.4f); set(P_DRIVE, 0.3f);
    set(P_DLY_MIX, 0.2f);
    {   /* Note, Accent, Slide in den nächsten Schritt */
        struct { int n; int acc; int slide; } pat[16] = {
            {36,1,0},{36,0,0},{48,0,0},{36,0,1},{39,0,0},{36,1,0},{0,0,0},{46,0,1},
            {48,1,0},{36,0,0},{43,0,1},{41,0,0},{36,1,0},{48,0,0},{39,0,1},{51,1,0}};
        for (int rep = 0; rep < 2; rep++) {
            int prev = -1;
            for (int s = 0; s < 16; s++) {
                if (pat[s].n) on(pat[s].n, pat[s].acc ? 127 : 92);
                if (prev >= 0 && prev != pat[s].n) off(prev);     /* Slide: alte Note erst nach der neuen aus */
                prev = -1;
                if (!pat[s].n) { render(STEP); continue; }
                if (pat[s].slide) { render(STEP); prev = pat[s].n; }
                else { render(STEP * 0.55); off(pat[s].n); render(STEP * 0.45); }
            }
            if (prev >= 0) off(prev);
            set(A_CUTOFF, 520); set(A_RESO, 0.9f);
        }
    }
    check("Acid Bass", t0); settle();

    /* ---- Poly DCO: PWM-Pad und Brass ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_DCO);
    set(J_SAW, 0); set(J_PULSE, 1); set(J_PWM_SRC, 1); set(J_PW, 0.7f); set(J_LFO_RATE, 0.6f);
    set(J_SUB, 0.4f); set(J_A, 0.4f); set(J_R, 1.0f); set(J_S, 0.9f); set(J_CUTOFF, 1600); set(J_ENV, 0.1f);
    set(P_CHORUS_MODE, 2); set(P_CHORUS_MIX, 0.7f); set(P_REV_MIX, 0.25f); set(P_DLY_MIX, 0); set(P_DRIVE, 0);
    { int c1[] = {53, 57, 60, 64}, c2[] = {50, 53, 57, 60};
      for (int i = 0; i < 4; i++) on(c1[i], 90);
      render(1.6);
      for (int i = 0; i < 4; i++) { off(c1[i]); on(c2[i], 90); }
      render(1.6);
      for (int i = 0; i < 4; i++) off(c2[i]);
      render(1.0); }
    set(J_SAW, 1); set(J_PULSE, 0); set(J_SUB, 0); set(J_A, 0.03f); set(J_D, 0.5f); set(J_S, 0.6f); set(J_R, 0.3f);
    set(J_CUTOFF, 500); set(J_ENV, 0.55f); set(J_RESO, 0.2f); set(P_CHORUS_MODE, 1);
    { int ch[][3] = {{55, 60, 64}, {57, 60, 65}, {55, 59, 62}, {52, 55, 60}};
      for (int k = 0; k < 4; k++) {
          for (int i = 0; i < 3; i++) on(ch[k][i], 110);
          render(0.45);
          for (int i = 0; i < 3; i++) off(ch[k][i]);
          render(0.15);
      }
      render(0.8); }
    check("Poly DCO", t0); settle();

    /* ---- FM 4-OP: E-Piano (zwei Stapel, Modulatoren 1:1 und 14:1) ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_FM);
    set(FM_ALG, 4); set(FM_VELMOD, 0.7f); set(P_CHORUS_MODE, 1); set(P_CHORUS_MIX, 0.5f); set(P_REV_MIX, 0.2f);
    set(FM_OP(0, OP_LVL), 0.85f); set(FM_OP(0, OP_D), 2.5f); set(FM_OP(0, OP_S), 0); set(FM_OP(0, OP_R), 0.5f);
    set(FM_OP(1, OP_LVL), 0.45f); set(FM_OP(1, OP_D), 1.2f); set(FM_OP(1, OP_S), 0.1f);
    set(FM_OP(2, OP_LVL), 0.6f); set(FM_OP(2, OP_D), 2.0f); set(FM_OP(2, OP_S), 0); set(FM_OP(2, OP_R), 0.5f);
    set(FM_OP(3, OP_RATIO), 14); set(FM_OP(3, OP_LVL), 0.3f); set(FM_OP(3, OP_D), 0.25f); set(FM_OP(3, OP_S), 0);
    { int ch[][4] = {{48, 55, 64, 67}, {50, 57, 65, 69}, {52, 55, 64, 71}, {53, 57, 64, 72}};
      for (int k = 0; k < 4; k++) {
          for (int i = 0; i < 4; i++) on(ch[k][i], 70 + 12 * i);
          render(0.7);
          for (int i = 0; i < 4; i++) off(ch[k][i]);
          render(0.1);
      }
      render(0.8); }
    /* FM-Bass mit Feedback */
    set(FM_ALG, 0); set(FM_FB, 0.5f); set(P_CHORUS_MODE, 0); set(P_REV_MIX, 0);
    set(FM_OP(0, OP_RATIO), 0.5f); set(FM_OP(0, OP_D), 0.4f); set(FM_OP(0, OP_S), 0.5f); set(FM_OP(0, OP_R), 0.08f);
    set(FM_OP(1, OP_LVL), 0.5f); set(FM_OP(1, OP_D), 0.2f); set(FM_OP(1, OP_S), 0.15f);
    set(FM_OP(2, OP_LVL), 0.3f); set(FM_OP(3, OP_RATIO), 1); set(FM_OP(3, OP_LVL), 0.25f);
    { int b[] = {36, 36, 43, 36, 46, 36, 41, 43};
      for (int i = 0; i < 8; i++) { on(b[i], 110); render(STEP * 0.7); off(b[i]); render(STEP * 0.3 + STEP); } }
    check("FM 4-OP", t0); settle();

    /* ---- Drums: zwei Takte ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_DRUM);
    set(P_DLY_MIX, 0); set(P_REV_MIX, 0.1f);
    for (int bar = 0; bar < 2; bar++)
        for (int s = 0; s < 16; s++) {
            if (s % 4 == 0) on(36, s == 0 ? 127 : 100);
            if (s == 4 || s == 12) on(bar ? 39 : 38, 110);
            if (s % 2 == 0) on(42, s % 4 ? 80 : 100);
            if (s % 4 == 2) on(46, 90);
            if (bar == 1 && s >= 13) on(45 + (s - 13) * 3, 100);
            if (bar == 0 && s == 0) on(49, 100);
            if (s == 7 || s == 10) on(56, 90);
            if (s == 15) on(37, 90);
            render(STEP);
        }
    render(1.5);
    check("Drums", t0); settle();

    /* ---- String Machine: Akkorde mit Ensemble, dann mit Phaser ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_STR);
    set(P_REV_MIX, 0.25f); set(P_CHORUS_MODE, 0);
    { int c1[] = {41, 53, 57, 60, 65}, c2[] = {39, 51, 55, 58, 63};
      for (int pass = 0; pass < 2; pass++) {
          if (pass) { set(ST_PHASER, 1); set(ST_PH_RATE, 0.4f); }
          for (int i = 0; i < 5; i++) on(c1[i], 100);
          render(1.4);
          for (int i = 0; i < 5; i++) { off(c1[i]); on(c2[i], 100); }
          render(1.4);
          for (int i = 0; i < 5; i++) off(c2[i]);
          render(0.6);
      }
      render(1.0); }
    check("Strings", t0); settle();

    /* ---- Wavetable: Fläche mit wandernder Position ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_WT);
    set(WT_TABLE, 1); set(WT_ENV_POS, 0.8f); set(WT_MA, 1.5f); set(WT_MD, 2); set(WT_MS, 0.6f); set(WT_AA, 0.3f); set(WT_AR, 1.2f);
    set(P_REV_MIX, 0.3f); set(P_CHORUS_MODE, 1);
    { int c[] = {45, 52, 57, 60, 64};
      for (int i = 0; i < 5; i++) on(c[i], 100);
      render(2.5);
      for (int i = 0; i < 5; i++) off(c[i]);
      render(1.0); }
    set(WT_TABLE, 3); set(WT_POS, 0.1f); set(WT_ENV_POS, 0.7f); set(WT_MA, 0.001f); set(WT_MD, 0.4f); set(WT_MS, 0); set(WT_AA, 0.002f);
    set(WT_AD, 0.4f); set(WT_AS, 0.3f); set(WT_AR, 0.2f); set(P_CHORUS_MODE, 0);
    { int m[] = {48, 55, 60, 63, 67, 63, 60, 55};
      for (int i = 0; i < 8; i++) { on(m[i], 100); render(STEP * 0.8); off(m[i]); render(STEP * 1.2); } }
    check("Wavetable", t0); settle();

    /* ---- Macro Osc: alle 8 Modelle nacheinander ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_MACRO);
    set(P_REV_MIX, 0.2f);
    for (int m = 0; m < 8; m++) {
        set(MC_MODEL, m); set(MC_SUSTAIN, m % 2); set(MC_DECAY, 0.5f);
        on(48 + m * 2, 110); render(0.45); off(48 + m * 2); render(0.15);
    }
    render(0.6);
    check("Macro Osc", t0); settle();

    /* ---- Saiten & Mallets ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_PLUCK);
    for (int m = 0; m < 5; m++) {
        set(PL_MODEL, m); set(PL_DECAY, m == 3 ? 5.f : 2.f); set(PL_TREMOLO, m == 2 ? 0.6f : 0.f);
        int ar[] = {48, 55, 60, 64, 67};
        for (int i = 0; i < 5; i++) { on(ar[i] + (m == 3 ? 12 : 0), 100); render(0.16); off(ar[i] + (m == 3 ? 12 : 0)); }
        render(0.6);
    }
    render(0.6);
    check("Saiten", t0); settle();

    /* ---- Orgel: Akkorde, Rotor langsam → schnell ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_ORGAN);
    set(P_REV_MIX, 0.15f); set(OR_PERC, 2); set(P_DRIVE, 0.2f);
    { int c1[] = {48, 55, 60, 64, 67}, c2[] = {50, 57, 60, 65, 69};
      for (int i = 0; i < 5; i++) on(c1[i], 100);
      render(1.5);
      set(OR_LESLIE, 2);
      for (int i = 0; i < 5; i++) { off(c1[i]); on(c2[i], 100); }
      render(2.0);
      for (int i = 0; i < 5; i++) off(c2[i]);
      render(0.4); }
    set(P_DRIVE, 0);
    check("Orgel", t0); settle();

    /* ---- Chiptune: Arpeggio + Bass ---- */
    t0 = g_frames;
    set(P_ENGINE, ENG_CHIP);
    set(P_REV_MIX, 0); set(P_DLY_MIX, 0.2f); set(CH_ARP, 1); set(CH_PWM_DEPTH, 0.6f);
    { int c1[] = {60, 64, 67, 72}, c2[] = {57, 60, 64, 69};
      for (int i = 0; i < 4; i++) on(c1[i], 100);
      render(1.0);
      for (int i = 0; i < 4; i++) off(c1[i]);
      for (int i = 0; i < 4; i++) on(c2[i], 100);
      render(1.0);
      for (int i = 0; i < 4; i++) off(c2[i]);
      render(0.3); }
    set(CH_ARP, 0); set(CH_WAVE, 1); set(CH_BITS, 6);
    { int b[] = {36, 36, 48, 36, 43, 36, 46, 48};
      for (int i = 0; i < 8; i++) { on(b[i], 110); render(STEP * 0.6); off(b[i]); render(STEP * 0.4); } }
    set(P_DLY_MIX, 0);
    check("Chiptune", t0); settle();

    printf("Gesamt: Spitze %.2f, Samples an der Grenze: %ld\n", g_peak, g_clips);

    /* Rechenzeit je Engine bei voller Stimmenzahl */
    int16_t tmp[BLOCK * 2];
    for (int e = 0; e < NUM_ENGINES; e++) {
        set(P_ENGINE, e);
        synth_render(tmp, BLOCK);
        for (int n = 0; n < 8; n++) on(48 + n * 3, 100);
        if (e == ENG_MONO) { set(M_MODAMT, 0.5f); set(M_MOD_FLT, 1); set(M_MOD_OSC, 1); }
        if (e == ENG_FM) { set(FM_ALG, 0); set(FM_OP(2, OP_LVL), 0.5f); set(FM_OP(3, OP_LVL), 0.5f); set(FM_FB, 0.5f); }
        if (e == ENG_DRUM) { int dn[] = {36, 38, 39, 42, 45, 49, 56, 37}; for (int n = 0; n < 8; n++) on(dn[n], 100); }
        if (e == ENG_STR) { set(ST_PHASER, 1); for (int n = 0; n < 16; n++) on(40 + n * 2, 100); }
        if (e == ENG_ORGAN) { set(OR_LESLIE, 2); for (int n = 0; n < 12; n++) on(40 + n * 2, 100); for (int k = 0; k < 9; k++) set(OR_D1 + k, 8); }
        if (e == ENG_MACRO) set(MC_MODEL, 6);
        if (e == ENG_WT) set(WT_DETUNE, 10);
        clock_t c0 = clock();
        for (int i = 0; i < 10 * SR / BLOCK; i++) synth_render(tmp, BLOCK);
        double cpu = (double)(clock() - c0) / CLOCKS_PER_SEC;
        printf("Rechenzeit %-16s %.3f s für 10 s (%d Stimmen)\n", synth_engine_name(e), cpu, synth_active_voices());
        synth_midi(0xB0, 120, 0); synth_render(tmp, BLOCK);
    }

    /* WAV schreiben */
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return 1; }
    uint32_t data = g_frames * 4, v32; uint16_t v16;
    fwrite("RIFF", 1, 4, f); v32 = 36 + data; fwrite(&v32, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v32 = 16; fwrite(&v32, 4, 1, f); v16 = 1; fwrite(&v16, 2, 1, f); v16 = 2; fwrite(&v16, 2, 1, f);
    v32 = SR; fwrite(&v32, 4, 1, f); v32 = SR * 4; fwrite(&v32, 4, 1, f); v16 = 4; fwrite(&v16, 2, 1, f);
    v16 = 16; fwrite(&v16, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    fwrite(g_buf, 4, g_frames, f); fclose(f);
    printf("%.1f s -> %s\n", (double)g_frames / SR, path);
    if (g_bad) { printf("%d Fehler\n", g_bad); return 1; }
    return 0;
}
