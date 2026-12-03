#include <inttypes.h>
/*
 * Webserver: liefert die Oberfläche aus und spricht per WebSocket mit ihr.
 *
 * Protokoll (Textzeilen, mehrere pro Nachricht erlaubt):
 *   Client → Gerät
 *     p <id> <wert>          Parameter setzen
 *     n <note> <velocity>    Note an (velocity 0 = aus)
 *     m <status> <d1> <d2>   beliebige MIDI-Nachricht
 *     load <nr>              Preset laden (nr = Bank * 128 + Platz, Bank = Engine)
 *     save <nr> [name]       aktuellen Klang speichern (Platz in der Bank der aktuellen Engine)
 *     erase <nr>             Preset löschen
 *     bput <nr> <64 Werte>\t<name>   Preset direkt schreiben (Bank-Import)
 *     pput <platz> <bpm> <swing> <gate> <länge> <grundton> <preset> {<noten> <flags>}×16\t<name>
 *                            Pattern direkt schreiben (Wiederherstellung)
 *     panic                  alle Noten aus
 *     wifi <ssid>\t<pass>    WLAN-Zugang speichern und neu starten
 *     wififorget             WLAN-Zugang löschen (Access-Point-Modus) und neu starten
 *     seq play | seq stop    Sequencer starten/stoppen
 *     seq bpm|swing|gate <wert>, seq len <1-16>, seq base <midinote>
 *     seq cell <schritt> <zeile> <0|1>, seq flag <schritt> <a|t> <0|1>, seq clear
 *     seq load <slot> [nosound], seq save <slot> [name], seq erase <slot>
 *   Gerät → Client
 *     p <id> <wert>          Parameter hat sich geändert
 *     preset <nr>            aktuelles Preset
 *     presets                Preset-Liste neu laden (/api/state)
 *     stat <stimmen> <usb> <stream> <cpu%> <spitze%> <aussetzer gesamt> <aussetzer letzte s>
 *          <reserve frames> <freier RAM KB> <min. freier RAM KB> <laufzeit s> <engine%>
 *     seqstep <n>            aktueller Schritt (-1 = gestoppt)
 *     seq ...                Änderung am Pattern (wie oben), seqreload = /api/seq neu laden
 *     msg <text> / err <text>
 *
 * HTTP: /api/state (Parameter der aktuellen Engine, Presets ihrer Bank),
 *       /api/seq, /api/defs?e=<engine>, /api/bank?b=<bank> (Export als JSON),
 *       /api/patterns (selbst gespeicherte Patterns aller Bänke als JSON),
 *       POST /api/ota (Firmware-Update über WLAN)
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
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_app_desc.h"
#include "esp_ota_ops.h"
#include "synth.h"
#include "presets.h"
#include "seq.h"
#include "patterns.h"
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

static void handle_seq(httpd_req_t *req, char *args)
{
    char out[96];
    char cmd[8] = {0};
    int n = 0;
    if (sscanf(args, "%7s %n", cmd, &n) < 1) return;
    char *rest = args + n;
    float f;
    int a, b, c;
    bool echo = true;   /* Änderung an alle anderen Clients weitergeben */

    if      (!strcmp(cmd, "play"))  seq_play(true);
    else if (!strcmp(cmd, "stop"))  seq_play(false);
    else if (!strcmp(cmd, "bpm")   && sscanf(rest, "%f", &f) == 1 && isfinite(f)) seq_set_bpm(f);
    else if (!strcmp(cmd, "swing") && sscanf(rest, "%f", &f) == 1 && isfinite(f)) seq_set_swing(f);
    else if (!strcmp(cmd, "gate")  && sscanf(rest, "%f", &f) == 1 && isfinite(f)) seq_set_gate(f);
    else if (!strcmp(cmd, "len")   && sscanf(rest, "%d", &a) == 1) seq_set_length(a);
    else if (!strcmp(cmd, "base")  && sscanf(rest, "%d", &a) == 1) seq_set_base(a);
    else if (!strcmp(cmd, "cell")  && sscanf(rest, "%d %d %d", &a, &b, &c) == 3) seq_set_cell(a, b, c != 0);
    else if (!strcmp(cmd, "flag")) {
        char fl[4] = {0};
        if (sscanf(rest, "%d %3s %d", &a, fl, &c) != 3) return;
        seq_set_flag(a, fl[0] == 'a' ? SEQ_F_ACCENT : SEQ_F_TIE, c != 0);
    } else if (!strcmp(cmd, "clear")) {
        seq_clear();
        web_broadcast("seqreload");
        echo = false;
    } else if (!strcmp(cmd, "load") && sscanf(rest, "%d", &a) == 1) {
        bool with_sound = strstr(rest, "nosound") == NULL;
        if (pattern_load(a, with_sound) == ESP_OK) {
            snprintf(out, sizeof(out), "seqreload\npreset %d", preset_current());
            web_broadcast(out);
        } else {
            ws_reply(req, "err Pattern-Platz ist leer");
        }
        echo = false;
    } else if (!strcmp(cmd, "save") && sscanf(rest, "%d %n", &a, &n) >= 1) {
        char *name = rest + n;
        while (*name == ' ') name++;
        if (pattern_save(a, name) == ESP_OK) {
            snprintf(out, sizeof(out), "seqreload\nmsg Pattern auf Platz %d gespeichert", a % PATTERN_SLOTS + 1);
            web_broadcast(out);
        } else {
            ws_reply(req, "err Pattern konnte nicht gespeichert werden");
        }
        echo = false;
    } else if (!strcmp(cmd, "erase") && sscanf(rest, "%d", &a) == 1) {
        if (pattern_erase(a) == ESP_OK) web_broadcast("seqreload");
        echo = false;
    } else {
        return;
    }
    if (echo) {
        snprintf(out, sizeof(out), "seq %s", args);
        web_broadcast(out);
    }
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
        int index = atoi(line + 5);
        if (preset_load(index) == ESP_OK) {
            snprintf(out, sizeof(out), "preset %d", index);
            web_broadcast(out);
        } else {
            snprintf(out, sizeof(out), "err Speicherplatz %d ist leer", index % PRESET_SLOTS + 1);
            ws_reply(req, out);
        }
    } else if (!strncmp(line, "save ", 5)) {
        char *name = NULL;
        int index = (int)strtol(line + 5, &name, 10);
        while (name && *name == ' ') name++;
        esp_err_t e = preset_save(index, name);
        if (e == ESP_OK) {
            snprintf(out, sizeof(out), "preset %d\npresets\nmsg Gespeichert auf Platz %d", index, index % PRESET_SLOTS + 1);
            web_broadcast(out);
        } else {
            ws_reply(req, e == ESP_ERR_INVALID_STATE ? "err Nur in die Bank der aktuellen Engine speicherbar"
                                                     : "err Speichern fehlgeschlagen");
        }
    } else if (!strncmp(line, "erase ", 6)) {
        if (preset_erase(atoi(line + 6)) == ESP_OK) web_broadcast("presets");
    } else if (!strncmp(line, "bput ", 5)) {
        char *name = strchr(line, '\t');
        if (name) *name++ = 0;
        char *s = line + 5, *end;
        int index = (int)strtol(s, &end, 10);
        float v[NUM_PARAMS];
        int n = 0;
        for (s = end; n < NUM_PARAMS; n++) {
            v[n] = strtof(s, &end);
            if (end == s || !isfinite(v[n])) break;
            s = end;
        }
        if (n == NUM_PARAMS && preset_put(index, name, v) == ESP_OK) ws_reply(req, "bok");
        else ws_reply(req, "err Preset-Import fehlgeschlagen");
    } else if (!strncmp(line, "pput ", 5)) {
        char *name = strchr(line, '\t');
        if (name) *name++ = 0;
        seq_pattern_t p;
        memset(&p, 0, sizeof(p));
        int slot, len, base, preset, used = 0;
        char *s = line + 5;
        bool ok = sscanf(s, "%d %f %f %f %d %d %d%n", &slot, &p.bpm, &p.swing, &p.gate, &len, &base, &preset, &used) == 7;
        s += used;
        for (int i = 0; ok && i < SEQ_STEPS; i++) {
            unsigned long notes; unsigned fl;
            ok = sscanf(s, " %lu %u%n", &notes, &fl, &used) == 2;
            s += used;
            p.steps[i].notes = (uint32_t)notes;
            p.steps[i].flags = (uint8_t)fl;
        }
        p.length = (uint8_t)len; p.base_note = (uint8_t)base; p.preset = (int16_t)preset;
        strlcpy(p.name, name ? name : "Import", sizeof(p.name));
        if (ok && pattern_put(slot, &p) == ESP_OK) ws_reply(req, "pok");
        else ws_reply(req, "err Pattern-Import fehlgeschlagen");
    } else if (!strncmp(line, "seq ", 4)) {
        handle_seq(req, line + 4);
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
    const size_t cap = 32768;
    char *b = malloc(cap);
    if (!b) return httpd_resp_send_500(req);
    size_t n = snprintf(b, cap, "{\"params\":[");
    for (int i = 0; i < NUM_PARAMS && n < cap; i++) {
        const param_def_t *d = synth_param_def(i);
        n += snprintf(b + n, cap - n,
                      "%s{\"id\":%d,\"name\":\"%s\",\"label\":\"%s\",\"group\":\"%s\",\"unit\":\"%s\","
                      "\"min\":%g,\"max\":%g,\"def\":%g,\"step\":%g,\"curve\":%d,\"opts\":\"%s\",\"cc\":%d,\"val\":%g}",
                      i ? "," : "", i, d->name, d->label, d->group, d->unit, d->min, d->max, d->def, d->step,
                      (int)d->curve, d->options ? d->options : "", d->cc, synth_get_param(i));
    }
    int bank = (int)synth_get_param(P_ENGINE);
    if (n < cap) n += snprintf(b + n, cap - n, "],\"ebase\":%d,\"bank\":%d,\"banksize\":%d,\"presets\":", P_ENGINE_BASE, bank, PRESET_SLOTS);
    if (n < cap) n += preset_list_json(bank, b + n, cap - n);
    if (n < cap) n += snprintf(b + n, cap - n, ",\"preset\":%d,\"wifi\":", preset_current());
    if (n < cap) n += wifi_status_json(b + n, cap - n);
    if (n < cap) n += snprintf(b + n, cap - n, ",\"version\":\"%s\",\"built\":\"%s %s\"}",
                               esp_app_get_description()->version, esp_app_get_description()->date,
                               esp_app_get_description()->time);
    if (n >= cap) { free(b); return httpd_resp_send_500(req); }
    httpd_resp_set_type(req, "application/json; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    esp_err_t r = httpd_resp_send(req, b, n);
    free(b);
    return r;
}

static int query_int(httpd_req_t *req, const char *key, int def)
{
    char q[48], v[12];
    if (httpd_req_get_url_query_str(req, q, sizeof(q)) == ESP_OK && httpd_query_key_value(q, key, v, sizeof(v)) == ESP_OK)
        return atoi(v);
    return def;
}

static void json_str(char *dst, size_t cap, const char *s)
{
    size_t n = 0;
    for (; s && *s && n + 1 < cap; s++) dst[n++] = (*s == '"' || *s == '\\' || (unsigned char)*s < 0x20) ? '\'' : *s;
    dst[n] = 0;
}

/* Namen und Standardwerte der Parameter einer Engine (für den Bank-Import im Browser) */
static esp_err_t defs_handler(httpd_req_t *req)
{
    int e = query_int(req, "e", 0);
    if (e < 0 || e >= NUM_ENGINES) return httpd_resp_send_404(req);
    const size_t cap = 6144;
    char *b = malloc(cap);
    if (!b) return httpd_resp_send_500(req);
    size_t n = snprintf(b, cap, "{\"engine\":%d,\"name\":\"%s\",\"params\":[", e, synth_engine_name(e));
    for (int i = 0; i < NUM_PARAMS && n < cap; i++) {
        const param_def_t *d = synth_param_def_for(e, i);
        n += snprintf(b + n, cap - n, "%s{\"name\":\"%s\",\"def\":%g}", i ? "," : "", d->name, d->def);
    }
    if (n < cap) n += snprintf(b + n, cap - n, "]}");
    if (n >= cap) { free(b); return httpd_resp_send_500(req); }
    httpd_resp_set_type(req, "application/json; charset=utf-8");
    esp_err_t r = httpd_resp_send(req, b, n);
    free(b);
    return r;
}

/* Bank-Export: alle belegten Plätze einer Bank, Werte nach Parameternamen */
static esp_err_t bank_handler(httpd_req_t *req)
{
    int bank = query_int(req, "b", 0);
    if (bank < 0 || bank >= PRESET_BANKS) return httpd_resp_send_404(req);
    char *b = malloc(3072);
    if (!b) return httpd_resp_send_500(req);
    httpd_resp_set_type(req, "application/json; charset=utf-8");
    char fn[96];
    snprintf(fn, sizeof(fn), "attachment; filename=\"MES-Bank-%02d.json\"", bank + 1);
    httpd_resp_set_hdr(req, "Content-Disposition", fn);
    int n = snprintf(b, 3072, "{\"mes_bank\":1,\"engine_id\":%d,\"engine\":\"%s\",\"presets\":[", bank, synth_engine_name(bank));
    httpd_resp_send_chunk(req, b, n);
    bool first = true;
    for (int slot = 0; slot < PRESET_SLOTS; slot++) {
        char name[PRESET_NAME_LEN], safe[PRESET_NAME_LEN];
        float v[NUM_PARAMS];
        if (!preset_get(PRESET_INDEX(bank, slot), name, sizeof(name), v)) continue;
        json_str(safe, sizeof(safe), name);
        n = snprintf(b, 3072, "%s{\"slot\":%d,\"name\":\"%s\",\"values\":{", first ? "" : ",", slot, safe);
        bool f2 = true;
        for (int i = 1; i < NUM_PARAMS && n < 3000; i++) {
            const param_def_t *d = synth_param_def_for(bank, i);
            if (!d->name[0]) continue;
            n += snprintf(b + n, 3072 - n, "%s\"%s\":%g", f2 ? "" : ",", d->name, v[i]);
            f2 = false;
        }
        n += snprintf(b + n, 3072 - n, "}}");
        httpd_resp_send_chunk(req, b, n);
        first = false;
    }
    httpd_resp_send_chunk(req, "]}", 2);
    free(b);
    return httpd_resp_send_chunk(req, NULL, 0);
}

/* Selbst gespeicherte Patterns aller Bänke (für die Komplettsicherung; Werks-Patterns sind ohnehin im Gerät) */
static esp_err_t patterns_handler(httpd_req_t *req)
{
    char *b = malloc(1024);
    if (!b) return httpd_resp_send_500(req);
    httpd_resp_set_type(req, "application/json; charset=utf-8");
    httpd_resp_send_chunk(req, "[", 1);
    bool first = true;
    for (int slot = 0; slot < PATTERN_TOTAL; slot++) {
        seq_pattern_t p;
        if (!pattern_get_user(slot, &p)) continue;
        char safe[SEQ_NAME_LEN];
        p.name[SEQ_NAME_LEN - 1] = 0;
        json_str(safe, sizeof(safe), p.name);
        int n = snprintf(b, 1024, "%s{\"slot\":%d,\"name\":\"%s\",\"bpm\":%g,\"swing\":%g,\"gate\":%g,\"length\":%d,\"base\":%d,\"preset\":%d,\"steps\":[",
                         first ? "" : ",", slot, safe, p.bpm, p.swing, p.gate, p.length, p.base_note, p.preset);
        for (int i = 0; i < SEQ_STEPS; i++)
            n += snprintf(b + n, 1024 - n, "%s[%lu,%u]", i ? "," : "", (unsigned long)p.steps[i].notes, (unsigned)p.steps[i].flags);
        n += snprintf(b + n, 1024 - n, "]}");
        httpd_resp_send_chunk(req, b, n);
        first = false;
    }
    httpd_resp_send_chunk(req, "]", 1);
    free(b);
    return httpd_resp_send_chunk(req, NULL, 0);
}

/* Firmware-Update über WLAN (OTA): POST /api/ota mit der App-Datei (esp32_usb_synth.bin) als Rumpf.
 * Die neue Firmware landet im jeweils anderen App-Bereich; erst wenn sie vollständig und gültig ist,
 * wird sie als Startbereich eingetragen und der Synth startet neu. Presets, Patterns und WLAN bleiben. */
static volatile bool s_ota_busy;
static esp_err_t ota_handler(httpd_req_t *req)
{
    if (s_ota_busy) { httpd_resp_set_status(req, "409 Conflict"); return httpd_resp_sendstr(req, "Es läuft bereits ein Update"); }
    const esp_partition_t *part = esp_ota_get_next_update_partition(NULL);
    if (!part) { httpd_resp_set_status(req, "500 Internal Server Error"); return httpd_resp_sendstr(req, "Kein Update-Bereich: zuerst einmal per Kabel die aktuelle Firmware flashen"); }
    int total = req->content_len;
    if (total < 64 * 1024 || (size_t)total > part->size) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_sendstr(req, "Datei hat eine unpassende Größe");
    }
    s_ota_busy = true;
    ESP_LOGI(TAG, "OTA: %d Bytes nach %s", total, part->label);
    synth_panic();
    esp_ota_handle_t h = 0;
    esp_err_t err = esp_ota_begin(part, OTA_WITH_SEQUENTIAL_WRITES, &h);
    char *buf = malloc(4096);
    int done = 0, retries = 0;
    while (err == ESP_OK && buf && done < total) {
        int want = total - done < 4096 ? total - done : 4096;
        int r = httpd_req_recv(req, buf, want);
        if (r == HTTPD_SOCK_ERR_TIMEOUT && ++retries < 5) continue;
        if (r <= 0) { err = ESP_FAIL; break; }
        retries = 0;
        if (done == 0 && (r < 1 || (uint8_t)buf[0] != 0xE9)) { err = ESP_ERR_INVALID_VERSION; break; }   /* keine App-Datei */
        err = esp_ota_write(h, buf, r);
        done += r;
    }
    free(buf);
    if (err == ESP_OK) err = esp_ota_end(h);       /* prüft die Datei (Prüfsumme, Format) */
    else if (h) esp_ota_abort(h);
    if (err == ESP_OK) err = esp_ota_set_boot_partition(part);
    s_ota_busy = false;
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "OTA fehlgeschlagen: %s", esp_err_to_name(err));
        httpd_resp_set_status(req, "400 Bad Request");
        char msg[96];
        snprintf(msg, sizeof(msg), "Update fehlgeschlagen (%s) – die bisherige Firmware bleibt aktiv", esp_err_to_name(err));
        return httpd_resp_sendstr(req, msg);
    }
    httpd_resp_sendstr(req, "ok");
    web_broadcast("msg Firmware-Update erfolgreich – der Synth startet neu …");
    xTaskCreate(restart_task, "restart", 2048, NULL, 5, NULL);
    return ESP_OK;
}

