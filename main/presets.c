/*
 * Presets: 64 Speicherplätze im NVS. Plätze 1-16 haben Werksklänge als Vorgabe
 * (presets_factory.c), 17-64 sind frei.
 */
#include <stdio.h>
#include <string.h>
#include "nvs.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "synth.h"
#include "presets.h"
#include "presets_factory.h"

static const char *TAG = "presets";
#define NVS_NS     "presets"
#define BLOB_MAGIC (0x53594E00u | NUM_PARAMS)   /* ändert sich, wenn Parameter dazukommen */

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
    } else if (!preset_factory_apply(slot)) {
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
        else if (preset_factory_name(slot)) strlcpy(b.name, preset_factory_name(slot), sizeof(b.name));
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
        else if (preset_factory_name(i)) strlcpy(name, preset_factory_name(i), sizeof(name));
        else have = false;
        if (have) { json_safe(name); n += snprintf(buf + n, cap - n, "%s\"%s\"", i ? "," : "", name); }
        else n += snprintf(buf + n, cap - n, "%snull", i ? "," : "");
    }
    unlock();
    if (n < cap) n += snprintf(buf + n, cap - n, "]");
    return n;
}

bool preset_get_name(int slot, char *buf, int len)
{
    if (slot < 0 || slot >= PRESET_SLOTS) return false;
    preset_blob_t b;
    bool ok = false;
    lock();
    if (read_blob(slot, &b)) { snprintf(buf, len, "%s", b.name); ok = true; }
    else if (preset_factory_name(slot)) { snprintf(buf, len, "%s", preset_factory_name(slot)); ok = true; }
    unlock();
    return ok;
}
