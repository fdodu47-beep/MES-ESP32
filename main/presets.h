#pragma once
#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"

#define PRESET_SLOTS     64
#define PRESET_NAME_LEN  24

/* Lädt Slot aus NVS; ist der Slot leer, wird ggf. das Werks-Preset geladen. */
esp_err_t preset_load(int slot);
/* Speichert aktuellen Klang in Slot (name darf NULL sein → bisheriger Name). */
esp_err_t preset_save(int slot, const char *name);
/* Löscht den Slot in NVS (Werks-Preset ist danach wieder sichtbar). */
esp_err_t preset_erase(int slot);
int       preset_current(void);
/* JSON-Array mit PRESET_SLOTS Einträgen: Name oder null für leere Slots */
size_t    preset_list_json(char *buf, size_t cap);
/* Name eines Slots (NVS oder Werksklang); false = leer */
bool      preset_get_name(int slot, char *buf, int len);
