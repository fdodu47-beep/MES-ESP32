/*
 * SPI-Display mit ST7789 (z. B. Waveshare 1,3" 240x240 oder 2" 240x320).
 */
#pragma once
#include <stdbool.h>
#include "esp_err.h"
#include "gfx.h"

esp_err_t display_init(gfx_t *fb);     /* legt den Framebuffer an */
bool      display_present(void);
esp_err_t display_flush(const gfx_t *fb);
/* Farbinvertierung zur Laufzeit umkehren (true = Gegenteil der menuconfig-Einstellung) */
void      display_set_flip(bool flip);
