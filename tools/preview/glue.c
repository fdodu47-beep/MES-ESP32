/* Schnittstelle der Klangerzeugung zur Browser-Vorschau (AudioWorklet) */
#include "synth.h"
#include "seq.h"
#include "presets_factory.h"

static int16_t s_out[512 * 2];

__attribute__((export_name("out_ptr"))) int16_t *out_ptr(void) { return s_out; }
__attribute__((export_name("init"))) void init(void) { synth_init(); seq_init(); }
__attribute__((export_name("render"))) void render(int frames)
{
    if (frames > 512) frames = 512;
    seq_process(frames);
    synth_render(s_out, frames);
}
__attribute__((export_name("seq_factory_load"))) int seq_factory_load(int i)
{
    seq_pattern_t p;
    if (!seq_factory_get(i, &p)) return 0;
    seq_load(&p);
    return 1;
}
