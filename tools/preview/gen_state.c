/* Erzeugt die Daten der Browser-Vorschau: Parameter je Engine, Werkspresets, Patterns (JSON) */
#include <stdio.h>
#include <string.h>
#include "synth.h"
#include "seq.h"
#include "demo.h"
#include "presets_factory.h"

static void str(const char *s) { putchar('"'); for (; s && *s; s++) { if (*s == '"' || *s == '\\') putchar('\\'); putchar(*s); } putchar('"'); }

static void def(const param_def_t *d)
{
    printf("{\"name\":"); str(d->name); printf(",\"label\":"); str(d->label); printf(",\"group\":"); str(d->group);
    printf(",\"unit\":"); str(d->unit);
    printf(",\"min\":%g,\"max\":%g,\"def\":%g,\"step\":%g,\"curve\":%d,\"opts\":", d->min, d->max, d->def, d->step, (int)d->curve);
    str(d->options ? d->options : ""); printf(",\"cc\":%d}", d->cc);
}

int main(void)
{
    synth_init();
    printf("{\"ebase\":%d,\"shared\":[", P_ENGINE_BASE);
    for (int i = 0; i < P_ENGINE_BASE; i++) { if (i) putchar(','); def(synth_param_def_for(0, i)); }
    printf("],\"engines\":[");
    for (int e = 0; e < NUM_ENGINES; e++) {
        printf("%s[", e ? "," : "");
        for (int i = P_ENGINE_BASE; i < NUM_PARAMS; i++) { if (i > P_ENGINE_BASE) putchar(','); def(synth_param_def_for(e, i)); }
        printf("]");
    }
    printf("],\"presets\":[");
    float v[NUM_PARAMS];
    int first = 1;
    for (int b = 0; b < NUM_ENGINES; b++)
        for (int s = 0; s < preset_factory_bank_count(b); s++) {
            int idx = PRESET_INDEX(b, s);
            preset_factory_values(idx, v);
            printf("%s{\"index\":%d,\"name\":", first ? "" : ",", idx); str(preset_factory_name(idx)); printf(",\"vals\":[");
            for (int k = 0; k < NUM_PARAMS; k++) printf("%s%g", k ? "," : "", v[k]);
            printf("]}");
            first = 0;
        }
    printf("],\"patterns\":[");
    int firstp = 1;
    for (int b = 0; b < NUM_ENGINES; b++)
        for (int k = 0; k < seq_factory_bank_count(b); k++) {
            seq_pattern_t p;
            int i = SEQ_INDEX(b, k);
            if (!seq_factory_get(i, &p)) continue;
            printf("%s{\"index\":%d,\"name\":", firstp ? "" : ",", i); str(p.name);
            printf(",\"bpm\":%g,\"swing\":%g,\"gate\":%g,\"length\":%d,\"base\":%d,\"preset\":%d,\"chain\":%d,\"repeats\":%d,\"steps\":[",
                   p.bpm, p.swing, p.gate, p.length, p.base_note, p.preset, p.chain, p.repeats ? p.repeats : 1);
            for (int s = 0; s < SEQ_STEPS; s++)
                printf("%s[%u,%u,%u,%u,%u]", s ? "," : "", (unsigned)p.steps[s].notes, (unsigned)p.steps[s].flags,
                       (unsigned)p.steps[s].vel, (unsigned)p.steps[s].prob, (unsigned)p.steps[s].ratchet);
            printf("]}");
            firstp = 0;
        }
    printf("],\"demos\":[");
    for (int i = 0; i < demo_count(); i++) {
        printf("%s{\"name\":", i ? "," : ""); str(demo_name(i));
        printf(",\"genre\":"); str(demo_genre(i));
        printf(",\"sounds\":"); str(demo_sounds(i));
        printf(",\"bpm\":%g,\"len\":%.1f}", demo_bpm(i), demo_length(i));
    }
    printf("]}\n");
    return 0;
}
