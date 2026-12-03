/*
 * PC-Demo: spielt eine Auswahl Werksklänge jeder Engine mit kurzen Phrasen
 * und schreibt alles in eine WAV-Datei (Stereo, 48 kHz).
 *   gcc -O2 -DSYNTH_HOST -Imain test/demo_sounds.c main/synth.c main/eng_*.c main/presets_factory.c -lm -o demo_sounds
 *   ./demo_sounds demo.wav [Klänge je Engine]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "synth.h"
#include "presets_factory.h"

#define SR SYNTH_SAMPLE_RATE
static int16_t *g_buf;
static long g_n, g_cap;

static void render(double sec)
{
    long blocks = (long)(sec * SR / 48);
    for (long b = 0; b < blocks; b++) {
        if (g_n + 48 > g_cap) { g_cap = g_cap ? g_cap * 2 : SR * 120; g_buf = realloc(g_buf, g_cap * 4); }
        synth_render(g_buf + g_n * 2, 48);
        g_n += 48;
    }
}
static void on(int n, int v) { synth_midi(0x90, n, v); }
static void off(int n) { synth_midi(0x80, n, 0); }

static void phrase_poly(void)
{
    static const int ch[4][4] = {{48, 55, 60, 64}, {45, 52, 57, 60}, {41, 48, 53, 57}, {43, 50, 55, 59}};
    for (int c = 0; c < 4; c++) {
        for (int i = 0; i < 4; i++) on(ch[c][i], 96);
        render(0.75);
        for (int i = 0; i < 4; i++) off(ch[c][i]);
        render(0.05);
    }
    render(1.2);
}
static void phrase_mono(void)
{
    static const int ln[16] = {36, 36, 48, 36, 39, 36, 46, 48, 36, 36, 51, 36, 43, 36, 46, 41};
    for (int r = 0; r < 2; r++)
        for (int i = 0; i < 16; i++) {
            on(ln[i], (i % 4 == 0) ? 120 : 90);
            render(0.09);
            if (i % 3 != 2) off(ln[i]);
            render(0.03);
            off(ln[i]);
        }
    render(0.8);
}
static void phrase_lead(void)
{
    static const int ln[8] = {60, 63, 67, 70, 72, 70, 67, 65};
    static const double du[8] = {0.25, 0.25, 0.25, 0.25, 0.5, 0.25, 0.25, 1.0};
    for (int i = 0; i < 8; i++) { on(ln[i], 100); render(du[i] * 0.9); off(ln[i]); render(du[i] * 0.1); }
    render(1.0);
}
static void phrase_drums(void)
{
    for (int bar = 0; bar < 2; bar++)
        for (int s = 0; s < 16; s++) {
            if (s % 4 == 0) on(36, 120);
            if (s == 4 || s == 12) on(38, 110);
            if (s % 2 == 0) on(42, 80);
            if (s == 14) on(46, 90);
            if (bar == 1 && s == 15) on(39, 110);
            render(0.118);
        }
    on(49, 110); render(1.2);
}
static void phrase_ambient(void)
{
    on(45, 90); on(52, 80);
    render(9.0);
    off(45); off(52);
    render(4.0);
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "demo.wav";
    int per = argc > 2 ? atoi(argv[2]) : 4;
    synth_init();
    for (int e = 0; e < NUM_ENGINES; e++) {
        int n = preset_factory_bank_count(e);
        for (int k = 0; k < per && n > 0; k++) {
            /* Auswahl über die Bank verteilt: Platz 2, dann aus den erzeugten Klängen, zuletzt ein experimenteller */
            int slot = k == 0 ? 1 : k == per - 1 ? n - 1 - (e * 7) % 12 : 16 + (k * 37 + e * 11) % (n - 30);
            int idx = PRESET_INDEX(e, slot);
            preset_factory_apply(idx);
            render(0.05);
            printf("%-16s %3d %s\n", synth_engine_name(e), slot + 1, preset_factory_name(idx));
            if (e == ENG_DRUM) phrase_drums();
            else if (e == ENG_AMB) phrase_ambient();
            else if (e == ENG_MONO || e == ENG_ACID) phrase_mono();
            else if (e == ENG_CHIP && k % 2) phrase_lead();
            else if (k == 2) phrase_lead();
            else phrase_poly();
            synth_midi(0xB0, 123, 0);
            render(0.6);
        }
    }
    FILE *f = fopen(path, "wb");
    unsigned data = (unsigned)g_n * 4, v32; unsigned short v16;
    fwrite("RIFF", 1, 4, f); v32 = 36 + data; fwrite(&v32, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v32 = 16; fwrite(&v32, 4, 1, f); v16 = 1; fwrite(&v16, 2, 1, f); v16 = 2; fwrite(&v16, 2, 1, f);
    v32 = SR; fwrite(&v32, 4, 1, f); v32 = SR * 4; fwrite(&v32, 4, 1, f); v16 = 4; fwrite(&v16, 2, 1, f); v16 = 16; fwrite(&v16, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(g_buf, 4, g_n, f); fclose(f);
    return 0;
}
