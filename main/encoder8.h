/*
 * Treiber für die M5Stack Unit 8Encoder (U153) über I²C (Adresse 0x41).
 * Register laut M5Stack-Bibliothek: Zähler 0x00 (8 x int32, little endian),
 * Tasten 0x50 (8 x 1 Byte), Schalter 0x60, RGB-LEDs 0x70 (9 x R,G,B).
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

esp_err_t encoder8_init(int sda_gpio, int scl_gpio);           /* eigener I²C-Bus (ESP32-S3) */
esp_err_t encoder8_init_bus(i2c_master_bus_handle_t bus);      /* vorhandener Bus (ESP32-P4: Bus des Touch-Controllers) */
bool      encoder8_present(void);
i2c_master_bus_handle_t encoder8_bus(void);                     /* Bus nach encoder8_init*, auch ohne 8Encoder (für die 8Angle) */
esp_err_t encoder8_read_counters(int32_t out[8]);
esp_err_t encoder8_read_buttons(uint8_t out[8]);
esp_err_t encoder8_read_switch(uint8_t *out);
esp_err_t encoder8_set_leds(const uint32_t rgb[9]);
