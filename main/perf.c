#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "synth.h"
#include "presets.h"
#include "perf.h"
#include "midi_din.h"

static const char *TAG = "perf";

typedef struct {
    uint32_t     magic;
    synth_perf_t p;
    int16_t      layer_b;      /* Preset-Index für Sound B, -1 = keiner */
    uint8_t      midi_out;     /* Sequencer-/Arp-Noten per USB-MIDI senden */
    uint8_t      lcd_flip;     /* Displayfarben umgekehrt invertieren (war Reserve-Byte) */
} perf_cfg_t;

#define PERF_MAGIC 0x50524631u   /* "PRF1" */

static perf_cfg_t s_cfg;
static bool       s_dirty, s_learn_dirty;
static uint8_t    s_fx_off;          /* interne Effekte aus (eigener NVS-Eintrag, damit "cfg" gleich bleibt) */
static uint8_t    s_rev_lite;        /* Hall „Sparsam“ (halbe Rate) */
static uint8_t    s_vlimit;          /* Stimmenlimit, 0 = alle; 1–2 = Qualitätsstufe */
static uint8_t    s_lcd_rot;         /* Display um 180° drehen (eigener NVS-Eintrag) */
static uint8_t    s_din_out;         /* Sequencer-/Arp-Noten an die MIDI-Buchse */
static uint8_t    s_din_thru;        /* MIDI-Buchse: Eingang an den Ausgang durchreichen */
static uint32_t   s_dirty_ms;
static char       s_msg[48];
static void     (*s_lcd_hook)(bool, bool);

void perf_set_lcd_hook(void (*fn)(bool flip, bool rot180))
{
    s_lcd_hook = fn;
    if (fn) fn(s_cfg.lcd_flip != 0, s_lcd_rot != 0);
}

static uint32_t now_ms(void) { return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS); }

static void apply_layer_b(void)
{
    static float v[NUM_PARAMS];
    char name[24];
    if (s_cfg.layer_b >= 0 && preset_get(s_cfg.layer_b, name, sizeof(name), v)) synth_set_layer_params(v);
    else synth_set_layer_params(NULL);
}

void perf_init(void)
{
    memset(&s_cfg, 0, sizeof(s_cfg));
    synth_perf_defaults(&s_cfg.p);
    s_cfg.layer_b = -1;
    nvs_handle_t h;
    if (nvs_open("perf", NVS_READONLY, &h) == ESP_OK) {
        perf_cfg_t c;
        size_t n = sizeof(c);
        if (nvs_get_blob(h, "cfg", &c, &n) == ESP_OK && n == sizeof(c) && c.magic == PERF_MAGIC) s_cfg = c;
        int8_t l[128];
        n = sizeof(l);
        if (nvs_get_blob(h, "learn", l, &n) == ESP_OK && n == sizeof(l))
            for (int i = 0; i < 128; i++) synth_learn_set((uint8_t)i, l[i]);
        nvs_get_u8(h, "fxoff", &s_fx_off);
        nvs_get_u8(h, "revlite", &s_rev_lite);
        nvs_get_u8(h, "vlimit", &s_vlimit);
        nvs_get_u8(h, "lcdrot", &s_lcd_rot);
        nvs_get_u8(h, "dinout", &s_din_out);
        nvs_get_u8(h, "dinthru", &s_din_thru);
        nvs_close(h);
    }
    s_cfg.magic = PERF_MAGIC;
    midi_din_set_thru(s_din_thru != 0);
    synth_set_perf(&s_cfg.p);
    synth_get_perf(&s_cfg.p);   /* begrenzte Werte übernehmen */
    apply_layer_b();
    synth_set_fx_off(s_fx_off != 0);
    synth_set_reverb_lite(s_rev_lite != 0);
    synth_set_voice_limit(s_vlimit);
    s_vlimit = (uint8_t)synth_voice_limit();
    ESP_LOGI(TAG, "Interne Effekte %s, Hall %s, Stimmenlimit %d", s_fx_off ? "aus" : "an",
             s_rev_lite ? "sparsam" : "voll", s_vlimit);
    ESP_LOGI(TAG, "Arp %s, Layer-Modus %d, Sound B %d, MIDI-Ausgang %s", s_cfg.p.arp_on ? "an" : "aus",
             s_cfg.p.layer_mode, s_cfg.layer_b, s_cfg.midi_out ? "an" : "aus");
}

void perf_reapply(void)
{
    synth_set_perf(&s_cfg.p);
    apply_layer_b();
    synth_set_fx_off(s_fx_off != 0);
    synth_set_reverb_lite(s_rev_lite != 0);
    synth_set_voice_limit(s_vlimit);
}

bool perf_midi_out(void) { return s_cfg.midi_out; }
bool perf_din_out(void)  { return s_din_out; }

