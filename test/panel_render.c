/*
 * PC-Test der Geräte-Oberfläche: rendert alle Seiten als Rohbild (RGB565).
 *   gcc -O2 -DSYNTH_HOST -I../main panel_render.c ../main/panel_ui.c ../main/gfx.c ../main/font_data.c \
 *       ../main/synth.c ../main/eng_*.c ../main/seq.c ../main/seq_factory.c ../main/presets_factory.c -lm -o panel_render
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "panel_ui.h"
#include "synth.h"
#include "seq.h"
#include "presets_factory.h"

static int s_pre = 2, s_pat = 0;
static bool load_preset(int s) { if (!preset_factory_apply(s)) return false; s_pre = s; return true; }
static int  cur_preset(void) { return s_pre; }
static bool preset_name(int s, char *b, int l) { const char *n = preset_factory_name(s); if (!n) return false; snprintf(b, l, "%s", n); return true; }
static bool load_pattern(int s) { seq_pattern_t p; if (!seq_factory_get(s, &p)) return false; seq_load(&p); s_pat = s; return true; }
static int  cur_pattern(void) { return s_pat; }
static bool pattern_name(int s, char *b, int l) { seq_pattern_t p; if (!seq_factory_get(s, &p)) return false; snprintf(b, l, "%s", p.name); return true; }

int main(int argc, char **argv)
{
    int w = 240, h = argc > 1 ? atoi(argv[1]) : 240;
    static uint16_t px[240 * 320];
    gfx_t g = { px, w, h };
    /* Startbild */
    panel_render_splash(&g, "0.0.0-test");
    { char fn[64]; snprintf(fn, sizeof(fn), "/tmp/panel_splash_%d.raw", h); FILE *f = fopen(fn, "wb"); fwrite(px, 2, w * h, f); fclose(f); }
    synth_init(); seq_init();
    panel_hooks_t hk = { load_preset, cur_preset, preset_name, load_pattern, cur_pattern, pattern_name, 128, 64 };
    panel_init(&hk);
    load_preset(2);
    seq_play(true);
    int16_t blk[96];
    for (int i = 0; i < 300; i++) { seq_process(48); synth_render(blk, 48); }   /* Sequencer laufen lassen */
    for (int pg = 0; pg < PANEL_PAGES; pg++) {
        panel_tick(10000 + pg * 10);
        panel_button(pg);
        if (pg == 1) panel_encoder(1, 2);        /* Cutoff gedreht → Hervorhebung */
        if (pg == 3) panel_encoder(7, 3);
        if (pg == 4) { panel_set_fine(true); panel_encoder(2, 1); }
        panel_tick(10000 + pg * 10 + 5);
        panel_render(&g);
        char fn[64]; snprintf(fn, sizeof(fn), "/tmp/panel_%d_%d.raw", h, pg);
        FILE *f = fopen(fn, "wb"); fwrite(px, 2, w * h, f); fclose(f);
        panel_set_fine(false);
    }
    /* Engine-Seiten 1-3 für jede Engine (Werkspreset der Engine) */
    int eng_preset[NUM_ENGINES];
    for (int e = 0; e < NUM_ENGINES; e++) eng_preset[e] = PRESET_INDEX(e, 1);
    for (int e = 0; e < NUM_ENGINES; e++) {
        load_preset(eng_preset[e]);
        for (int pg = 0; pg < 3; pg++) {
            panel_button(pg);
            panel_tick(30000 + e * 100 + pg * 10);
            panel_render(&g);
            char fn[64]; snprintf(fn, sizeof(fn), "/tmp/panel_%d_e%d_%d.raw", h, e, pg);
            FILE *f = fopen(fn, "wb"); fwrite(px, 2, w * h, f); fclose(f);
        }
    }
    load_preset(2);

    /* Meldung testen */
    panel_button(6); panel_tick(20000); panel_render(&g);
    char fm[64]; snprintf(fm, sizeof(fm), "/tmp/panel_msg_%d.raw", h); FILE *f = fopen(fm, "wb"); fwrite(px, 2, w * h, f); fclose(f);
    uint32_t leds[9]; panel_leds(leds);
    printf("LEDs: "); for (int i = 0; i < 9; i++) printf("%06X ", leds[i]); printf("\n");
    return 0;
}
