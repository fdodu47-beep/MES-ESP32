/*
 * Webserver: liefert die Oberfläche aus und spricht per WebSocket mit ihr.
 *
 * Protokoll (Textzeilen, mehrere pro Nachricht erlaubt):
 *   Client → Gerät
 *     p <id> <wert>          Parameter setzen
 *     n <note> <velocity>    Note an (velocity 0 = aus)
 *     m <status> <d1> <d2>   beliebige MIDI-Nachricht
 *     load <slot>            Preset laden (0..15)
 *     save <slot> [name]     Preset speichern
 *     erase <slot>           Preset löschen
 *     panic                  alle Noten aus
 *     wifi <ssid>\t<pass>    WLAN-Zugang speichern und neu starten
 *     wififorget             WLAN-Zugang löschen (Access-Point-Modus) und neu starten
 *   Gerät → Client
 *     p <id> <wert>          Parameter hat sich geändert
 *     preset <slot>          aktuelles Preset
 *     presets                Preset-Liste neu laden (/api/state)
 *     stat <stimmen> <usb> <stream>
 *     msg <text> / err <text>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_system.h"
#include "synth.h"
#include "presets.h"
#include "wifi.h"
#include "usb_audio_midi.h"
#include "web_server.h"

static const char *TAG = "web";

extern const uint8_t index_html_start[] asm("_binary_index_html_start");
extern const uint8_t index_html_end[]   asm("_binary_index_html_end");

static httpd_handle_t s_server;

/* ------------------------------------------------------------------ */
/* Senden an alle WebSocket-Clients                                    */
/* ------------------------------------------------------------------ */
static void ws_send_all(void *arg)
{
    char *msg = (char *)arg;
    size_t fds_n = 8;
    int fds[8];
    if (httpd_get_client_list(s_server, &fds_n, fds) == ESP_OK) {
        for (size_t i = 0; i < fds_n; i++) {
            if (httpd_ws_get_fd_info(s_server, fds[i]) != HTTPD_WS_CLIENT_WEBSOCKET) continue;
            httpd_ws_frame_t f = { .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)msg, .len = strlen(msg), .final = true };
            httpd_ws_send_frame_async(s_server, fds[i], &f);
        }
    }
    free(msg);
}

void web_broadcast(const char *msg)
{
    if (!s_server || !msg) return;
    char *copy = strdup(msg);
    if (copy && httpd_queue_work(s_server, ws_send_all, copy) != ESP_OK) free(copy);
}

static void ws_reply(httpd_req_t *req, const char *msg)
{
    httpd_ws_frame_t f = { .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)msg, .len = strlen(msg), .final = true };
    httpd_ws_send_frame(req, &f);
}

/* ------------------------------------------------------------------ */
/* Befehle                                                             */
/* ------------------------------------------------------------------ */
static void restart_task(void *arg)
{
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(800));
    esp_restart();
}

static void handle_line(httpd_req_t *req, char *line)
{
    char out[96];
    if (line[0] == 'p' && line[1] == ' ') {
        int id; float v;
        if (sscanf(line + 2, "%d %f", &id, &v) == 2 && isfinite(v)) synth_set_param(id, v);
    } else if (line[0] == 'n' && line[1] == ' ') {
        int note, vel;
        if (sscanf(line + 2, "%d %d", &note, &vel) == 2 && note >= 0 && note < 128)
            synth_midi(vel > 0 ? 0x90 : 0x80, (uint8_t)note, (uint8_t)(vel & 0x7F));
    } else if (line[0] == 'm' && line[1] == ' ') {
        int st, d1, d2;
        if (sscanf(line + 2, "%d %d %d", &st, &d1, &d2) == 3 && st >= 0x80 && st < 0xF0)
            synth_midi((uint8_t)st, (uint8_t)d1, (uint8_t)d2);
    } else if (!strncmp(line, "load ", 5)) {
        int slot = atoi(line + 5);
        if (preset_load(slot) == ESP_OK) {
            snprintf(out, sizeof(out), "preset %d", slot);
            web_broadcast(out);
        } else {
            snprintf(out, sizeof(out), "err Speicherplatz %d ist leer", slot + 1);
            ws_reply(req, out);
        }
    } else if (!strncmp(line, "save ", 5)) {
        char *name = NULL;
        int slot = (int)strtol(line + 5, &name, 10);
        while (name && *name == ' ') name++;
        if (preset_save(slot, name) == ESP_OK) {
            snprintf(out, sizeof(out), "preset %d\npresets\nmsg Gespeichert auf Platz %d", slot, slot + 1);
            web_broadcast(out);
        } else {
            ws_reply(req, "err Speichern fehlgeschlagen");
        }
    } else if (!strncmp(line, "erase ", 6)) {
        if (preset_erase(atoi(line + 6)) == ESP_OK) web_broadcast("presets");
    } else if (!strcmp(line, "panic")) {
        synth_panic();
    } else if (!strncmp(line, "wifi ", 5)) {
        char *ssid = line + 5, *pass = strchr(ssid, '\t');
        if (pass) *pass++ = 0;
        if (wifi_save_credentials(ssid, pass ? pass : "") == ESP_OK) {
            ws_reply(req, "msg WLAN gespeichert, Neustart ...");
            xTaskCreate(restart_task, "restart", 2048, NULL, 5, NULL);
        } else {
            ws_reply(req, "err Ungültige WLAN-Daten");
        }
    } else if (!strcmp(line, "wififorget")) {
        wifi_forget_credentials();
        ws_reply(req, "msg WLAN gelöscht, Neustart im Access-Point-Modus ...");
        xTaskCreate(restart_task, "restart", 2048, NULL, 5, NULL);
    }
}

