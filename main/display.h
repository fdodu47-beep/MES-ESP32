/*
 * Display der Geräte-Oberfläche.
 *   ESP32-S3: SPI-Display mit ST7789 (z. B. Waveshare 1,3" 240x240 oder 2" 240x320), display.c
 *   ESP32-P4: eingebautes 4,3"-Touchdisplay (480x800, MIPI-DSI) des Waveshare-Boards, display_p4.c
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

/* Touch abfragen und als Regler-/Tasten-Ereignisse an panel_ui weitergeben.
 * Regelmäßig aus der Panel-Task aufrufen; ohne Touchscreen (ESP32-S3) ohne Wirkung. */
void      display_touch_poll(void);

/* I²C-Bus, den das Display bereits nutzt (ESP32-P4: Touch-Controller), sonst NULL.
 * Der 8Encoder kann sich diesen Bus teilen. Rückgabe als void*, damit dieser Header ohne I²C-Treiber auskommt. */
void     *display_i2c_bus(void);

/* Nur ESP32-P4: Handles für die LVGL-Oberfläche (esp_lcd_panel_handle_t / esp_lcd_touch_handle_t, sonst NULL)
 * und Helligkeit der Hintergrundbeleuchtung in Prozent */
void     *display_panel_handle(void);
void     *display_touch_handle(void);
void      display_set_brightness(int percent);
