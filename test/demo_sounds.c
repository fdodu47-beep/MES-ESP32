/*
 * PC-Demo (Hörprobe): spielt je Engine einige Werks-Patterns mit ihrem
 * passenden Werksklang über den Sequencer und schreibt alles in eine
 * WAV-Datei (Stereo, 48 kHz).
 *   gcc -O2 -DSYNTH_HOST -Imain test/demo_sounds.c main/synth.c main/eng_*.c main/seq.c \
 *       main/seq_factory.c main/presets_factory.c -lm -o demo_sounds
 *   ./demo_sounds demo.wav [Patterns je Engine]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "synth.h"
#include "presets_factory.h"
#include "seq.h"

#define SR SYNTH_SAMPLE_RATE
static int16_t *g_buf;
static long g_n, g_cap;

static void render(double sec)
{
    long blocks = (long)(sec * SR / 48);
    for (long b = 0; b < blocks; b++) {
        if (g_n + 48 > g_cap) { g_cap = g_cap ? g_cap * 2 : SR * 120; g_buf = realloc(g_buf, g_cap * 4); }
        seq_process(48);
        synth_render(g_buf + g_n * 2, 48);
        g_n += 48;
    }
}
int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "demo.wav";
    int per = argc > 2 ? atoi(argv[2]) : 4;
    synth_init();
    seq_init();
    for (int e = 0; e < NUM_ENGINES; e++) {
        int n = seq_factory_bank_count(e);
        for (int k = 0; k < per && n > 0; k++) {
            /* über die Bank verteilt: Platz 1, zwei aus der Mitte, zuletzt eines der experimentellen am Ende */
            int slot = k == 0 ? 0 : k == per - 1 ? n - 1 - (e * 5) % 8 : (k * n) / per + (e * 7) % 9;
            seq_pattern_t p;
            if (!seq_factory_get(SEQ_INDEX(e, slot), &p)) continue;
            preset_factory_apply(p.preset);
            render(0.05);
            seq_load(&p);
            printf("%-16s %3d %-19s %3.0f BPM  Sound: %s\n", synth_engine_name(e), slot + 1, p.name, p.bpm,
                   preset_factory_name(p.preset));
            seq_play(true);
            render(60.0 / p.bpm * 4.0 * (e == ENG_AMB ? 1.5 : 2.0));
            seq_play(false);
            render(e == ENG_AMB ? 5.0 : 1.2);
            synth_midi(0xB0, 123, 0);
            render(0.4);
            synth_panic();
            render(0.1);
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
