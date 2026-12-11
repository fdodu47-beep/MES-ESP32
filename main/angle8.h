/*
 * Treiber für die M5Stack Unit 8Angle (U154) über I²C (Adresse 0x43): 8 Potentiometer, ein Kippschalter, 9 RGB-LEDs.
 * Register laut M5Stack-Bibliothek (M5_ANGLE8.h): Analogwerte 12 Bit ab 0x00 (je 2 Byte, LSB zuerst),
 * 8 Bit ab 0x10, Schalter 0x20, RGB-LEDs ab 0x30 (je 4 Byte: R, G, B, Helligkeit), Firmware 0xFE.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

esp_err_t angle8_init_bus(i2c_master_bus_handle_t bus);   /* ESP_ERR_NOT_FOUND, wenn keine 8Angle am Bus */
bool      angle8_present(void);
esp_err_t angle8_read(uint16_t out[8]);                   /* 0..4095 */
esp_err_t angle8_read_switch(uint8_t *out);
esp_err_t angle8_set_led(int i, uint32_t rgb);            /* i = 0..8, 0xRRGGBB */
