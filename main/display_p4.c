/*
 * Display und Touch des Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 (480x800 Hochformat, MIPI-DSI, Touch GT911).
 *
 * Phase 1 der Portierung: Die bestehende Geräte-Oberfläche (panel_ui.c) zeichnet wie beim 2"-Display
 * in 240x320 Punkten; dieses Bild wird doppelt so groß (480x640) oben angezeigt. Darunter liegt eine
 * Touch-Leiste (480x160) als Ersatz für den 8Encoder:
 *   - 8 Felder = 8 Regler: auf- oder abwischen dreht den Regler, kurz tippen = Regler drücken
 *     (Seite wählen, Preset zurück/vor, Sequencer Start/Stop wie beim 8Encoder)
 *   - Balken "FEIN" darunter: tippen schaltet die Feineinstellung um (wie der Kippschalter)
 * Eine eigene Touch-Oberfläche mit LVGL folgt in Phase 2.
 *
 * Drehung um 180° (Einstellung in der Weboberfläche): Das DSI-Panel kann nicht selbst spiegeln, deshalb
 * schreibt die Vergrößerung das Bild einfach rückwärts (kostet keine zusätzliche Rechenzeit), und die
 * Touch-Koordinaten werden gespiegelt.
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"
#include "bsp/esp32_p4_wifi6_touch_lcd_4_3.h"
#include "bsp/touch.h"
#include "sdkconfig.h"
#include "display.h"
#include "panel_ui.h"

static const char *TAG = "display";

#define SCALE     2
#define UI_W      240                     /* Zeichenfläche von panel_ui */
#define UI_H      320
#define STRIP_H   80                      /* Touch-Leiste unter dem Bild (in UI-Punkten) */
#define ALL_H     (UI_H + STRIP_H)        /* 400 x 2 = 800 */
#define OUT_W     (UI_W * SCALE)          /* 480 */
#define OUT_H     (ALL_H * SCALE)         /* 800 */
#define KNOB_H    60                      /* Reglerfelder in der Leiste, darunter der FEIN-Balken */
#define DETENT_PX 14                      /* so viele Bildpunkte Wischen = eine Rastung */

static esp_lcd_panel_handle_t s_panel;
static esp_lcd_touch_handle_t s_touch;
static uint16_t *s_all;                   /* UI_W x ALL_H: oben panel_ui, unten die Touch-Leiste */
static uint16_t *s_out;                   /* OUT_W x OUT_H, vergrößertes Bild */
static gfx_t     s_strip;
static const gfx_t *s_fb;
static bool      s_ok, s_invert, s_rot;

/* Touch-Zustand */
static bool     s_fine;
static int      s_knob = -1;              /* gerade berührtes Feld: 0..7 Regler, 8 = FEIN, -1 = keins */
static int      s_y0, s_det;
static bool     s_moved, s_was_down;

esp_err_t display_init(gfx_t *fb)
{
    s_all = heap_caps_calloc(1, UI_W * ALL_H * 2, MALLOC_CAP_SPIRAM);
    s_out = heap_caps_malloc(OUT_W * OUT_H * 2, MALLOC_CAP_SPIRAM);
    if (!s_all || !s_out) return ESP_ERR_NO_MEM;
    fb->w = UI_W;
    fb->h = UI_H;
    fb->px = s_all;
    s_fb = fb;
    s_strip = (gfx_t){ .px = s_all + UI_W * UI_H, .w = UI_W, .h = STRIP_H };

    esp_lcd_panel_io_handle_t io = NULL;
    esp_err_t e = bsp_display_new(NULL, &s_panel, &io);
    if (e != ESP_OK) { ESP_LOGE(TAG, "Display-Start fehlgeschlagen (%s)", esp_err_to_name(e)); return e; }
    esp_lcd_panel_disp_on_off(s_panel, true);   /* manche DPI-Panels melden "nicht unterstützt": egal */
    bsp_display_brightness_init();
    bsp_display_backlight_on();

    bsp_display_cfg_t tcfg;
    memset(&tcfg, 0, sizeof(tcfg));
    if (bsp_touch_new(&tcfg, &s_touch) != ESP_OK) {
        s_touch = NULL;
        ESP_LOGW(TAG, "Touch-Controller nicht gefunden - Bedienung über Web/MIDI/8Encoder");
    }
    s_ok = true;
    ESP_LOGI(TAG, "Display %dx%d bereit (Oberfläche %dx%d, Faktor %d)%s", OUT_W, OUT_H, UI_W, UI_H, SCALE,
             s_touch ? ", Touch aktiv" : "");
    return ESP_OK;
}

bool display_present(void) { return s_ok; }

void *display_i2c_bus(void) { return s_ok ? (void *)bsp_i2c_get_handle() : NULL; }

void display_set_flip(bool flip) { s_invert = flip; }

void display_set_rotate180(bool rot) { s_rot = rot; }

