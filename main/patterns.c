/*
 * Sequencer-Patterns: je Engine eine Bank mit 128 Plätzen (13 × 128) im NVS.
 * Nicht selbst belegte Plätze liefern das Werks-Pattern (seq_factory.c).
 */
#include <stdio.h>
#include <string.h>
#include "nvs.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "seq.h"
#include "presets.h"
#include "patterns.h"

static const char *TAG = "patterns";
#define NVS_NS "mes_patterns"   /* neuer Namensraum: die 64 Plätze bis 0.9.0 lagen in "patterns" */

static int s_current = 0;
static SemaphoreHandle_t s_lock;

static void lock(void)
{
    if (!s_lock) s_lock = xSemaphoreCreateMutex();
    xSemaphoreTake(s_lock, portMAX_DELAY);
}
static void unlock(void) { xSemaphoreGive(s_lock); }

static bool valid(int slot) { return slot >= 0 && slot < PATTERN_TOTAL; }
static void key_for(int slot, char *key)
{
    snprintf(key, 16, "b%02up%03u", (unsigned)(slot / PATTERN_SLOTS) % 100u, (unsigned)(slot % PATTERN_SLOTS) % 1000u);
}

static bool read_slot(int slot, seq_pattern_t *p)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) return false;
    char key[16];
    key_for(slot, key);
    size_t len = sizeof(*p);
    esp_err_t err = nvs_get_blob(h, key, p, &len);
    nvs_close(h);
    return err == ESP_OK && len == sizeof(*p) && p->magic == SEQ_MAGIC;
}

static bool get_slot(int slot, seq_pattern_t *p)
{
    return read_slot(slot, p) || seq_factory_get(slot, p);
}

esp_err_t pattern_load(int slot, bool with_sound)
{
    if (!valid(slot)) return ESP_ERR_INVALID_ARG;
    seq_pattern_t p;
    lock();
    bool ok = get_slot(slot, &p);
    unlock();
    if (!ok) return ESP_ERR_NOT_FOUND;
    seq_load(&p);
    s_current = slot;
    if (with_sound && p.preset >= 0) preset_load(p.preset);
    ESP_LOGI(TAG, "Pattern %d/%d '%s' geladen", slot / PATTERN_SLOTS, slot % PATTERN_SLOTS + 1, p.name);
    return ESP_OK;
}

esp_err_t pattern_save(int slot, const char *name)
{
    if (!valid(slot)) return ESP_ERR_INVALID_ARG;
    if (name && name[0]) seq_set_name(name);
    seq_pattern_t p;
    memcpy(&p, seq_get(), sizeof(p));
    p.magic = SEQ_MAGIC;
    if (!p.name[0]) snprintf(p.name, sizeof(p.name), "Pattern %d", slot % PATTERN_SLOTS + 1);
    lock();
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        char key[16];
        key_for(slot, key);
        err = nvs_set_blob(h, key, &p, sizeof(p));
        if (err == ESP_OK) err = nvs_commit(h);
        nvs_close(h);
    }
    unlock();
    if (err == ESP_OK) s_current = slot;
    return err;
}

esp_err_t pattern_erase(int slot)
{
    if (!valid(slot)) return ESP_ERR_INVALID_ARG;
    lock();
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        char key[16];
        key_for(slot, key);
        err = nvs_erase_key(h, key);
        if (err == ESP_ERR_NVS_NOT_FOUND) err = ESP_OK;
        if (err == ESP_OK) err = nvs_commit(h);
        nvs_close(h);
    }
    unlock();
    return err;
}

int pattern_current(void) { return s_current; }

/* Kette: nächstes Pattern vorbereiten; es übernimmt am Ende des laufenden Durchlaufs */
static int s_queued = -1;
static uint32_t s_seen_serial;
esp_err_t pattern_queue(int slot)
{
    if (!valid(slot)) return ESP_ERR_INVALID_ARG;
    seq_pattern_t p;
    lock();
    bool ok = get_slot(slot, &p);
    unlock();
    if (!ok) return ESP_ERR_NOT_FOUND;
    seq_load_next(&p);
    s_queued = slot;
    return ESP_OK;
}

