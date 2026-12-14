#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "synth.h"
#include "presets_factory.h"

/* Je Engine eine Bank mit 128 Plätzen. Preset-Nummern sind global:
 * Bank * 128 + Platz (siehe PRESET_INDEX). Bank = Engine des Klangs. */
#define PRESET_SLOTS     PRESET_BANK_SIZE   /* Plätze pro Bank = MIDI Program Change 0-127 */
#define PRESET_BANKS     NUM_ENGINES
#define PRESET_TOTAL     (PRESET_BANKS * PRESET_SLOTS)
#define PRESET_NAME_LEN  24

/* Lädt ein Preset aus NVS; ist der Platz leer, ggf. den Werksklang. */
esp_err_t preset_load(int index);
/* Speichert den aktuellen Klang. Der Platz muss in der Bank der aktuellen Engine liegen. */
esp_err_t preset_save(int index, const char *name);
/* Schreibt Werte direkt in einen Platz (Bank-Import), ohne den Klang zu laden. */
esp_err_t preset_put(int index, const char *name, const float *values);
/* Liest Name und Werte (NVS oder Werksklang), ohne den Klang zu laden. */
bool      preset_get(int index, char *name, int name_len, float *values);
/* Löscht den Platz in NVS (ein Werksklang ist danach wieder sichtbar). */
esp_err_t preset_erase(int index);
int       preset_current(void);            /* globale Nummer, -1 = keiner */
/* Regelmäßig aufrufen (Hauptschleife): merkt das zuletzt gewählte Preset je Engine (NVS) und lädt es nach einem
 * Engine-Wechsel ohne Preset; fehlt es, Platz 1. Rückgabe: geladene Nummer oder -1. */
int       preset_poll(uint32_t now_ms);
/* JSON-Array mit 128 Einträgen einer Bank: Name oder null */
size_t    preset_list_json(int bank, char *buf, size_t cap);
bool      preset_get_name(int index, char *buf, int len);
