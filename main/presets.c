/*
 * Presets: je Engine eine Bank mit 128 Plätzen im NVS (siehe presets.h).
 * Die ersten Plätze jeder Bank haben Werksklänge als Vorgabe (presets_factory.c).
 */
#include <stdio.h>
#include <string.h>
#include "nvs.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "synth.h"
#include "presets.h"
#include "seq.h"

static const char *TAG = "presets";
#define NVS_NS     "mes_presets"
#define BLOB_MAGIC (0x4D455300u | NUM_PARAMS)   /* "MES" + Parameterzahl */

typedef struct {
    uint32_t magic;
    char     name[PRESET_NAME_LEN];
    float    p[NUM_PARAMS];
} preset_blob_t;

static int s_current = -1;
static SemaphoreHandle_t s_lock;

static void lock(void)
{
    if (!s_lock) s_lock = xSemaphoreCreateMutex();
    xSemaphoreTake(s_lock, portMAX_DELAY);
}
static void unlock(void) { xSemaphoreGive(s_lock); }

static bool valid(int index) { return index >= 0 && index < PRESET_TOTAL; }

/* NVS-Schlüssel "e<bank>p<platz>", höchstens 15 Zeichen */
static void key_for(int index, char *key)
{
    snprintf(key, 16, "e%02up%03u", (unsigned)(index / PRESET_SLOTS) % 100u, (unsigned)(index % PRESET_SLOTS) % 1000u);
}

static bool read_blob(int index, preset_blob_t *b)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) return false;
    char key[16];
    key_for(index, key);
    size_t len = sizeof(*b);
    esp_err_t err = nvs_get_blob(h, key, b, &len);
    nvs_close(h);
    return err == ESP_OK && len == sizeof(*b) && b->magic == BLOB_MAGIC;
}

static esp_err_t write_blob(int index, const preset_blob_t *b)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    char key[16];
    key_for(index, key);
    err = nvs_set_blob(h, key, b, sizeof(*b));
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err;
}

static bool get_unlocked(int index, char *name, int name_len, float *values)
{
    preset_blob_t b;
    if (read_blob(index, &b)) {
        if (name) snprintf(name, name_len, "%s", b.name);
        if (values) memcpy(values, b.p, sizeof(b.p));
        return true;
    }
    const char *fn = preset_factory_name(index);
    if (!fn) return false;
    if (name) snprintf(name, name_len, "%s", fn);
    if (values) preset_factory_values(index, values);
    return true;
}

esp_err_t preset_load(int index)
{
    if (!valid(index)) return ESP_ERR_INVALID_ARG;
    float v[NUM_PARAMS];
    lock();
    bool ok = get_unlocked(index, NULL, 0, v);
    if (ok) {
        v[P_ENGINE] = (float)(index / PRESET_SLOTS);   /* Bank bestimmt die Engine */
        synth_set_all(v);
        s_current = index;
        ESP_LOGI(TAG, "Preset %d/%d geladen", index / PRESET_SLOTS + 1, index % PRESET_SLOTS + 1);
    }
    unlock();
    return ok ? ESP_OK : ESP_ERR_NOT_FOUND;
}

esp_err_t preset_save(int index, const char *name)
{
    if (!valid(index)) return ESP_ERR_INVALID_ARG;
    if (index / PRESET_SLOTS != (int)synth_get_param(P_ENGINE)) return ESP_ERR_INVALID_STATE;
    preset_blob_t b = { .magic = BLOB_MAGIC };
    lock();
    if (name && name[0]) strlcpy(b.name, name, sizeof(b.name));
    else if (!get_unlocked(index, b.name, sizeof(b.name), NULL))
        snprintf(b.name, sizeof(b.name), "Preset %d", index % PRESET_SLOTS + 1);
    synth_get_all(b.p);
    esp_err_t err = write_blob(index, &b);
    if (err == ESP_OK) {
        s_current = index;
        ESP_LOGI(TAG, "Preset %d/%d '%s' gespeichert", index / PRESET_SLOTS + 1, index % PRESET_SLOTS + 1, b.name);
    }
    unlock();
    return err;
}

esp_err_t preset_put(int index, const char *name, const float *values)
{
    if (!valid(index) || !values) return ESP_ERR_INVALID_ARG;
    preset_blob_t b = { .magic = BLOB_MAGIC };
    strlcpy(b.name, (name && name[0]) ? name : "Import", sizeof(b.name));
    memcpy(b.p, values, sizeof(b.p));
    b.p[P_ENGINE] = (float)(index / PRESET_SLOTS);
    lock();
    esp_err_t err = write_blob(index, &b);
    unlock();
    return err;
}

bool preset_get(int index, char *name, int name_len, float *values)
{
    if (!valid(index)) return false;
    lock();
    bool ok = get_unlocked(index, name, name_len, values);
    unlock();
    return ok;
}

