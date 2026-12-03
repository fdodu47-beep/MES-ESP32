/*
 * Gibt die Parameter aller Engines als Tabelle aus (für tools/gen_presets.py).
 *   gcc -O1 -DSYNTH_HOST -Imain tools/param_dump.c main/synth.c main/eng_*.c -lm -o param_dump
 * Spalten: engine, id, name, min, max, default, curve, options, label, group, unit
 */
#include <stdio.h>
#include "synth.h"

int main(void)
{
    synth_init();
    for (int e = 0; e < NUM_ENGINES; e++)
        for (int i = 0; i < NUM_PARAMS; i++) {
            const param_def_t *d = synth_param_def_for(e, i);
            if (!d || !d->name || !d->name[0]) continue;
            printf("%d\t%d\t%s\t%g\t%g\t%g\t%d\t%s\t%s\t%s\t%s\n", e, i, d->name, d->min, d->max, d->def, (int)d->curve,
                   d->options ? d->options : "", d->label, d->group, d->unit);
        }
    return 0;
}