bool perf_set(const char *k, float v)
{
    synth_perf_t *p = &s_cfg.p;
    int i = (int)(v + (v < 0 ? -0.5f : 0.5f));
    if      (!strcmp(k, "arp"))      p->arp_on = i != 0;
    else if (!strcmp(k, "arpmode"))  p->arp_mode = (uint8_t)i;
    else if (!strcmp(k, "arprate"))  p->arp_rate = (uint8_t)i;
    else if (!strcmp(k, "arpoct"))   p->arp_oct = (uint8_t)i;
    else if (!strcmp(k, "arpgate"))  p->arp_gate = v;
    else if (!strcmp(k, "arplatch")) p->arp_latch = i != 0;
    else if (!strcmp(k, "layer"))    p->layer_mode = (uint8_t)i;
    else if (!strcmp(k, "split"))    p->split = (uint8_t)(i < 0 ? 0 : i > 127 ? 127 : i);
    else if (!strcmp(k, "layeroct")) p->layer_oct = (int8_t)i;
    else if (!strcmp(k, "layerlvl")) p->layer_level = v;
    else if (!strcmp(k, "midiout"))  s_cfg.midi_out = i != 0;
    else if (!strcmp(k, "dinout"))   s_din_out = i != 0;
    else if (!strcmp(k, "dinthru")) { s_din_thru = i != 0; midi_din_set_thru(s_din_thru); }
    else if (!strcmp(k, "fxoff"))   { s_fx_off = i != 0; synth_set_fx_off(s_fx_off); }
    else if (!strcmp(k, "revlite")) { s_rev_lite = i != 0; synth_set_reverb_lite(s_rev_lite); }
    else if (!strcmp(k, "vlimit"))  { synth_set_voice_limit(i); s_vlimit = (uint8_t)synth_voice_limit(); }
    else if (!strcmp(k, "lcdflip")) { s_cfg.lcd_flip = i != 0; if (s_lcd_hook) s_lcd_hook(s_cfg.lcd_flip, s_lcd_rot); }
    else if (!strcmp(k, "lcdrot"))  { s_lcd_rot = i != 0; if (s_lcd_hook) s_lcd_hook(s_cfg.lcd_flip, s_lcd_rot); }
    else if (!strcmp(k, "layerb")) {
        s_cfg.layer_b = (int16_t)(i >= 0 && i < PRESET_TOTAL ? i : -1);
        apply_layer_b();
    } else return false;
    synth_set_perf(p);
    synth_get_perf(p);
    s_dirty = true;
    s_dirty_ms = now_ms();
    return true;
}

void perf_learn_clear(int param)
{
    for (int i = 0; i < 128; i++)
        if (param < 0 ? synth_learn_get((uint8_t)i) >= 0 : synth_learn_get((uint8_t)i) == param) synth_learn_set((uint8_t)i, -1);
    s_learn_dirty = true;
    s_dirty_ms = now_ms();
}

size_t perf_json(char *b, size_t cap)
{
    const synth_perf_t *p = &s_cfg.p;
    char bname[24] = "";
    if (s_cfg.layer_b >= 0) preset_get_name(s_cfg.layer_b, bname, sizeof(bname));
    for (char *c = bname; *c; c++) if (*c == '"' || *c == '\\') *c = '\'';
    size_t n = snprintf(b, cap,
        "{\"arp\":%d,\"arpmode\":%d,\"arprate\":%d,\"arpoct\":%d,\"arpgate\":%.2f,\"arplatch\":%d,"
        "\"layer\":%d,\"split\":%d,\"layeroct\":%d,\"layerlvl\":%.2f,\"layerb\":%d,\"layerbname\":\"%s\",\"layereng\":%d,"
        "\"midiout\":%d,\"din\":%d,\"dinout\":%d,\"dinthru\":%d,\"lcdflip\":%d,\"lcdrot\":%d,\"fxoff\":%d,\"revlite\":%d,\"vlimit\":%d,\"learnarm\":%d,\"learn\":[",
        p->arp_on, p->arp_mode, p->arp_rate, p->arp_oct, (double)p->arp_gate, p->arp_latch,
        p->layer_mode, p->split, p->layer_oct, (double)p->layer_level, s_cfg.layer_b, bname, synth_layer_engine(),
        s_cfg.midi_out, midi_din_available(), s_din_out, s_din_thru, s_cfg.lcd_flip, s_lcd_rot, s_fx_off, s_rev_lite, s_vlimit, synth_learn_armed());
    bool first = true;
    for (int i = 0; i < 128 && n < cap; i++) {
        int prm = synth_learn_get((uint8_t)i);
        if (prm < 0) continue;
        n += snprintf(b + n, cap - n, "%s[%d,%d]", first ? "" : ",", i, prm);
        first = false;
    }
    if (n < cap) n += snprintf(b + n, cap - n, "]}");
    return n;
}

const char *perf_poll(void)
{
    const char *msg = NULL;
    int ev = synth_learn_take_event();
    if (ev >= 0) {
        snprintf(s_msg, sizeof(s_msg), "learn %d %d", ev & 255, ev >> 8);
        msg = s_msg;
        s_learn_dirty = true;
        s_dirty_ms = now_ms();
    }
    /* Speichern erst 2 s nach der letzten Änderung (schont den Flash beim Drehen an Reglern) */
    if ((s_dirty || s_learn_dirty) && now_ms() - s_dirty_ms > 2000) {
        nvs_handle_t h;
        if (nvs_open("perf", NVS_READWRITE, &h) == ESP_OK) {
            if (s_dirty) { nvs_set_blob(h, "cfg", &s_cfg, sizeof(s_cfg)); nvs_set_u8(h, "fxoff", s_fx_off);
                          nvs_set_u8(h, "revlite", s_rev_lite); nvs_set_u8(h, "vlimit", s_vlimit);
                          nvs_set_u8(h, "lcdrot", s_lcd_rot);
                          nvs_set_u8(h, "dinout", s_din_out); nvs_set_u8(h, "dinthru", s_din_thru); }
            if (s_learn_dirty) {
                int8_t l[128];
                for (int i = 0; i < 128; i++) l[i] = (int8_t)synth_learn_get((uint8_t)i);
                nvs_set_blob(h, "learn", l, sizeof(l));
            }
            nvs_commit(h);
            nvs_close(h);
        }
        s_dirty = s_learn_dirty = false;
    }
    return msg;
}
