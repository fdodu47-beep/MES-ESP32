#pragma once
#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"

#define PATTERN_SLOTS 64

/* Lädt Pattern-Slot (NVS, sonst Werks-Pattern). with_sound: zugehöriges Preset mitladen */
esp_err_t pattern_load(int slot, bool with_sound);
esp_err_t pattern_save(int slot, const char *name);
esp_err_t pattern_erase(int slot);
int       pattern_current(void);
size_t    pattern_list_json(char *buf, size_t cap);
bool      pattern_get_name(int slot, char *buf, int len);
/* Für Sicherung/Wiederherstellung: Pattern lesen (NVS oder Werks-Pattern) bzw. direkt schreiben */
#include "seq.h"
bool      pattern_get(int slot, seq_pattern_t *p);
esp_err_t pattern_put(int slot, const seq_pattern_t *p);
/* Aktuelles Pattern als JSON (für /api/seq) */
size_t    pattern_state_json(char *buf, size_t cap);
