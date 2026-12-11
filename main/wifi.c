/*
 * WLAN: Heimnetz (Zugangsdaten aus NVS, sonst aus menuconfig) mit Rückfall
 * auf einen eigenen Access Point. Dazu mDNS, damit die Oberfläche unter
 * http://<hostname>.local erreichbar ist.
 */
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "nvs.h"
#include "mdns.h"
#include "sdkconfig.h"
#include "wifi.h"

static const char *TAG = "wifi";
#define NVS_NS   "wifi"
#define BIT_OK   BIT0
#define BIT_FAIL BIT1

static EventGroupHandle_t s_eg;
static esp_netif_t *s_sta_netif, *s_ap_netif;
static int  s_retry;
static bool s_was_connected, s_ap_mode, s_connected;
static char s_ssid[33];

static bool load_credentials(char *ssid, size_t ssid_len, char *pass, size_t pass_len)
{
    nvs_handle_t h;
    bool ok = false;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) == ESP_OK) {
        ok = nvs_get_str(h, "ssid", ssid, &ssid_len) == ESP_OK &&
             nvs_get_str(h, "pass", pass, &pass_len) == ESP_OK && ssid[0];
        nvs_close(h);
    }
    if (!ok && strlen(CONFIG_SYNTH_WIFI_SSID) > 0) {
        strlcpy(ssid, CONFIG_SYNTH_WIFI_SSID, 33);
        strlcpy(pass, CONFIG_SYNTH_WIFI_PASSWORD, 65);
        ok = true;
    }
    return ok;
}

esp_err_t wifi_save_credentials(const char *ssid, const char *pass)
{
    if (!ssid || !ssid[0] || strlen(ssid) > 32 || (pass && strlen(pass) > 64)) return ESP_ERR_INVALID_ARG;
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    err = nvs_set_str(h, "ssid", ssid);
    if (err == ESP_OK) err = nvs_set_str(h, "pass", pass ? pass : "");
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err;
}

esp_err_t wifi_forget_credentials(void)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    nvs_erase_all(h);
    err = nvs_commit(h);
    nvs_close(h);
    return err;
}

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    if (base == WIFI_EVENT && id == WIFI_EVENT_AP_STACONNECTED) {
        ESP_LOGI(TAG, "Gerät mit Access Point verbunden");
        return;
    }
    if (s_ap_mode) return;
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        s_connected = false;
        if (s_was_connected || s_retry < 5) {
            s_retry++;
            esp_wifi_connect();
        } else {
            xEventGroupSetBits(s_eg, BIT_FAIL);
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *e = (ip_event_got_ip_t *)data;
        ESP_LOGI(TAG, "Verbunden mit '%s', IP " IPSTR " → http://%s.local", s_ssid,
                 IP2STR(&e->ip_info.ip), CONFIG_SYNTH_HOSTNAME);
        s_retry = 0;
        s_was_connected = true;
        s_connected = true;
        xEventGroupSetBits(s_eg, BIT_OK);
    }
}

static void start_ap(void)
{
    s_ap_mode = true;
    if (!s_ap_netif) s_ap_netif = esp_netif_create_default_wifi_ap();
    wifi_config_t ap = {0};
    strlcpy((char *)ap.ap.ssid, CONFIG_SYNTH_AP_SSID, sizeof(ap.ap.ssid));
    ap.ap.ssid_len = strlen(CONFIG_SYNTH_AP_SSID);
    strlcpy((char *)ap.ap.password, CONFIG_SYNTH_AP_PASSWORD, sizeof(ap.ap.password));
    ap.ap.channel = 6;
    ap.ap.max_connection = 4;
    ap.ap.authmode = strlen(CONFIG_SYNTH_AP_PASSWORD) >= 8 ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGW(TAG, "Access Point '%s' aktiv → http://192.168.4.1", CONFIG_SYNTH_AP_SSID);
}

void mes_wifi_start(void)
{
    s_eg = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL));

    char pass[65] = {0};
    bool sta_ok = false;
    if (load_credentials(s_ssid, sizeof(s_ssid), pass, sizeof(pass))) {
        s_sta_netif = esp_netif_create_default_wifi_sta();
        esp_netif_set_hostname(s_sta_netif, CONFIG_SYNTH_HOSTNAME);
        wifi_config_t wc = {0};
        strlcpy((char *)wc.sta.ssid, s_ssid, sizeof(wc.sta.ssid));
        strlcpy((char *)wc.sta.password, pass, sizeof(wc.sta.password));
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wc));
        ESP_ERROR_CHECK(esp_wifi_start());
        ESP_LOGI(TAG, "Verbinde mit '%s' ...", s_ssid);
        EventBits_t bits = xEventGroupWaitBits(s_eg, BIT_OK | BIT_FAIL, pdFALSE, pdFALSE, pdMS_TO_TICKS(20000));
        sta_ok = bits & BIT_OK;
        if (!sta_ok) {
            ESP_LOGW(TAG, "WLAN '%s' nicht erreichbar, starte Access Point", s_ssid);
            s_ap_mode = true;
            esp_wifi_stop();
        }
    }
    if (!sta_ok) start_ap();

    esp_wifi_set_ps(WIFI_PS_NONE);   /* kein Stromsparen: geringere Latenz der Oberfläche */

    if (mdns_init() == ESP_OK) {
        mdns_hostname_set(CONFIG_SYNTH_HOSTNAME);
        mdns_instance_name_set("MES Multi-Engine Synth");
        mdns_service_add(NULL, "_http", "_tcp", 80, NULL, 0);
    }
}

bool wifi_is_ap_mode(void)   { return s_ap_mode; }
bool wifi_is_connected(void) { return s_connected; }

size_t wifi_status_json(char *buf, size_t cap)
{
    esp_netif_ip_info_t ip = {0};
    esp_netif_t *nif = s_ap_mode ? s_ap_netif : s_sta_netif;
    if (nif) esp_netif_get_ip_info(nif, &ip);
    char ssid[33];
    strlcpy(ssid, s_ap_mode ? CONFIG_SYNTH_AP_SSID : s_ssid, sizeof(ssid));
    for (char *c = ssid; *c; c++) if (*c == '"' || *c == '\\') *c = '\'';
    return snprintf(buf, cap, "{\"mode\":\"%s\",\"ssid\":\"%s\",\"ip\":\"" IPSTR "\",\"host\":\"%s.local\"}",
                    s_ap_mode ? "ap" : "sta", ssid, IP2STR(&ip.ip), CONFIG_SYNTH_HOSTNAME);
}