static esp_err_t seq_handler(httpd_req_t *req)
{
    const size_t cap = 8192;
    char *b = malloc(cap);
    if (!b) return httpd_resp_send_500(req);
    size_t n = pattern_state_json(b, cap);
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
    char buf[2048];
    int tick = 0, last_step = -2;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(25));
        int step = seq_current_step();
        if (step != last_step) {
            last_step = step;
            snprintf(buf, sizeof(buf), "seqstep %d", step);
            web_broadcast(buf);
        }
        uint64_t mask = synth_take_dirty();
        if (mask) {
            size_t n = 0;
            for (int i = 0; i < NUM_PARAMS && n < sizeof(buf) - 32; i++)
                if (mask & (1ull << i)) n += snprintf(buf + n, sizeof(buf) - n, "p %d %g\n", i, synth_get_param(i));
            web_broadcast(buf);
        }
        if (++tick >= 40) {   /* ca. 1x pro Sekunde */
            tick = 0;
            int cpu, peak, res; uint32_t ur_tot, ur_last;
            audio_stats(&cpu, &peak, &ur_tot, &ur_last, &res);
            snprintf(buf, sizeof(buf), "stat %d %d %d %d %d %" PRIu32 " %" PRIu32 " %d %u %u %" PRIu32 " %d",
                     synth_active_voices(), usb_is_mounted(), usb_audio_is_streaming(), cpu, peak, ur_tot, ur_last, res,
                     (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
                     (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024),
                     (uint32_t)(esp_timer_get_time() / 1000000), audio_engine_pct());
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
    cfg.max_uri_handlers = 14;
    cfg.recv_wait_timeout = 15;    /* Firmware-Upload */
    if (httpd_start(&s_server, &cfg) != ESP_OK) {
        ESP_LOGE(TAG, "HTTP-Server konnte nicht starten");
        return;
    }
    const httpd_uri_t uris[] = {
        { .uri = "/",          .method = HTTP_GET, .handler = index_handler },
        { .uri = "/api/state", .method = HTTP_GET, .handler = state_handler },
        { .uri = "/api/seq",   .method = HTTP_GET, .handler = seq_handler },
        { .uri = "/api/defs",  .method = HTTP_GET, .handler = defs_handler },
        { .uri = "/api/bank",  .method = HTTP_GET, .handler = bank_handler },
        { .uri = "/api/patterns", .method = HTTP_GET, .handler = patterns_handler },
        { .uri = "/api/ota",   .method = HTTP_POST, .handler = ota_handler },
        { .uri = "/ws",        .method = HTTP_GET, .handler = ws_handler, .is_websocket = true },
    };
    for (size_t i = 0; i < sizeof(uris) / sizeof(uris[0]); i++) httpd_register_uri_handler(s_server, &uris[i]);
    xTaskCreatePinnedToCore(push_task, "webpush", 6144, NULL, 4, NULL, 0);
    ESP_LOGI(TAG, "Weboberfläche bereit");
}
