/*
 * Touch-Oberfläche mit LVGL (siehe ui_lvgl.h) – Phase 2 der ESP32-P4-Portierung.
 *
 * Hochformat 480 x 800:
 *   Kopfzeile (64):   Engine | Preset zurück | Preset-Name | Preset vor | Sequencer Start/Stop
 *   Inhalt (664):     Klang, Presets, Sequencer, Spielen, System
 *   Navigation (72):  fünf Schaltflächen
 *
 * Die Seite "Klang" zeigt dieselben 5 Seiten mit je 8 Reglern wie der 8Encoder (panel_ui.c).
 * Touch und 8Encoder bedienen dasselbe Modell: Wischen auf einem Regler ruft panel_encoder() auf,
 * deshalb wirken Feineinstellung, Beschleunigung und Sonderfunktionen überall gleich.
 * Alle Werte werden regelmäßig neu gelesen, so dass Änderungen über Web, MIDI oder 8Encoder sofort erscheinen.
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "esp_netif.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"
#include "lvgl.h"
#include "sdkconfig.h"
#include "ui_lvgl.h"
#include "display.h"
#include "panel_ui.h"
#include "synth.h"
#include "seq.h"
#include "presets.h"
#include "web_server.h"
#include "wifi.h"

static const char *TAG = "ui";

LV_FONT_DECLARE(ui_font_16)
LV_FONT_DECLARE(ui_font_20)
LV_FONT_DECLARE(ui_font_20b)
LV_FONT_DECLARE(ui_font_28b)
LV_FONT_DECLARE(ui_font_40b)

#if LVGL_VERSION_MAJOR == 9 && LVGL_VERSION_MINOR < 3
#define UI_DOTS LV_LABEL_LONG_DOT
#define UI_WRAP LV_LABEL_LONG_WRAP
#else
#define UI_DOTS LV_LABEL_LONG_MODE_DOTS
#define UI_WRAP LV_LABEL_LONG_MODE_WRAP
#endif

#define SCR_W   480
#define SCR_H   800
#define HEAD_H  64
#define NAV_H   72
#define BODY_H  (SCR_H - HEAD_H - NAV_H)
#define BUF_LINES 80

/* Farben wie die Weboberfläche und panel_ui */
#define COL_BG     0x000000
#define COL_BAR    0x101216
#define COL_BTN    0x282C34
#define COL_CARD   0x14161B
#define COL_TRACK  0x323640
#define COL_TEXT   0xFFFFFF
#define COL_MUTED  0x969AA0
#define COL_ORANGE 0xFF8A3D
#define COL_GREEN  0x3CC08E
#define COL_LOGO   0xF28C28

enum { SCR_KLANG, SCR_PRESETS, SCR_SEQ, SCR_PLAY, SCR_SYSTEM, SCR_COUNT };

static esp_lcd_panel_handle_t s_panel;
static esp_lcd_touch_handle_t s_tp;
static lv_display_t *s_disp;
static lv_indev_t   *s_indev;
static const char   *s_version = "";

/* Kopfzeile, Navigation, Inhalte */
static lv_obj_t *s_eng_lbl, *s_preset_lbl, *s_play_btn, *s_play_lbl;
static lv_obj_t *s_nav[SCR_COUNT], *s_body[SCR_COUNT];
static lv_obj_t *s_toast;
static int       s_screen = -1;

/* Klang: Seiten-Reiter, Überschrift, 8 Regler */
typedef struct {
    lv_obj_t *card, *num, *arc, *label, *value;
    char      ltxt[40], vtxt[48];
    int       norm;   /* 0..1000, -1 = ohne Balken */
} knob_ui_t;
static lv_obj_t *s_tab[PANEL_PAGES], *s_tab_lbl[PANEL_PAGES], *s_fine_btn, *s_heading;
static knob_ui_t s_knob[PANEL_KNOBS];
static int       s_last_page = -1, s_last_eng = -1, s_last_active = -2, s_last_fine = -1;
static int       s_drag_acc;
static bool      s_dragged;

/* Presets */
static lv_obj_t *s_bank_btn[NUM_ENGINES], *s_plist, *s_pbtn[PRESET_SLOTS], *s_plbl[PRESET_SLOTS];
static int       s_bank = -1, s_last_cur = -2;

/* Sequencer (vorläufig: Transport und Tempo) */
static lv_obj_t *s_seq_play_lbl, *s_seq_bpm_lbl, *s_seq_info_lbl;

/* System */
static lv_obj_t *s_sys_info;

