/*
 * Treiber für die M5Stack Unit 8Encoder (U153) über I²C (Adresse 0x41).
 * Register laut M5Stack-Bibliothek: Zähler 0x00 (8 x int32, little endian),
 * Tasten 0x50 (8 x 1 Byte), Schalter 0x60, RGB-LEDs 0x70 (9 x R,G,B).
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

esp_err_t encoder8_init(int sda_gpio, int scl_gpio);
bool      encoder8_present(void);
esp_err_t encoder8_read_counters(int32_t out[8]);
esp_err_t encoder8_read_buttons(uint8_t out[8]);
esp_err_t encoder8_read_switch(uint8_t *out);
esp_err_t encoder8_set_leds(const uint32_t rgb[9]);