static esp_err_t ws_handler(httpd_req_t *req)
{
    if (req->method == HTTP_GET) return ESP_OK;   /* Handshake */

    httpd_ws_frame_t frame = { .type = HTTPD_WS_TYPE_TEXT };
    esp_err_t err = httpd_ws_recv_frame(req, &frame, 0);
    if (err != ESP_OK) return err;
    if (frame.len == 0) return ESP_OK;
    if (frame.len > 2048) return ESP_FAIL;          /* Verbindung schließen */

    char *buf = malloc(frame.len + 1);
    if (!buf) return ESP_ERR_NO_MEM;
    frame.payload = (uint8_t *)buf;
    err = httpd_ws_recv_frame(req, &frame, frame.len);
    if (err == ESP_OK && frame.type == HTTPD_WS_TYPE_TEXT) {
        buf[frame.len] = 0;
        char *save = NULL;
        for (char *line = strtok_r(buf, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) handle_line(req, line);
    }
    free(buf);
    return err;
}

/* ------------------------------------------------------------------ */
/* HTTP                                                                */
/* ------------------------------------------------------------------ */
static esp_err_t index_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    return httpd_resp_send(req, (const char *)index_html_start, index_html_end - index_html_start);
}

static esp_err_t state_handler(httpd_req_t *req)
{
    const size_t cap = 16384;
    char *b = malloc(cap);
    if (!b) return httpd_resp_send_500(req);
    size_t n = snprintf(b, cap, "{\"params\":[");
    for (int i = 0; i < NUM_PARAMS && n < cap; i++) {
        const param_def_t *d = &g_param_defs[i];
        n += snprintf(b + n, cap - n,
                      "%s{\"id\":%d,\"name\":\"%s\",\"label\":\"%s\",\"group\":\"%s\",\"unit\":\"%s\","
                      "\"min\":%g,\"max\":%g,\"def\":%g,\"step\":%g,\"curve\":%d,\"opts\":\"%s\",\"cc\":%d,\"val\":%g}",
                      i ? "," : "", i, d->name, d->label, d->group, d->unit, d->min, d->max, d->def, d->step,
                      (int)d->curve, d->options ? d->options : "", d->cc, synth_get_param(i));
    }
    if (n < cap) n += snprintf(b + n, cap - n, "],\"presets\":");
    if (n < cap) n += preset_list_json(b + n, cap - n);
    if (n < cap) n += snprintf(b + n, cap - n, ",\"preset\":%d,\"wifi\":", preset_current());
    if (n < cap) n += wifi_status_json(b + n, cap - n);
    if (n < cap) n += snprintf(b + n, cap - n, "}");
    if (n >= cap) { free(b); return httpd_resp_send_500(req); }
    httpd_resp_set_type(req, "application/json; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    esp_err_t r = httpd_resp_send(req, b, n);
    free(b);
    return r;
}

/* Änderungen (z. B. über MIDI-CC oder andere Clients) an alle melden */
static void push_task(void *arg)
{
    (void)arg;
    char buf[1024];
    int tick = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(40));
        uint32_t mask = synth_take_dirty();
        if (mask) {
            size_t n = 0;
            for (int i = 0; i < NUM_PARAMS && n < sizeof(buf) - 32; i++)
                if (mask & (1u << i)) n += snprintf(buf + n, sizeof(buf) - n, "p %d %g\n", i, synth_get_param(i));
            web_broadcast(buf);
        }
        if (++tick >= 25) {   /* ca. 1x pro Sekunde */
            tick = 0;
            snprintf(buf, sizeof(buf), "stat %d %d %d", synth_active_voices(), usb_is_mounted(), usb_audio_is_streaming());
            web_broadcast(buf);
        }
    }
}

void web_server_start(void)
{
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.max_open_sockets = 7;
    cfg.lru_purge_enable = true;
    cfg.core_id = 0;
    cfg.stack_size = 6144;
    if (httpd_start(&s_server, &cfg) != ESP_OK) {
        ESP_LOGE(TAG, "HTTP-Server konnte nicht starten");
        return;
    }
    const httpd_uri_t uris[] = {
        { .uri = "/",          .method = HTTP_GET, .handler = index_handler },
        { .uri = "/api/state", .method = HTTP_GET, .handler = state_handler },
        { .uri = "/ws",        .method = HTTP_GET, .handler = ws_handler, .is_websocket = true },
    };
    for (size_t i = 0; i < sizeof(uris) / sizeof(uris[0]); i++) httpd_register_uri_handler(s_server, &uris[i]);
    xTaskCreatePinnedToCore(push_task, "webpush", 4096, NULL, 4, NULL, 0);
    ESP_LOGI(TAG, "Weboberfläche bereit");
}