static const char *const ENG_SHORT[NUM_ENGINES] = {"VA", "MONO", "ACID", "DCO", "FM", "DRUM", "STR",
                                                   "WT", "MACRO", "PHYS", "ORGEL", "CHIP", "AMB", "MOD"};

/* ------------------------------------------------------------------ */
/* LVGL-Anbindung: Display, Touch, Zeit                                 */
/* ------------------------------------------------------------------ */
static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px)
{
    /* DPI-Panel mit einem Bildspeicher: draw_bitmap kopiert sofort hinein */
    esp_lcd_panel_draw_bitmap(s_panel, a->x1, a->y1, a->x2 + 1, a->y2 + 1, px);
    lv_display_flush_ready(d);
}

static void touch_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    uint16_t x[1], y[1], st[1];
    uint8_t cnt = 0;
    esp_lcd_touch_read_data(s_tp);
    bool down = esp_lcd_touch_get_coordinates(s_tp, x, y, st, &cnt, 1) && cnt > 0;
    if (down) {
        data->point.x = x[0];
        data->point.y = y[0];
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static uint32_t tick_cb(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

/* ------------------------------------------------------------------ */
/* Bausteine                                                           */
/* ------------------------------------------------------------------ */
static lv_color_t C(uint32_t rgb) { return lv_color_hex(rgb); }

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, uint32_t bg, int radius)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, C(bg), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static lv_obj_t *label(lv_obj_t *parent, const lv_font_t *f, uint32_t col, const char *txt)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, C(col), 0);
    lv_label_set_text(l, txt);
    return l;
}

/* Schaltfläche mit zentriertem Text; der Text-Label wird zurückgegeben (über *lbl) */
static lv_obj_t *button(lv_obj_t *parent, int x, int y, int w, int h, const char *txt, const lv_font_t *f,
                        lv_event_cb_t cb, intptr_t ud, lv_obj_t **lbl)
{
    lv_obj_t *b = box(parent, x, y, w, h, COL_BTN, 8);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(b, C(0x3A3F4A), LV_STATE_PRESSED);
    lv_obj_t *l = label(b, f, COL_TEXT, txt);
    lv_obj_center(l);
    if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, (void *)ud);
    if (lbl) *lbl = l;
    return b;
}

static void set_btn_on(lv_obj_t *b, lv_obj_t *l, bool on, uint32_t on_col)
{
    lv_obj_set_style_bg_color(b, C(on ? on_col : COL_BTN), 0);
    if (l) lv_obj_set_style_text_color(l, C(on ? 0x000000 : COL_TEXT), 0);
}

static void set_text(lv_obj_t *l, const char *t)
{
    const char *old = lv_label_get_text(l);
    if (!old || strcmp(old, t)) lv_label_set_text(l, t);
}

/* DoeKlong-Logo: Quadrat mit vier Balken, der unterste orange (wie panel_draw_logo) */
static void logo(lv_obj_t *parent, int x, int y, int size)
{
    static const uint8_t bars[4][3] = { {18, 18, 34}, {18, 36, 48}, {18, 54, 56}, {18, 72, 64} };
    lv_obj_t *sq = box(parent, x, y, size, size, COL_TEXT, size / 5);
    for (int i = 0; i < 4; i++)
        box(sq, bars[i][0] * size / 100, bars[i][1] * size / 100, bars[i][2] * size / 100, 11 * size / 100,
            i == 3 ? COL_LOGO : COL_BG, 0);
}

/* ------------------------------------------------------------------ */
/* Navigation                                                          */
/* ------------------------------------------------------------------ */
static void fill_presets(int bank);
static void refresh_system(void);