bool pattern_poll_switch(void)
{
    uint32_t sr = seq_serial();
    if (sr == s_seen_serial) return false;
    s_seen_serial = sr;
    if (s_queued >= 0) { s_current = s_queued; s_queued = -1; }
    return true;
}

bool pattern_get(int slot, seq_pattern_t *p)
{
    if (!valid(slot)) return false;
    lock();
    bool ok = get_slot(slot, p);
    unlock();
    return ok;
}

bool pattern_get_user(int slot, seq_pattern_t *p)
{
    if (!valid(slot)) return false;
    lock();
    bool ok = read_slot(slot, p);
    unlock();
    return ok;
}

esp_err_t pattern_put(int slot, const seq_pattern_t *src)
{
    if (!valid(slot)) return ESP_ERR_INVALID_ARG;
    seq_pattern_t p;
    memcpy(&p, src, sizeof(p));
    p.magic = SEQ_MAGIC;
    p.name[SEQ_NAME_LEN - 1] = 0;
    lock();
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        char key[16];
        key_for(slot, key);
        err = nvs_set_blob(h, key, &p, sizeof(p));
        if (err == ESP_OK) err = nvs_commit(h);
        nvs_close(h);
    }
    unlock();
    return err;
}

static void json_safe(char *s)
{
    for (; *s; s++) if (*s == '"' || *s == '\\' || (unsigned char)*s < 0x20) *s = '\'';
}

size_t pattern_list_json(int bank, char *buf, size_t cap)
{
    if (bank < 0 || bank >= PATTERN_BANKS) bank = 0;
    size_t n = snprintf(buf, cap, "[");
    lock();
    for (int i = 0; i < PATTERN_SLOTS && n < cap; i++) {
        seq_pattern_t p;
        if (get_slot(PATTERN_INDEX(bank, i), &p)) {
            p.name[SEQ_NAME_LEN - 1] = 0;
            json_safe(p.name);
            n += snprintf(buf + n, cap - n, "%s\"%s\"", i ? "," : "", p.name);
        } else {
            n += snprintf(buf + n, cap - n, "%snull", i ? "," : "");
        }
    }
    unlock();
    if (n < cap) n += snprintf(buf + n, cap - n, "]");
    return n;
}

size_t pattern_state_json(char *buf, size_t cap)
{
    const seq_pattern_t *p = seq_get();
    int bank = (int)synth_get_param(P_ENGINE);
    char name[SEQ_NAME_LEN];
    strlcpy(name, p->name, sizeof(name));
    json_safe(name);
    size_t n = snprintf(buf, cap,
                        "{\"name\":\"%s\",\"bpm\":%g,\"swing\":%g,\"gate\":%g,\"length\":%d,\"base\":%d,"
                        "\"preset\":%d,\"playing\":%s,\"ext\":%s,\"slot\":%d,\"pbank\":%d,\"pbs\":%d,\"chain\":%d,\"repeats\":%d,"
                        "\"maxlen\":%d,\"steps\":[",
                        name, p->bpm, p->swing, p->gate, p->length, p->base_note, p->preset,
                        seq_is_playing() ? "true" : "false", seq_external_clock() ? "true" : "false", s_current,
                        bank, PATTERN_SLOTS, p->chain, p->repeats ? p->repeats : 1, SEQ_STEPS);
    for (int i = 0; i < SEQ_STEPS && n < cap; i++)
        n += snprintf(buf + n, cap - n, "%s[%lu,%u,%u,%u,%u]", i ? "," : "",
                      (unsigned long)p->steps[i].notes, (unsigned)p->steps[i].flags, (unsigned)p->steps[i].vel,
                      (unsigned)p->steps[i].prob, (unsigned)p->steps[i].ratchet);
    if (n < cap) n += snprintf(buf + n, cap - n, "],\"patterns\":");
    if (n < cap) n += pattern_list_json(bank, buf + n, cap - n);
    if (n < cap) n += snprintf(buf + n, cap - n, "}");
    return n;
}

bool pattern_get_name(int slot, char *buf, int len)
{
    if (!valid(slot)) return false;
    seq_pattern_t p;
    lock();
    bool ok = get_slot(slot, &p);
    unlock();
    if (ok) { p.name[SEQ_NAME_LEN - 1] = 0; snprintf(buf, len, "%s", p.name); }
    return ok;
}
