/*
 * Verbindet die Geräte-Oberfläche (panel_ui.c) mit der Hardware:
 * 8Encoder über I²C, ST7789-Display über SPI (ESP32-S3) bzw. 4,3"-Touchdisplay (ESP32-P4). Läuft auf Kern 0.
 * Fehlt eine Komponente, läuft der Rest trotzdem.
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_app_desc.h"
#include "sdkconfig.h"
#include "panel_ui.h"
#include "panel_task.h"
#include "encoder8.h"
#include "display.h"
#include "presets.h"
#include "patterns.h"
#include "seq.h"
#include "web_server.h"
#include "perf.h"
#if CONFIG_SYNTH_P4_LVGL_UI
#include "ui_lvgl.h"
#endif

static const char *TAG = "panel";

/* Farbinvertierung aus der Weboberfläche: nur merken, die Panel-Task setzt sie zwischen zwei Bildern um */
static volatile int s_flip_req = -1;
static void lcd_flip_hook(bool flip) { s_flip_req = flip ? 1 : 0; }

#ifndef CONFIG_SYNTH_ENC8_COUNTS_PER_DETENT
#define CONFIG_SYNTH_ENC8_COUNTS_PER_DETENT 1
#endif
#if CONFIG_SYNTH_ENC8_REVERSE
#define ENC_DIR (-1)
#else
#define ENC_DIR 1
#endif

/* ---- Rückrufe für panel_ui ---- */
/* Das Panel blättert in der Bank der aktuellen Engine (Platz 0..127) */
static int  cur_bank(void) { return (int)synth_get_param(P_ENGINE); }
static bool hk_load_preset(int s)
{
    int index = PRESET_INDEX(cur_bank(), s);
    if (preset_load(index) != ESP_OK) return false;
    char m[16];
    snprintf(m, sizeof(m), "preset %d", index);
    web_broadcast(m);
    return true;
}
static int  hk_cur_preset(void) { int c = preset_current(); return (c >= 0 && c / PRESET_SLOTS == cur_bank()) ? c % PRESET_SLOTS : -1; }
static bool hk_preset_name(int s, char *b, int l) { return preset_get_name(PRESET_INDEX(cur_bank(), s), b, l); }
static bool hk_load_pattern(int s)
{
    if (pattern_load(PATTERN_INDEX(cur_bank(), s), true) != ESP_OK) return false;
    char m[32];
    snprintf(m, sizeof(m), "seqreload\npreset %d", preset_current());
    web_broadcast(m);
    return true;
}
static int  hk_cur_pattern(void) { int c = pattern_current(); return (c >= 0 && c / PATTERN_SLOTS == cur_bank()) ? c % PATTERN_SLOTS : -1; }
static bool hk_pattern_name(int s, char *b, int l) { return pattern_get_name(PATTERN_INDEX(cur_bank(), s), b, l); }