static void show_screen(int i)
{
    if (i == s_screen) return;
    for (int k = 0; k < SCR_COUNT; k++) {
        if (k == i) lv_obj_remove_flag(s_body[k], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_body[k], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_color(s_nav[k], C(k == i ? COL_BTN : COL_BAR), 0);
        lv_obj_set_style_border_width(s_nav[k], k == i ? 4 : 0, 0);
    }
    s_screen = i;
    if (i == SCR_SYSTEM) refresh_system();
    if (i == SCR_PRESETS) {
        fill_presets((int)synth_get_param(P_ENGINE));
        if (s_bank >= 0) {
            int c = preset_current();
            if (c >= 0 && c / PRESET_SLOTS == s_bank) lv_obj_scroll_to_view(s_pbtn[c % PRESET_SLOTS], LV_ANIM_OFF);
        }
    }
}

static void nav_cb(lv_event_t *e) { show_screen((int)(intptr_t)lv_event_get_user_data(e)); }

/* ------------------------------------------------------------------ */
/* Kopfzeile                                                           */
/* ------------------------------------------------------------------ */
static void head_cb(lv_event_t *e)
{
    switch ((int)(intptr_t)lv_event_get_user_data(e)) {
    case 0: show_screen(SCR_PRESETS); break;   /* Engine oder Preset-Name: Preset-Browser */
    case 1: panel_button(5); break;            /* Preset zurück (wie Regler 6 drücken) */
    case 2: panel_button(6); break;            /* Preset vor */
    case 3: panel_button(7); break;            /* Sequencer Start/Stop */
    }
}

static void build_header(lv_obj_t *scr)
{
    lv_obj_t *h = box(scr, 0, 0, SCR_W, HEAD_H, COL_BAR, 0);
    lv_obj_t *b = button(h, 6, 6, 124, 52, "", &ui_font_20b, head_cb, 0, &s_eng_lbl);
    lv_label_set_long_mode(s_eng_lbl, UI_DOTS);
    lv_obj_set_width(s_eng_lbl, 112);
    lv_obj_set_style_text_align(s_eng_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(s_eng_lbl);
    (void)b;
    button(h, 136, 6, 48, 52, LV_SYMBOL_LEFT, &ui_font_20b, head_cb, 1, NULL);
    b = button(h, 188, 6, 188, 52, "", &ui_font_20b, head_cb, 0, &s_preset_lbl);
    lv_label_set_long_mode(s_preset_lbl, UI_DOTS);
    lv_obj_set_width(s_preset_lbl, 176);
    lv_obj_center(s_preset_lbl);
    button(h, 380, 6, 48, 52, LV_SYMBOL_RIGHT, &ui_font_20b, head_cb, 2, NULL);
    s_play_btn = button(h, 432, 6, 44, 52, LV_SYMBOL_PLAY, &ui_font_20b, head_cb, 3, &s_play_lbl);
}

static void build_nav(lv_obj_t *scr)
{
    static const char *const sym[SCR_COUNT] = {LV_SYMBOL_AUDIO, LV_SYMBOL_LIST, LV_SYMBOL_SHUFFLE, LV_SYMBOL_KEYBOARD, LV_SYMBOL_SETTINGS};
    static const char *const txt[SCR_COUNT] = {"Klang", "Presets", "Sequencer", "Spielen", "System"};
    lv_obj_t *n = box(scr, 0, SCR_H - NAV_H, SCR_W, NAV_H, COL_BAR, 0);
    int w = SCR_W / SCR_COUNT;
    for (int i = 0; i < SCR_COUNT; i++) {
        lv_obj_t *b = box(n, i * w, 0, w, NAV_H, COL_BAR, 0);
        lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_border_side(b, LV_BORDER_SIDE_TOP, 0);
        lv_obj_set_style_border_color(b, C(COL_ORANGE), 0);
        lv_obj_set_style_border_width(b, 0, 0);
        lv_obj_add_event_cb(b, nav_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        lv_obj_t *s = label(b, &lv_font_montserrat_28, COL_TEXT, sym[i]);
        lv_obj_align(s, LV_ALIGN_TOP_MID, 0, 8);
        lv_obj_t *t = label(b, &ui_font_16, 0xB8BCC4, txt[i]);
        lv_obj_align(t, LV_ALIGN_BOTTOM_MID, 0, -8);
        s_nav[i] = b;
    }
}

/* ------------------------------------------------------------------ */
/* Klang: 8 Regler je Seite                                            */
/* ------------------------------------------------------------------ */
static void tab_cb(lv_event_t *e) { panel_set_page((int)(intptr_t)lv_event_get_user_data(e)); }
static void fine_cb(lv_event_t *e) { (void)e; panel_set_fine(!panel_fine()); }

static void knob_cb(lv_event_t *e)
{
    int k = (int)(intptr_t)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED) {
        s_drag_acc = 0;
        s_dragged = false;
    } else if (code == LV_EVENT_PRESSING) {
        lv_point_t v;
        lv_indev_get_vect(lv_indev_active(), &v);
        s_drag_acc -= v.y;                                   /* nach oben wischen = mehr */
        int px = panel_knob_stepped(k) ? 24 : 4;             /* Bildpunkte je Rastung */
        while (s_drag_acc >= px)  { panel_encoder(k, 1);  s_drag_acc -= px; s_dragged = true; }
        while (s_drag_acc <= -px) { panel_encoder(k, -1); s_drag_acc += px; s_dragged = true; }
    } else if (code == LV_EVENT_LONG_PRESSED && !s_dragged) {
        /* lange drücken = Standardwert */
        int id = panel_knob_param(k);
        if (id < NUM_PARAMS && id != P_ENGINE) synth_set_param(id, synth_param_def(id)->def);
    }
}

static void build_klang(lv_obj_t *body)
{
    int x = 6;
    for (int i = 0; i < PANEL_PAGES; i++, x += 80) {
        char n[4];
        snprintf(n, sizeof(n), "%d", i + 1);
        s_tab[i] = button(body, x, 4, 76, 52, n, &ui_font_28b, tab_cb, i, &s_tab_lbl[i]);
    }
    s_fine_btn = button(body, x, 4, SCR_W - 6 - x, 52, "FEIN", &ui_font_20b, fine_cb, 0, NULL);

    s_heading = label(body, &ui_font_20b, COL_ORANGE, "");
    lv_obj_set_pos(s_heading, 10, 64);
    lv_obj_set_width(s_heading, SCR_W - 20);
    lv_label_set_long_mode(s_heading, UI_DOTS);

    const int top = 96, cw = 231, ch = 136, gap = 6;
    for (int k = 0; k < PANEL_KNOBS; k++) {
        knob_ui_t *u = &s_knob[k];
        int cx = 6 + (k % 2) * (cw + gap), cy = top + (k / 2) * (ch + gap);
        u->card = box(body, cx, cy, cw, ch, COL_CARD, 10);
        lv_obj_add_flag(u->card, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_remove_flag(u->card, LV_OBJ_FLAG_GESTURE_BUBBLE);
        lv_obj_set_style_border_width(u->card, 0, 0);
        lv_obj_add_event_cb(u->card, knob_cb, LV_EVENT_ALL, (void *)(intptr_t)k);

        char n[4];
        snprintf(n, sizeof(n), "%d", k + 1);
        u->num = label(u->card, &ui_font_16, COL_ORANGE, n);
        lv_obj_set_pos(u->num, 8, 4);

        u->arc = lv_arc_create(u->card);
        lv_obj_set_size(u->arc, 96, 96);
        lv_obj_set_pos(u->arc, 10, 30);
        lv_arc_set_range(u->arc, 0, 1000);
        lv_arc_set_bg_angles(u->arc, 135, 45);
        lv_arc_set_value(u->arc, 0);
        lv_obj_remove_style(u->arc, NULL, LV_PART_KNOB);
        lv_obj_remove_flag(u->arc, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_arc_width(u->arc, 10, LV_PART_MAIN);
        lv_obj_set_style_arc_width(u->arc, 10, LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(u->arc, C(COL_TRACK), LV_PART_MAIN);
        lv_obj_set_style_arc_color(u->arc, C(COL_ORANGE), LV_PART_INDICATOR);
        lv_obj_set_style_pad_all(u->arc, 0, 0);

        u->label = label(u->card, &ui_font_16, 0xC8CCD2, "");
        lv_obj_set_pos(u->label, 114, 22);
        lv_obj_set_width(u->label, cw - 120);
        lv_label_set_long_mode(u->label, UI_WRAP);
        lv_obj_set_height(u->label, 42);

        u->value = label(u->card, &ui_font_20b, COL_TEXT, "");
        lv_obj_set_pos(u->value, 114, 80);
        lv_obj_set_width(u->value, cw - 120);
        lv_label_set_long_mode(u->value, UI_DOTS);
        u->norm = -2;
        u->ltxt[0] = u->vtxt[0] = 0;
    }
}

static void refresh_klang(void)
{
    int pg = panel_page(), eng = (int)synth_get_param(P_ENGINE), act = panel_active_knob();
    uint32_t col = panel_page_color(pg);
    if (pg != s_last_page || eng != s_last_eng) {
        for (int i = 0; i < PANEL_PAGES; i++) set_btn_on(s_tab[i], s_tab_lbl[i], i == pg, panel_page_color(i));
        char t[48];
        snprintf(t, sizeof(t), "%d · %s", pg + 1, panel_page_title(pg));
        lv_label_set_text(s_heading, t);
        lv_obj_set_style_text_color(s_heading, C(col), 0);
        for (int k = 0; k < PANEL_KNOBS; k++) {
            lv_obj_set_style_arc_color(s_knob[k].arc, C(col), LV_PART_INDICATOR);
            lv_obj_set_style_text_color(s_knob[k].num, C(col), 0);
            lv_obj_set_style_border_color(s_knob[k].card, C(col), 0);
            s_knob[k].norm = -2;
            s_knob[k].ltxt[0] = s_knob[k].vtxt[0] = 0;
        }
        s_last_page = pg;
        s_last_eng = eng;
        s_last_active = -2;
    }
    if (act != s_last_active) {
        for (int k = 0; k < PANEL_KNOBS; k++) lv_obj_set_style_border_width(s_knob[k].card, k == act ? 3 : 0, 0);
        s_last_active = act;
    }
    int fine = panel_fine();
    if (fine != s_last_fine) {
        set_btn_on(s_fine_btn, lv_obj_get_child(s_fine_btn, 0), fine, COL_ORANGE);
        s_last_fine = fine;
    }
    for (int k = 0; k < PANEL_KNOBS; k++) {
        knob_ui_t *u = &s_knob[k];
        char l[40], v[48];
        float n;
        panel_knob_info(k, l, sizeof(l), v, sizeof(v), &n);
        if (strcmp(l, u->ltxt)) { strcpy(u->ltxt, l); lv_label_set_text(u->label, l); }
        if (strcmp(v, u->vtxt)) { strcpy(u->vtxt, v); lv_label_set_text(u->value, v); }
        int ni = n < 0.f ? -1 : (int)(n * 1000.f + 0.5f);
        if (ni > 1000) ni = 1000;
        if (ni != u->norm) {
            u->norm = ni;
            lv_arc_set_value(u->arc, ni < 0 ? 0 : ni);
            lv_obj_set_style_arc_opa(u->arc, ni < 0 ? LV_OPA_TRANSP : LV_OPA_COVER, LV_PART_INDICATOR);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Presets                                                             */
/* ------------------------------------------------------------------ */
static void bank_cb(lv_event_t *e) { fill_presets((int)(intptr_t)lv_event_get_user_data(e)); }

static void preset_cb(lv_event_t *e)
{
    int slot = (int)(intptr_t)lv_event_get_user_data(e);
    int index = PRESET_INDEX(s_bank, slot);
    if (preset_load(index) == ESP_OK) {
        char m[16];
        snprintf(m, sizeof(m), "preset %d", index);
        web_broadcast(m);
    }
}

static void fill_presets(int bank)
{
    if (bank < 0 || bank >= NUM_ENGINES) bank = 0;
    s_bank = bank;
    for (int i = 0; i < NUM_ENGINES; i++) set_btn_on(s_bank_btn[i], lv_obj_get_child(s_bank_btn[i], 0), i == bank, COL_ORANGE);
    for (int s = 0; s < PRESET_SLOTS; s++) {
        char name[PRESET_NAME_LEN] = "", t[PRESET_NAME_LEN + 8];
        bool ok = preset_get_name(PRESET_INDEX(bank, s), name, sizeof(name));
        snprintf(t, sizeof(t), "%03d  %s", s + 1, ok ? name : "–");
        lv_label_set_text(s_plbl[s], t);
        if (ok) lv_obj_add_flag(s_pbtn[s], LV_OBJ_FLAG_CLICKABLE);
        else lv_obj_remove_flag(s_pbtn[s], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_text_color(s_plbl[s], C(ok ? COL_TEXT : 0x50545C), 0);
    }
    s_last_cur = -2;   /* Markierung neu setzen */
    lv_obj_scroll_to_y(s_plist, 0, LV_ANIM_OFF);
}

static void build_presets(lv_obj_t *body)
{
    /* 14 Bänke (= Engines) in zwei Reihen */
    const int bw = 64, bh = 40;
    for (int i = 0; i < NUM_ENGINES; i++) {
        int x = 6 + (i % 7) * (bw + 3), y = 4 + (i / 7) * (bh + 4);
        s_bank_btn[i] = button(body, x, y, bw, bh, ENG_SHORT[i], &ui_font_16, bank_cb, i, NULL);
    }
    int top = 4 + 2 * (bh + 4) + 4;
    s_plist = box(body, 0, top, SCR_W, BODY_H - top, COL_BG, 0);
    lv_obj_add_flag(s_plist, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(s_plist, LV_DIR_VER);
    lv_obj_set_flex_flow(s_plist, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_all(s_plist, 6, 0);
    lv_obj_set_style_pad_row(s_plist, 6, 0);
    lv_obj_set_style_pad_column(s_plist, 6, 0);
    for (int s = 0; s < PRESET_SLOTS; s++) {
        lv_obj_t *b = lv_obj_create(s_plist);
        lv_obj_remove_style_all(b);
        lv_obj_set_size(b, 231, 48);
        lv_obj_set_style_bg_color(b, C(COL_CARD), 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(b, C(0x3A3F4A), LV_STATE_PRESSED);
        lv_obj_set_style_radius(b, 8, 0);
        lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(b, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
        lv_obj_add_event_cb(b, preset_cb, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)s);
        lv_obj_t *l = label(b, &ui_font_20b, COL_TEXT, "");
        lv_obj_set_width(l, 215);
        lv_label_set_long_mode(l, UI_DOTS);
        lv_obj_align(l, LV_ALIGN_LEFT_MID, 10, 0);
        s_pbtn[s] = b;
        s_plbl[s] = l;
    }
}

static void refresh_presets(void)
{
    int c = preset_current();
    if (c == s_last_cur) return;
    for (int s = 0; s < PRESET_SLOTS; s++) {
        bool on = s_bank >= 0 && c == PRESET_INDEX(s_bank, s);
        lv_obj_set_style_bg_color(s_pbtn[s], C(on ? COL_ORANGE : COL_CARD), 0);
        if (on) lv_obj_set_style_text_color(s_plbl[s], C(0x000000), 0);
        else if (s_last_cur == PRESET_INDEX(s_bank, s) || s_last_cur == -2) {
            /* vorher markierten Platz zurücksetzen (Farbe hängt davon ab, ob der Platz belegt ist) */
            bool used = lv_obj_has_flag(s_pbtn[s], LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_color(s_plbl[s], C(used ? COL_TEXT : 0x50545C), 0);
        }
    }
    s_last_cur = c;
}

/* ------------------------------------------------------------------ */
/* Sequencer (erste Ausbaustufe: Start/Stop, Tempo; Raster folgt)      */
/* ------------------------------------------------------------------ */
static void seq_cb(lv_event_t *e)
{
    const seq_pattern_t *p = seq_get();
    switch ((int)(intptr_t)lv_event_get_user_data(e)) {
    case 0: panel_button(7); break;
    case 1: seq_set_bpm(p->bpm - 1.f); break;
    case 2: seq_set_bpm(p->bpm + 1.f); break;
    }
}

static void build_seq(lv_obj_t *body)
{
    lv_obj_t *b = button(body, 6, 6, SCR_W - 12, 80, "", &ui_font_28b, seq_cb, 0, &s_seq_play_lbl);
    (void)b;
    button(body, 6, 96, 100, 80, "–", &ui_font_40b, seq_cb, 1, NULL);
    s_seq_bpm_lbl = label(body, &ui_font_40b, COL_TEXT, "");
    lv_obj_set_width(s_seq_bpm_lbl, SCR_W - 232);
    lv_obj_set_style_text_align(s_seq_bpm_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(s_seq_bpm_lbl, 116, 112);
    button(body, SCR_W - 106, 96, 100, 80, "+", &ui_font_40b, seq_cb, 2, NULL);
    s_seq_info_lbl = label(body, &ui_font_20, COL_MUTED, "");
    lv_obj_set_pos(s_seq_info_lbl, 10, 196);
    lv_obj_set_width(s_seq_info_lbl, SCR_W - 20);
    lv_label_set_long_mode(s_seq_info_lbl, UI_WRAP);
}

static void refresh_seq(void)
{
    const seq_pattern_t *p = seq_get();
    bool play = seq_is_playing();
    char t[320];
    set_text(s_seq_play_lbl, play ? LV_SYMBOL_STOP "  Stop" : LV_SYMBOL_PLAY "  Start");
    set_btn_on(lv_obj_get_parent(s_seq_play_lbl), s_seq_play_lbl, play, COL_GREEN);
    snprintf(t, sizeof(t), "%.0f BPM", (double)seq_tempo());
    set_text(s_seq_bpm_lbl, t);
    int st = seq_current_step();
    char sst[12] = "–";
    if (st >= 0) snprintf(sst, sizeof(sst), "%d", st + 1);
    snprintf(t, sizeof(t), "Pattern: %s\nLänge %d Schritte · Swing %.0f %% · Gate %.0f %%%s\nSchritt: %s\n\n"
             "Das Raster zum Bearbeiten der Schritte folgt im nächsten Testbuild.",
             p->name[0] ? p->name : "–", p->length, (double)(p->swing * 100.f), (double)(p->gate * 100.f),
             seq_external_clock() ? "\nTakt: MIDI-Clock" : "", sst);
    set_text(s_seq_info_lbl, t);
}

/* ------------------------------------------------------------------ */
/* Spielen (Platzhalter) und System                                    */
/* ------------------------------------------------------------------ */
static void bright_cb(lv_event_t *e)
{
    display_set_brightness((int)lv_slider_get_value(lv_event_get_target_obj(e)));
}

static void build_play(lv_obj_t *body)
{
    lv_obj_t *l = label(body, &ui_font_20, COL_MUTED,
                        "Spielhilfen (Arpeggiator, Layer/Split, Tastatur) folgen in einem der nächsten Testbuilds.\n\n"
                        "Bis dahin: Weboberfläche unter http://" CONFIG_SYNTH_HOSTNAME ".local");
    lv_obj_set_pos(l, 10, 10);
    lv_obj_set_width(l, SCR_W - 20);
    lv_label_set_long_mode(l, UI_WRAP);
}

static void build_system(lv_obj_t *body)
{
    logo(body, 10, 10, 72);
    lv_obj_t *t = label(body, &ui_font_28b, COL_TEXT, "MES");
    lv_obj_set_pos(t, 96, 12);
    t = label(body, &ui_font_16, COL_MUTED, "Multi-Engine Synth");
    lv_obj_set_pos(t, 96, 50);

    s_sys_info = label(body, &ui_font_20, COL_TEXT, "");
    lv_obj_set_pos(s_sys_info, 10, 100);
    lv_obj_set_width(s_sys_info, SCR_W - 20);
    lv_label_set_long_mode(s_sys_info, UI_WRAP);

    t = label(body, &ui_font_20b, COL_TEXT, "Helligkeit");
    lv_obj_set_pos(t, 10, 420);
    lv_obj_t *s = lv_slider_create(body);
    lv_obj_set_pos(s, 30, 470);
    lv_obj_set_size(s, SCR_W - 60, 24);
    lv_slider_set_range(s, 10, 100);
    lv_slider_set_value(s, 100, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s, C(COL_ORANGE), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s, C(COL_ORANGE), LV_PART_KNOB);
    lv_obj_add_event_cb(s, bright_cb, LV_EVENT_VALUE_CHANGED, NULL);
}

static void ip_of(const char *key, char *out, int len)
{
    esp_netif_ip_info_t ip;
    esp_netif_t *n = esp_netif_get_handle_from_ifkey(key);
    if (n && esp_netif_get_ip_info(n, &ip) == ESP_OK && ip.ip.addr) snprintf(out, len, IPSTR, IP2STR(&ip.ip));
    else out[0] = 0;
}

static void refresh_system(void)
{
    char ip[20], t[320];
    const char *mode = wifi_is_connected() ? "verbunden" : wifi_is_ap_mode() ? "eigener Access Point" : "nicht verbunden";
    ip_of(wifi_is_ap_mode() ? "WIFI_AP_DEF" : "WIFI_STA_DEF", ip, sizeof(ip));
    snprintf(t, sizeof(t),
             "Firmware %s\n\nWLAN: %s\nAdresse: %s\nhttp://%s.local\n\nEngine: %s\nAktive Stimmen: %d\n"
             "Freier Speicher: %u kB intern, %u kB PSRAM",
             s_version, mode, ip[0] ? ip : "–", CONFIG_SYNTH_HOSTNAME,
             synth_engine_name((int)synth_get_param(P_ENGINE)), synth_active_voices(),
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
    set_text(s_sys_info, t);
}

/* ------------------------------------------------------------------ */
/* Kopfzeile, Meldungen                                                */
/* ------------------------------------------------------------------ */
static void refresh_header(bool slow)
{
    int e = (int)synth_get_param(P_ENGINE);
    set_text(s_eng_lbl, synth_engine_name(e));
    if (slow) {
        char name[PRESET_NAME_LEN] = "", t[PRESET_NAME_LEN + 8];
        int c = preset_current();
        if (c >= 0 && preset_get_name(c, name, sizeof(name))) snprintf(t, sizeof(t), "%03d  %s", c % PRESET_SLOTS + 1, name);
        else snprintf(t, sizeof(t), "Kein Preset");
        set_text(s_preset_lbl, t);
    }
    bool play = seq_is_playing();
    set_text(s_play_lbl, play ? LV_SYMBOL_STOP : LV_SYMBOL_PLAY);
    set_btn_on(s_play_btn, s_play_lbl, play, COL_GREEN);

    const char *m = panel_message();
    if (m) {
        set_text(lv_obj_get_child(s_toast, 0), m);
        lv_obj_remove_flag(s_toast, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_toast, LV_OBJ_FLAG_HIDDEN);
    }
}

/* ------------------------------------------------------------------ */
esp_err_t ui_lvgl_init(const char *version)
{
    s_panel = (esp_lcd_panel_handle_t)display_panel_handle();
    s_tp = (esp_lcd_touch_handle_t)display_touch_handle();
    if (!s_panel) return ESP_ERR_INVALID_STATE;
    s_version = version ? version : "";

    lv_init();
    lv_tick_set_cb(tick_cb);
    s_disp = lv_display_create(SCR_W, SCR_H);
    lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);
    size_t bytes = SCR_W * BUF_LINES * 2;
    void *b1 = heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    void *b2 = heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    if (!b1) b1 = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
    if (!b2) b2 = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
    if (!b1 || !b2) return ESP_ERR_NO_MEM;
    lv_display_set_buffers(s_disp, b1, b2, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(s_disp, flush_cb);

    if (s_tp) {
        s_indev = lv_indev_create();
        lv_indev_set_type(s_indev, LV_INDEV_TYPE_POINTER);
        lv_indev_set_read_cb(s_indev, touch_cb);
        lv_indev_set_display(s_indev, s_disp);
        lv_indev_set_long_press_time(s_indev, 800);
    }
    lv_theme_t *th = lv_theme_default_init(s_disp, C(COL_ORANGE), C(0x5AA2F0), true, &ui_font_16);
    lv_display_set_theme(s_disp, th);

    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, C(COL_BG), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    build_header(scr);
    for (int i = 0; i < SCR_COUNT; i++) {
        s_body[i] = box(scr, 0, HEAD_H, SCR_W, BODY_H, COL_BG, 0);
        lv_obj_add_flag(s_body[i], LV_OBJ_FLAG_HIDDEN);
    }
    build_klang(s_body[SCR_KLANG]);
    build_presets(s_body[SCR_PRESETS]);
    build_seq(s_body[SCR_SEQ]);
    build_play(s_body[SCR_PLAY]);
    build_system(s_body[SCR_SYSTEM]);
    build_nav(scr);

    /* kurze Meldungen über der Navigation */
    s_toast = box(lv_layer_top(), 40, SCR_H - NAV_H - 76, SCR_W - 80, 60, COL_ORANGE, 12);
    lv_obj_t *tl = label(s_toast, &ui_font_20b, 0x000000, "");
    lv_obj_set_width(tl, SCR_W - 100);
    lv_obj_set_style_text_align(tl, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(tl, UI_DOTS);
    lv_obj_center(tl);
    lv_obj_add_flag(s_toast, LV_OBJ_FLAG_HIDDEN);

    show_screen(SCR_KLANG);
    refresh_header(true);
    refresh_klang();

    /* Startbild: Logo, Wortmarke, Version – verschwindet nach 1,5 s */
    lv_obj_t *sp = box(lv_layer_top(), 0, 0, SCR_W, SCR_H, COL_BG, 0);
    logo(sp, (SCR_W - 200) / 2, 220, 200);
    lv_obj_t *w = label(sp, &ui_font_40b, COL_TEXT, "MES");
    lv_obj_align(w, LV_ALIGN_TOP_MID, 0, 450);
    w = label(sp, &ui_font_20, COL_MUTED, "Multi-Engine Synth");
    lv_obj_align(w, LV_ALIGN_TOP_MID, 0, 506);
    w = label(sp, &ui_font_16, COL_MUTED, s_version);
    lv_obj_align(w, LV_ALIGN_TOP_MID, 0, 540);
    lv_obj_delete_delayed(sp, 1500);

    ESP_LOGI(TAG, "LVGL %d.%d.%d: Touch-Oberfläche %dx%d bereit%s", LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR,
             LVGL_VERSION_PATCH, SCR_W, SCR_H, s_tp ? "" : " (ohne Touch)");
    return ESP_OK;
}

void ui_lvgl_tick(uint32_t now_ms)
{
    static uint32_t last_fast, last_slow;
    if (now_ms - last_fast >= 80) {
        bool slow = now_ms - last_slow >= 1000;
        if (slow) last_slow = now_ms;
        last_fast = now_ms;
        refresh_header(slow);
        switch (s_screen) {
        case SCR_KLANG:   refresh_klang(); break;
        case SCR_PRESETS: refresh_presets(); break;
        case SCR_SEQ:     refresh_seq(); break;
        case SCR_SYSTEM:  if (slow) refresh_system(); break;
        default: break;
        }
    }
    lv_timer_handler();
}