/* Touch-Leiste zeichnen (in UI-Punkten, wird mitvergrößert) */
static void draw_strip(void)
{
    gfx_t *g = &s_strip;
    const uint16_t bg = RGB565(16, 18, 22), cell = RGB565(40, 44, 52), hot = RGB565(0xFF, 0x8A, 0x3D);
    const uint16_t fg = RGB565(220, 224, 230), mut = RGB565(120, 126, 136);
    gfx_fill(g, bg);
    int cw = UI_W / PANEL_KNOBS;
    for (int k = 0; k < PANEL_KNOBS; k++) {
        bool on = (k == s_knob);
        gfx_rrect(g, k * cw + 2, 3, cw - 4, KNOB_H - 6, 5, on ? hot : cell);
        char n[2] = { (char)('1' + k), 0 };
        gfx_text(g, &font_bold, k * cw + cw / 2, KNOB_H / 2 - font_bold.height / 2, n, on ? bg : fg, ALIGN_CENTER);
    }
    bool fon = s_fine || s_knob == PANEL_KNOBS;
    gfx_rrect(g, 2, KNOB_H, UI_W - 4, STRIP_H - KNOB_H - 2, 5, fon ? hot : cell);
    gfx_text(g, &font_small, UI_W / 2, KNOB_H + (STRIP_H - KNOB_H - 2) / 2 - font_small.height / 2,
             s_fine ? "FEIN: an" : "FEIN: aus", fon ? bg : mut, ALIGN_CENTER);
}

esp_err_t display_flush(const gfx_t *fb)
{
    (void)fb;
    if (!s_ok) return ESP_ERR_INVALID_STATE;
    draw_strip();
    const uint32_t inv = s_invert ? 0xFFFFFFFFu : 0;
    for (int y = 0; y < ALL_H; y++) {
        const uint16_t *src = s_all + y * UI_W;
        if (!s_rot) {
            uint32_t *d = (uint32_t *)(s_out + (y * SCALE) * OUT_W);
            for (int x = 0; x < UI_W; x++) d[x] = ((uint32_t)src[x] * 0x00010001u) ^ inv;   /* Punkt verdoppeln */
            memcpy(s_out + (y * SCALE + 1) * OUT_W, d, OUT_W * 2);                           /* Zeile verdoppeln */
        } else {
            /* 180°: Zeilen von unten nach oben, Punkte von rechts nach links */
            uint32_t *d = (uint32_t *)(s_out + (OUT_H - SCALE - y * SCALE) * OUT_W);
            for (int x = 0; x < UI_W; x++) d[UI_W - 1 - x] = ((uint32_t)src[x] * 0x00010001u) ^ inv;
            memcpy((uint16_t *)d + OUT_W, d, OUT_W * 2);
        }
    }
    return esp_lcd_panel_draw_bitmap(s_panel, 0, 0, OUT_W, OUT_H, s_out);
}

void display_touch_poll(void)
{
    if (!s_touch) return;
    uint16_t x[1], y[1], st[1];
    uint8_t cnt = 0;
    esp_lcd_touch_read_data(s_touch);
    bool down = esp_lcd_touch_get_coordinates(s_touch, x, y, st, &cnt, 1) && cnt > 0;
    int prev_knob = s_knob;

    if (down) {
        int tx = x[0], ty = y[0];
        if (s_rot) { tx = OUT_W - 1 - tx; ty = OUT_H - 1 - ty; }   /* gedrehtes Bild: Touch mitdrehen */
        if (!s_was_down) {
            /* Berührung beginnt: welches Feld? */
            int sy = UI_H * SCALE;   /* Oberkante der Leiste in Bildpunkten */
            if (ty >= sy && ty < sy + KNOB_H * SCALE) {
                s_knob = tx / (OUT_W / PANEL_KNOBS);
                if (s_knob >= PANEL_KNOBS) s_knob = PANEL_KNOBS - 1;
            } else if (ty >= sy + KNOB_H * SCALE) {
                s_knob = PANEL_KNOBS;   /* FEIN */
            } else {
                s_knob = -1;            /* Bildbereich: in Phase 1 ohne Funktion */
            }
            s_y0 = ty;
            s_det = 0;
            s_moved = false;
        } else if (s_knob >= 0 && s_knob < PANEL_KNOBS) {
            /* Wischen nach oben = Regler nach rechts */
            int dy = s_y0 - ty;
            if (dy > 8 || dy < -8) s_moved = true;
            int det = dy / DETENT_PX;
            if (det != s_det) {
                panel_encoder(s_knob, det - s_det);
                s_det = det;
            }
        }
    } else if (s_was_down) {
        /* Loslassen: kurzes Tippen ohne Wischen = Taste */
        if (s_knob >= 0 && s_knob < PANEL_KNOBS && !s_moved) panel_button(s_knob);
        if (s_knob == PANEL_KNOBS) { s_fine = !s_fine; panel_set_fine(s_fine); }
        s_knob = -1;
    }
    s_was_down = down;
    if (s_knob != prev_knob || (!down && prev_knob == PANEL_KNOBS)) display_flush(s_fb);   /* Leiste neu zeichnen */
}
