#pragma once
#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"

#include "seq.h"
#include "synth.h"

/* Je Engine eine Bank mit 128 Patterns, adressiert wie die Presets:
 * globaler Index = Bank (= Engine) * PATTERN_SLOTS + Platz */
#define PATTERN_SLOTS SEQ_BANK_SIZE
#define PATTERN_BANKS NUM_ENGINES
#define PATTERN_TOTAL (PATTERN_SLOTS * PATTERN_BANKS)
#define PATTERN_INDEX(bank, slot) SEQ_INDEX(bank, slot)

/* Alle Funktionen nehmen den globalen Index.
 * Lädt ein Pattern (NVS, sonst Werks-Pattern). with_sound: zugehöriges Preset mitladen */
esp_err_t pattern_load(int slot, bool with_sound);
esp_err_t pattern_save(int slot, const char *name);
esp_err_t pattern_erase(int slot);
int       pattern_current(void);
/* Pattern-Kette: nächstes Pattern vorbereiten (übernimmt am Ende des Durchlaufs);
 * pattern_poll_switch() meldet true, wenn der Sequencer inzwischen gewechselt hat */
esp_err_t pattern_queue(int slot);
bool      pattern_poll_switch(void);
size_t    pattern_list_json(int bank, char *buf, size_t cap);   /* Namen der 128 Plätze einer Bank */
bool      pattern_get_name(int slot, char *buf, int len);
/* Für Sicherung/Wiederherstellung: Pattern lesen (NVS oder Werks-Pattern) bzw. direkt schreiben */
bool      pattern_get(int slot, seq_pattern_t *p);
bool      pattern_get_user(int slot, seq_pattern_t *p);   /* nur selbst gespeicherte (NVS) */
esp_err_t pattern_put(int slot, const seq_pattern_t *p);
/* Aktuelles Pattern als JSON (für /api/seq), mit der Pattern-Liste der Bank der aktuellen Engine */
size_t    pattern_state_json(char *buf, size_t cap);
