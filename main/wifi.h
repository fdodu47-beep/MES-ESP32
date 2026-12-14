#pragma once
#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

/* Verbindet mit dem gespeicherten WLAN; ohne Zugangsdaten oder bei Fehler
 * startet ein eigener Access Point (Name aus menuconfig + MAC-Endung, Passwort aus menuconfig). */
void      mes_wifi_start(void);   /* nicht wifi_start: so heißt schon eine Funktion in esp_hosted (ESP32-P4) */
bool      wifi_is_ap_mode(void);
bool      wifi_is_connected(void);
esp_err_t wifi_save_credentials(const char *ssid, const char *pass);
esp_err_t wifi_forget_credentials(void);
size_t    wifi_status_json(char *buf, size_t cap);
/* Eindeutige Gerätenamen aus der MAC, z. B. „mes-129c“ (mDNS/DHCP) und „MES-129C“ (Access Point) */
const char *wifi_hostname(void);
const char *wifi_ap_ssid(void);
