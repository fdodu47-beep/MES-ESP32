/* Schnittstelle der Klangerzeugung zur Browser-Vorschau (AudioWorklet) */
#include "synth.h"
#include "seq.h"
#include "presets_factory.h"
#include "demo.h"

static int16_t s_out[512 * 2];

__attribute__((export_name("out_ptr"))) int16_t *out_ptr(void) { return s_out; }
__attribute__((export_name("init"))) void init(void) { synth_init(); seq_init(); }
__attribute__((export_name("render"))) void render(int frames)
{
    if (frames > 512) frames = 512;
    demo_process(frames);
    seq_process(frames);
    synth_set_tempo(seq_tempo());
    synth_render(s_out, frames);
    demo_poll();   /* Demo zu Ende: vorigen Klang wiederherstellen */
}
__attribute__((export_name("seq_factory_load"))) int seq_factory_load(int i)
{
    seq_pattern_t p;
    if (!seq_factory_get(i, &p)) return 0;
    seq_load(&p);
    return 1;
}

/* Spielhilfen: Arpeggiator und Layer/Split (Werte wie in perf.c) */
static synth_perf_t s_pf;
static float s_lb[NUM_PARAMS];
__attribute__((export_name("perf_init"))) void perf_init_(void) { synth_perf_defaults(&s_pf); synth_set_perf(&s_pf); }
__attribute__((export_name("perf_set"))) void perf_set_(int k, float v)
{
    int i = (int)(v + (v < 0 ? -0.5f : 0.5f));
    switch (k) {
    case 0: s_pf.arp_on = i != 0; break;      case 1: s_pf.arp_mode = (uint8_t)i; break;
    case 2: s_pf.arp_rate = (uint8_t)i; break; case 3: s_pf.arp_oct = (uint8_t)i; break;
    case 4: s_pf.arp_gate = v; break;          case 5: s_pf.arp_latch = i != 0; break;
    case 6: s_pf.layer_mode = (uint8_t)i; break; case 7: s_pf.split = (uint8_t)i; break;
    case 8: s_pf.layer_oct = (int8_t)i; break; case 9: s_pf.layer_level = v; break;
    case 10: synth_set_fx_off(i != 0); return;
    case 11: synth_set_reverb_lite(i != 0); return;
    case 12: synth_set_voice_limit(i); return;
    default: return;
    }
    synth_set_perf(&s_pf);
}
__attribute__((export_name("layer_ptr"))) float *layer_ptr(void) { return s_lb; }
__attribute__((export_name("layer_apply"))) void layer_apply(int on) { synth_set_layer_params(on ? s_lb : 0); }
__attribute__((export_name("layer_engine"))) int layer_engine(void) { return synth_layer_engine(); }
