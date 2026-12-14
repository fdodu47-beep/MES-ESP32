/*
 * WLAN: Heimnetz (Zugangsdaten aus NVS, sonst aus menuconfig) mit Rückfall
 * auf einen eigenen Access Point. Dazu mDNS, damit die Oberfläche unter
 * http://<hostname>.local erreichbar ist.
 *
 * Jedes Gerät hat eigene Namen aus den letzten 4 Hex-Stellen seiner MAC-Adresse
 * (wie der Swarm-Name): Access Point „MES-129C“, Adresse http://mes-129c.local.
 * Zusätzlich antwortet es unter http://mes.local (eindeutig nur bei einem Gerät).
 */
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "esp_mac.h"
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
static char s_ap_ssid[33];   /* z. B. „MES-129C“ */
static char s_host[33];      /* z. B. „mes-129c“ */
static bool s_mdns_ok, s_alias_ok;

/* Gerätenamen aus der Basis-MAC (auf dem S3 = MAC der WLAN-Station, wie beim Swarm) */
static void make_names(void)
{
    if (s_host[0]) return;
    uint8_t mac[6] = { 0 };
    esp_read_mac(mac, ESP_MAC_BASE);
    snprintf(s_host, sizeof(s_host), "%.24s-%02x%02x", CONFIG_SYNTH_HOSTNAME, mac[4], mac[5]);
#if CONFIG_SYNTH_AP_SSID_UNIQUE
    snprintf(s_ap_ssid, sizeof(s_ap_ssid), "%.27s-%02X%02X", CONFIG_SYNTH_AP_SSID, mac[4], mac[5]);
#else
    strlcpy(s_ap_ssid, CONFIG_SYNTH_AP_SSID, sizeof(s_ap_ssid));
#endif
}

const char *wifi_hostname(void) { make_names(); return s_host; }
const char *wifi_ap_ssid(void)  { make_names(); return s_ap_ssid; }

/* Zusatzname <CONFIG_SYNTH_HOSTNAME>.local (z. B. mes.local) auf die aktuelle IP setzen */
static void mdns_alias_update(esp_ip4_addr_t ip)
{
#if CONFIG_SYNTH_MDNS_ALIAS
    if (!s_mdns_ok || !ip.addr) return;
    mdns_ip_addr_t a = { 0 };
    a.addr.type = ESP_IPADDR_TYPE_V4;
    a.addr.u_addr.ip4.addr = ip.addr;
    esp_err_t err = s_alias_ok ? mdns_delegate_hostname_set_address(CONFIG_SYNTH_HOSTNAME, &a)
                               : mdns_delegate_hostname_add(CONFIG_SYNTH_HOSTNAME, &a);
    if (err == ESP_OK) s_alias_ok = true;
    else ESP_LOGW(TAG, "mDNS-Zusatzname %s.local: %s", CONFIG_SYNTH_HOSTNAME, esp_err_to_name(err));
#else
    (void)ip;
#endif
}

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
                 IP2STR(&e->ip_info.ip), s_host);
        mdns_alias_update(e->ip_info.ip);   /* neue IP nach erneuter Verbindung */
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
    strlcpy((char *)ap.ap.ssid, s_ap_ssid, sizeof(ap.ap.ssid));
    ap.ap.ssid_len = strlen(s_ap_ssid);
    strlcpy((char *)ap.ap.password, CONFIG_SYNTH_AP_PASSWORD, sizeof(ap.ap.password));
    ap.ap.channel = 6;
    ap.ap.max_connection = 4;
    ap.ap.authmode = strlen(CONFIG_SYNTH_AP_PASSWORD) >= 8 ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGW(TAG, "Access Point '%s' aktiv → http://192.168.4.1", s_ap_ssid);
}

void mes_wifi_start(void)
{
    make_names();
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
        esp_netif_set_hostname(s_sta_netif, s_host);   /* Name in der Geräteliste des Routers */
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
        s_mdns_ok = true;
        mdns_hostname_set(s_host);
        char inst[64];
        snprintf(inst, sizeof(inst), "MES Multi-Engine Synth (%s)", s_host);
        mdns_instance_name_set(inst);
        mdns_service_add(NULL, "_http", "_tcp", 80, NULL, 0);
        esp_netif_ip_info_t ip = { 0 };
        esp_netif_t *nif = s_ap_mode ? s_ap_netif : s_sta_netif;
        if (nif && esp_netif_get_ip_info(nif, &ip) == ESP_OK) mdns_alias_update(ip.ip);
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
    strlcpy(ssid, s_ap_mode ? s_ap_ssid : s_ssid, sizeof(ssid));
    for (char *c = ssid; *c; c++) if (*c == '"' || *c == '\\') *c = '\'';
    return snprintf(buf, cap, "{\"mode\":\"%s\",\"ssid\":\"%s\",\"ip\":\"" IPSTR "\",\"host\":\"%s.local\","
                    "\"alias\":\"%s\",\"ap\":\"%s\"}",
                    s_ap_mode ? "ap" : "sta", ssid, IP2STR(&ip.ip), s_host,
                    s_alias_ok ? CONFIG_SYNTH_HOSTNAME ".local" : "", s_ap_ssid);
}
