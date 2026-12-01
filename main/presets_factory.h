#pragma once
#include <stdbool.h>
#include "synth.h"

/* Werksklänge (plattformunabhängig, auch im PC-Test nutzbar).
 * Preset-Nummern sind global: Bank (= Engine) * 128 + Platz. */
#define PRESET_BANK_SIZE 128
#define PRESET_INDEX(bank, slot) ((bank) * PRESET_BANK_SIZE + (slot))

int         preset_factory_count(void);                 /* alle Werksklänge */
int         preset_factory_bank_count(int bank);        /* Werksklänge in einer Bank */
const char *preset_factory_name(int index);             /* NULL = kein Werksklang */
bool        preset_factory_values(int index, float *out); /* NUM_PARAMS Werte, ohne den Klang zu laden */
bool        preset_factory_apply(int index);            /* lädt den Werksklang */
