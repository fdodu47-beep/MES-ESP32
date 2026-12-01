/*
 * Presets: 16 Speicherplätze im NVS, Slots 1-6 haben Werksklänge als Vorgabe.
 */
#include <stdio.h>
#include <string.h>
#include "nvs.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "synth.h"
#include "presets.h"

static const char *TAG = "presets";
#define NVS_NS     "presets"
#define BLOB_MAGIC (0x53594E00u | NUM_PARAMS)   /* ändert sich, wenn Parameter dazukommen */

typedef struct {
    uint32_t magic;
    char     name[PRESET_NAME_LEN];
    float    p[NUM_PARAMS];
} preset_blob_t;

typedef struct { int id; float v; } pv_t;
typedef struct { const char *name; pv_t v[16]; } factory_t;

/* Werksklänge: nur Abweichungen von den Standardwerten. Ende der Liste: id = -1 */
static const factory_t s_factory[] = {
    {"Init", {{-1, 0}}},
    {"Warm Pad", {{P_AENV_A, 0.6f}, {P_AENV_R, 1.2f}, {P_AENV_S, 0.8f}, {P_CUTOFF, 900}, {P_FLT_ENV, 1.0f},
                  {P_OSC2_FINE, 12}, {P_LFO_RATE, 0.3f}, {P_LFO_FILTER, 0.5f}, {P_DLY_MIX, 0.3f}, {P_DLY_FB, 0.5f}, {-1, 0}}},
    {"Acid Bass", {{P_OSC1_WAVE, 0}, {P_OSC2_SEMI, -12}, {P_AENV_D, 0.25f}, {P_AENV_S, 0}, {P_CUTOFF, 220},
                   {P_RESO, 0.8f}, {P_FLT_ENV, 4}, {P_FENV_D, 0.18f}, {P_FENV_S, 0}, {P_DLY_MIX, 0.1f}, {-1, 0}}},
    {"Square Lead", {{P_OSC1_WAVE, 1}, {P_OSC2_WAVE, 0}, {P_PW, 0.3f}, {P_CUTOFF, 2500}, {P_FLT_ENV, 1.5f},
                     {P_LFO_RATE, 5.5f}, {P_DLY_MIX, 0.35f}, {P_DLY_FB, 0.45f}, {P_DLY_TIME, 0.33f}, {-1, 0}}},
    {"Pluck", {{P_OSC2_WAVE, 1}, {P_OSC2_SEMI, 12}, {P_OSC_MIX, 0.3f}, {P_AENV_D, 0.35f}, {P_AENV_S, 0},
               {P_AENV_R, 0.3f}, {P_CUTOFF, 500}, {P_FLT_ENV, 3.5f}, {P_FENV_D, 0.2f}, {P_FENV_S, 0}, {P_DLY_MIX, 0.3f}, {-1, 0}}},
    {"Soft Keys", {{P_OSC1_WAVE, 2}, {P_OSC2_WAVE, 3}, {P_OSC2_SEMI, 12}, {P_OSC2_FINE, 3}, {P_AENV_D, 1.5f},
                   {P_AENV_S, 0.3f}, {P_AENV_R, 0.6f}, {P_CUTOFF, 3000}, {P_FLT_ENV, 0.5f}, {-1, 0}}},
};
#define FACTORY_COUNT ((int)(sizeof(s_factory) / sizeof(s_factory[0])))

static int s_current = -1;
static SemaphoreHandle_t s_lock;

static void lock(void)
{
    if (!s_lock) s_lock = xSemaphoreCreateMutex();
    xSemaphoreTake(s_lock, portMAX_DELAY);
}
static void unlock(void) { xSemaphoreGive(s_lock); }

static void key_for(int slot, char *key) { snprintf(key, 8, "p%02d", slot); }

static bool read_blob(int slot, preset_blob_t *b)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) return false;
    char key[8];
    key_for(slot, key);
    size_t len = sizeof(*b);
    esp_err_t err = nvs_get_blob(h, key, b, &len);
    nvs_close(h);
    return err == ESP_OK && len == sizeof(*b) && b->magic == BLOB_MAGIC;
}

esp_err_t preset_load(int slot)
{
    if (slot < 0 || slot >= PRESET_SLOTS) return ESP_ERR_INVALID_ARG;
    preset_blob_t b;
    lock();
    esp_err_t ret = ESP_OK;
    if (read_blob(slot, &b)) {
        synth_set_all(b.p);
    } else if (slot < FACTORY_COUNT) {
        synth_reset_defaults();
        for (const pv_t *pv = s_factory[slot].v; pv->id >= 0; pv++) synth_set_param(pv->id, pv->v);
    } else {
        ret = ESP_ERR_NOT_FOUND;
    }
    if (ret == ESP_OK) {
        s_current = slot;
        ESP_LOGI(TAG, "Preset %d geladen", slot + 1);
    }
    unlock();
    return ret;
}

esp_err_t preset_save(int slot, const char *name)
{
    if (slot < 0 || slot >= PRESET_SLOTS) return ESP_ERR_INVALID_ARG;
    preset_blob_t b = { .magic = BLOB_MAGIC };
    lock();
    if (name && name[0]) {
        strlcpy(b.name, name, sizeof(b.name));
    } else {
        preset_blob_t old;
        if (read_blob(slot, &old)) strlcpy(b.name, old.name, sizeof(b.name));
        else if (slot < FACTORY_COUNT) strlcpy(b.name, s_factory[slot].name, sizeof(b.name));
        else snprintf(b.name, sizeof(b.name), "Preset %d", slot + 1);
    }
    synth_get_all(b.p);

    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        char key[8];
        key_for(slot, key);
        err = nvs_set_blob(h, key, &b, sizeof(b));
        if (err == ESP_OK) err = nvs_commit(h);
        nvs_close(h);
    }
    if (err == ESP_OK) {
        s_current = slot;
        ESP_LOGI(TAG, "Preset %d '%s' gespeichert", slot + 1, b.name);
    }
    unlock();
    return err;
}

esp_err_t preset_erase(int slot)
{
    if (slot < 0 || slot >= PRESET_SLOTS) return ESP_ERR_INVALID_ARG;
    lock();
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        char key[8];
        key_for(slot, key);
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

size_t preset_list_json(char *buf, size_t cap)
{
    size_t n = snprintf(buf, cap, "[");
    lock();
    for (int i = 0; i < PRESET_SLOTS && n < cap; i++) {
        preset_blob_t b;
        char name[PRESET_NAME_LEN];
        bool have = true;
        if (read_blob(i, &b)) strlcpy(name, b.name, sizeof(name));
        else if (i < FACTORY_COUNT) strlcpy(name, s_factory[i].name, sizeof(name));
        else have = false;
        if (have) { json_safe(name); n += snprintf(buf + n, cap - n, "%s\"%s\"", i ? "," : "", name); }
        else n += snprintf(buf + n, cap - n, "%snull", i ? "," : "");
    }
    unlock();
    if (n < cap) n += snprintf(buf + n, cap - n, "]");
    return n;
}