esp_err_t preset_erase(int index)
{
    if (!valid(index)) return ESP_ERR_INVALID_ARG;
    lock();
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        char key[16];
        key_for(index, key);
        err = nvs_erase_key(h, key);
        if (err == ESP_ERR_NVS_NOT_FOUND) err = ESP_OK;
        if (err == ESP_OK) err = nvs_commit(h);
        nvs_close(h);
    }
    unlock();
    return err;
}

int preset_current(void) { return s_current; }

/* Namen für JSON entschärfen: Anführungszeichen, Backslash und Steuerzeichen raus */
static void json_safe(char *s)
{
    for (; *s; s++) if (*s == '"' || *s == '\\' || (unsigned char)*s < 0x20) *s = '\'';
}

size_t preset_list_json(int bank, char *buf, size_t cap)
{
    size_t n = snprintf(buf, cap, "[");
    if (bank < 0 || bank >= PRESET_BANKS) bank = 0;
    lock();
    for (int i = 0; i < PRESET_SLOTS && n < cap; i++) {
        char name[PRESET_NAME_LEN];
        if (get_unlocked(PRESET_INDEX(bank, i), name, sizeof(name), NULL)) {
            json_safe(name);
            n += snprintf(buf + n, cap - n, "%s\"%s\"", i ? "," : "", name);
        } else {
            n += snprintf(buf + n, cap - n, "%snull", i ? "," : "");
        }
    }
    unlock();
    if (n < cap) n += snprintf(buf + n, cap - n, "]");
    return n;
}

bool preset_get_name(int index, char *buf, int len)
{
    if (!valid(index)) return false;
    lock();
    bool ok = get_unlocked(index, buf, len, NULL);
    unlock();
    return ok;
}

/* ------------------------------------------------------------------ */
/* Zuletzt gewähltes Preset je Engine                                  */
/* ------------------------------------------------------------------ */
static uint8_t  s_last[PRESET_BANKS];   /* Platz je Bank, 0xFF = noch keiner */
static bool     s_last_ok, s_last_dirty;
static uint32_t s_last_ms, s_quiet_ms;
static int      s_eng_seen = -1, s_eng_wait;

static void last_init(void)
{
    memset(s_last, 0xFF, sizeof(s_last));
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) == ESP_OK) {
        size_t n = sizeof(s_last);
        if (nvs_get_blob(h, "lastp", s_last, &n) != ESP_OK || n != sizeof(s_last)) memset(s_last, 0xFF, sizeof(s_last));
        nvs_close(h);
    }
    s_last_ok = true;
}

int preset_poll(uint32_t now_ms)
{
    if (!s_last_ok) last_init();
    int e = (int)synth_get_param(P_ENGINE), cur = s_current, loaded = -1;
    if (cur >= 0 && cur / PRESET_SLOTS == e) {
        /* aktuelles Preset passt zur Engine: als zuletzt gewähltes merken */
        uint8_t slot = (uint8_t)(cur % PRESET_SLOTS);
        if (s_last[e] != slot) { s_last[e] = slot; s_last_dirty = true; s_last_ms = now_ms; }
        s_eng_seen = e; s_eng_wait = 0;
    } else if (s_eng_seen < 0) {
        s_eng_seen = e;                              /* Start: nichts nachladen */
    } else if (e != s_eng_seen) {
        /* Engine gewechselt, ohne dass ein Preset dieser Bank geladen wurde (Weboberfläche, Panel, MIDI-CC 3).
         * Einen Durchlauf abwarten, falls gerade ein Preset geladen wird. Dann das zuletzt gewählte Preset
         * der Engine laden, sonst Platz 1, sonst den nächsten belegten Platz. */
        if (++s_eng_wait >= 2) {
            int first = s_last[e] < PRESET_SLOTS ? s_last[e] : 0;
            if (preset_load(PRESET_INDEX(e, first)) == ESP_OK) loaded = PRESET_INDEX(e, first);
            for (int slot = 0; slot < PRESET_SLOTS && loaded < 0; slot++)   /* dann Platz 1, 2, … */
                if (slot != first && preset_load(PRESET_INDEX(e, slot)) == ESP_OK) loaded = PRESET_INDEX(e, slot);
            s_eng_seen = e; s_eng_wait = 0;
        }
    }
    /* Ein Flash-Schreibvorgang hält den Cache an und damit kurz auch den Audio-Task (Spitzen bis über 200 %).
     * Deshalb nur speichern, wenn seit 3 s nichts klingt und der Sequencer steht. */
    if (synth_active_voices() > 0 || seq_is_playing()) s_quiet_ms = now_ms;
    if (s_last_dirty && now_ms - s_last_ms > 2000 && now_ms - s_quiet_ms > 3000) {
        s_last_dirty = false;
        nvs_handle_t h;
        if (nvs_open(NVS_NS, NVS_READWRITE, &h) == ESP_OK) {
            if (nvs_set_blob(h, "lastp", s_last, sizeof(s_last)) == ESP_OK) nvs_commit(h);
            nvs_close(h);
        }
    }
    return loaded;
}