static void panel_task(void *arg)
{
    (void)arg;
    static gfx_t fb;
    bool have_disp = false, have_enc = false;
#if !CONFIG_SYNTH_DISPLAY_ENABLE
    const bool lvgl = false;
#endif

    panel_hooks_t hk = { hk_load_preset, hk_cur_preset, hk_preset_name,
                         hk_load_pattern, hk_cur_pattern, hk_pattern_name,
                         PRESET_SLOTS, PATTERN_SLOTS };
    panel_init(&hk);

#if CONFIG_SYNTH_DISPLAY_ENABLE
    have_disp = display_init(&fb) == ESP_OK;
#if CONFIG_SYNTH_P4_LVGL_UI
    /* ESP32-P4: Touch-Oberfläche mit LVGL statt der vergrößerten Panel-Grafik (Startbild zeigt die UI selbst) */
    bool lvgl = have_disp && ui_lvgl_init(esp_app_get_description()->version) == ESP_OK;
    if (have_disp && !lvgl) ESP_LOGE(TAG, "LVGL-Oberfläche konnte nicht starten - vergrößerte Panel-Grafik");
    if (have_disp && !lvgl) {
#else
    const bool lvgl = false;
    if (have_disp) {
#endif
        perf_set_lcd_hook(lcd_flip_hook);
        /* Startbild mit DoeKlong-Logo, kurz stehen lassen */
        panel_render_splash(&fb, esp_app_get_description()->version);
        display_flush(&fb);
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
    if (!have_disp) ESP_LOGW(TAG, "Display nicht verfügbar");
#endif
#if CONFIG_SYNTH_ENC8_ENABLE
#if CONFIG_IDF_TARGET_ESP32P4
    /* ESP32-P4-Board: 8Encoder am I²C-Bus des Touch-Controllers (Stiftleiste GPIO7/8) */
    if (display_i2c_bus()) have_enc = encoder8_init_bus((i2c_master_bus_handle_t)display_i2c_bus()) == ESP_OK;
#else
    have_enc = encoder8_init(CONFIG_SYNTH_ENC8_SDA, CONFIG_SYNTH_ENC8_SCL) == ESP_OK;
#endif
#endif
    if (!have_disp && !have_enc) {
        ESP_LOGI(TAG, "Weder Display noch 8Encoder angeschlossen - Panel-Task beendet");
        vTaskDelete(NULL);
    }


    int32_t cnt[8] = {0}, last[8] = {0}, acc[8] = {0};
    uint8_t btn[8], btn_rest[8], btn_prev[8] = {0}, sw = 0, sw_prev = 0xFF;
    uint32_t leds_prev[9] = {0xFFFFFFFF}, leds[9], last_sum = 0;
    float seq_snap[3] = {0};
    uint32_t seq_notify_ms = 0;
    int frame = 0;

    if (have_enc) {
        encoder8_read_counters(last);
        /* Ruhezustand der Tasten beim Start merken (Polarität unbekannt) */
        encoder8_read_buttons(btn_rest);
        memcpy(btn_prev, btn_rest, sizeof(btn_prev));
    }

    for (;;) {
        uint32_t now = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
        panel_tick(now);
#if CONFIG_SYNTH_P4_LVGL_UI
        if (lvgl) ui_lvgl_tick(now);
        else
#endif
        if (have_disp) display_touch_poll();   /* Touchscreen (nur ESP32-P4) */

        if (have_enc && encoder8_read_counters(cnt) == ESP_OK) {
            for (int k = 0; k < 8; k++) {
                acc[k] += cnt[k] - last[k];
                last[k] = cnt[k];
                int det = acc[k] / CONFIG_SYNTH_ENC8_COUNTS_PER_DETENT;
                if (det) {
                    acc[k] -= det * CONFIG_SYNTH_ENC8_COUNTS_PER_DETENT;
                    panel_encoder(k, ENC_DIR * det);
                }
            }
            if (encoder8_read_buttons(btn) == ESP_OK) {
                for (int k = 0; k < 8; k++) {
                    bool down = btn[k] != btn_rest[k], was = btn_prev[k] != btn_rest[k];
                    if (down && !was) panel_button(k);
                    btn_prev[k] = btn[k];
                }
            }
            /* Kippschalter nur bei Änderung übernehmen, damit FEIN auch am Touchscreen umschaltbar bleibt */
            if (encoder8_read_switch(&sw) == ESP_OK && sw != sw_prev) { panel_set_fine(sw != 0); sw_prev = sw; }
        }

        /* Sequencer-Werte am Gerät geändert? Dann Weboberfläche nachladen lassen */
        const seq_pattern_t *p = seq_get();
        if ((p->bpm != seq_snap[0] || p->swing != seq_snap[1] || p->gate != seq_snap[2]) && now - seq_notify_ms > 300) {
            seq_snap[0] = p->bpm; seq_snap[1] = p->swing; seq_snap[2] = p->gate;
            seq_notify_ms = now;
            web_broadcast("seqreload");
        }

        /* Display mit ca. 20 Bildern/s, nur bei Änderung senden */
        if (have_disp && !lvgl && (++frame & 1) == 0) {
            uint32_t sum = panel_render(&fb);
            if (s_flip_req >= 0) { display_set_flip(s_flip_req == 1); s_flip_req = -1; }
            if (sum != last_sum) { display_flush(&fb); last_sum = sum; }
        }

        if (have_enc) {
            panel_leds(leds);
            if (memcmp(leds, leds_prev, sizeof(leds))) {
                encoder8_set_leds(leds);
                memcpy(leds_prev, leds, sizeof(leds));
            }
        }
        vTaskDelay(pdMS_TO_TICKS(lvgl ? 10 : 25));   /* LVGL: flüssigere Touch-Bedienung */
    }
}

void panel_task_start(void)
{
    #if CONFIG_SYNTH_P4_LVGL_UI
    xTaskCreatePinnedToCore(panel_task, "panel", 12288, NULL, 3, NULL, 0);   /* LVGL braucht mehr Stack */
#else
    xTaskCreatePinnedToCore(panel_task, "panel", 6144, NULL, 3, NULL, 0);
#endif
}
