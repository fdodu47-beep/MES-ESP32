/*
 * Touch-Oberfläche mit LVGL für das Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 (480x800 Hochformat).
 * Alle Aufrufe aus derselben Task (Panel-Task), LVGL ist nicht threadsicher.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/* Startet LVGL auf dem bereits eingeschalteten Display (display_init) und baut die Oberfläche auf */
esp_err_t ui_lvgl_init(const char *version);
/* Regelmäßig aufrufen (alle 10-20 ms): Touch, Animationen, Anzeige der aktuellen Werte */
void      ui_lvgl_tick(uint32_t now_ms);
