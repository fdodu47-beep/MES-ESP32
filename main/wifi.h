#pragma once
#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

/* Verbindet mit dem gespeicherten WLAN; ohne Zugangsdaten oder bei Fehler
 * startet ein eigener Access Point (Name/Passwort aus menuconfig). */
void      wifi_start(void);
bool      wifi_is_ap_mode(void);
bool      wifi_is_connected(void);
esp_err_t wifi_save_credentials(const char *ssid, const char *pass);
esp_err_t wifi_forget_credentials(void);
size_t    wifi_status_json(char *buf, size_t cap);
