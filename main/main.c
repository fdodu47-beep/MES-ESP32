#include <stdint.h>
/*
 * MES - Multi-Engine Synth (ESP32-S3, ESP32-P4)
 *
 *   USB-C (native USB): Audio (UAC2, 48 kHz Stereo) + MIDI zum Rechner
 *   MIDI-Buchsen:       DIN/TRS an UART1, zusätzlich zu USB-MIDI (midi_din.c)
 *   WLAN:               Weboberfläche unter http://mes-xxxx.local bzw. http://mes.local
 *   Sequencer:          16 Schritte, startet per Oberfläche oder MIDI-Start/Clock
 *   MES-Swarm:          mehrere Geräte per ESP-NOW/UDP im gemeinsamen Takt (swarm.c)
 *   BOOT-Taste:         kurz = nächstes Preset, 1-4 s = Panic, >5 s = WLAN zurücksetzen
 *   RGB-LED:            Blau blinkend = Access Point, Türkis = WLAN ok,
 *                       Grün = Audio läuft, kurz Weiß = Note
 *
 * Kernaufteilung: Kern 1 = USB + Audio (zeitkritisch), Kern 0 = WLAN + Web.
 */
#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "led_strip.h"
#include "sdkconfig.h"

#include "synth.h"
#include "seq.h"
#include "patterns.h"
#include "usb_audio_midi.h"
#include "midi_din.h"
#include "esp_timer.h"
#include "esp_app_desc.h"
#include "esp_ota_ops.h"
#include "presets.h"
#include "wifi.h"
#include "web_server.h"
#include "panel_task.h"
#include "demo.h"
#include "rec.h"
#include "perf.h"
#include "swarm.h"

static const char *TAG = "main";

#define AUDIO_BLOCK 48        /* 1 ms bei 48 kHz */
#if CONFIG_IDF_TARGET_ESP32P4
#define BOOT_GPIO   GPIO_NUM_35   /* BOOT-Taste am ESP32-P4 (Strapping-Pin) */
#else
#define BOOT_GPIO   GPIO_NUM_0
#endif

static TaskHandle_t s_audio_task;
static volatile uint32_t s_underruns;
static volatile uint32_t s_last_note_ms;

/* ------------------------------------------------------------------ */
/* Audio: hält den USB-FIFO gefüllt                                    */
/* ------------------------------------------------------------------ */
/* Lastmessung: Rechenzeit pro Block gegen die verfügbare Zeit (1 ms) */
static uint32_t s_busy_us, s_peak_us, s_win_start_us;
static volatile uint8_t  s_cpu_pct, s_cpu_peak_pct;
static volatile uint8_t  s_load_pct[SYNTH_LOAD_N];   /* Engine, Chorus, Delay, Hall (aus dem Taktzähler) */
static uint32_t s_stream_start_us;
static bool s_was_streaming;
static volatile uint32_t s_underruns_win, s_underruns_last;
static uint32_t s_min_fill = UINT32_MAX;
static volatile uint16_t s_reserve_frames;

void audio_stats(int *cpu_pct, int *peak_pct, uint32_t *underruns_total, uint32_t *underruns_last_s, int *reserve_frames)
{
    if (reserve_frames)   *reserve_frames = s_reserve_frames;
    if (cpu_pct)          *cpu_pct = s_cpu_pct;
    if (peak_pct)         *peak_pct = s_cpu_peak_pct;
    if (underruns_total)  *underruns_total = s_underruns;
    if (underruns_last_s) *underruns_last_s = s_underruns_last;
}

void audio_load_pct(int *engine, int *chorus, int *delay, int *reverb)
{
    if (engine) *engine = s_load_pct[SYNTH_LOAD_ENGINE];
    if (chorus) *chorus = s_load_pct[SYNTH_LOAD_CHORUS];
    if (delay)  *delay  = s_load_pct[SYNTH_LOAD_DELAY];
    if (reverb) *reverb = s_load_pct[SYNTH_LOAD_REVERB];
}

/* Noten vom Sequencer an den Rechner und an die MIDI-Buchse (je wenn eingeschaltet). Läuft der Arpeggiator, sendet er stattdessen
 * seine eigenen Noten – sonst kämen beide doppelt an. Beide Rückrufe laufen im Audio-Task. */
static void seq_note_out(uint8_t st, uint8_t n, uint8_t v)
{
    synth_perf_t p;
    synth_get_perf(&p);
    midi_din_note(MIDI_DIN_SEQ, st, n, v, perf_din_out() && !p.arp_on);
    if (p.arp_on) return;
    swarm_note_played(st, n, v);          /* MES-Swarm: die anderen Geräte können antworten */
    if (perf_midi_out()) usb_midi_send(st, n, v);
}
static void arp_note_out(uint8_t st, uint8_t n, uint8_t v)
{
    swarm_note_played(st, n, v);
    midi_din_note(MIDI_DIN_ARP, st, n, v, perf_din_out());
    if (perf_midi_out()) usb_midi_send(st, n, v);
}

/* Pattern-Kette: der Sequencer fordert kurz vor Ende das nächste Pattern an; geladen wird in der UI-Task */
static volatile int s_chain_req = -1;
static void seq_chain_req(int idx) { s_chain_req = idx; }

/* Zwei Kerne: Der Audio-Task (Kern 1) rechnet Ereignisse, Sequencer und Engines. Ein Effekt-Task auf Kern 0
 * rechnet gleichzeitig Chorus, Delay, Hall und Ausgang des vorigen Blocks. Der Ausgang kommt dadurch einen Block
 * (1 ms) später, der Klang ist sonst derselbe. */
static synth_dry_t       s_dry[2];
_Static_assert(AUDIO_BLOCK <= SYNTH_DRY_MAX, "SYNTH_DRY_MAX zu klein");
static int16_t           s_out[2][AUDIO_BLOCK * 2];
static TaskHandle_t      s_fx_task;
static SemaphoreHandle_t s_fx_done;
static volatile int      s_fx_slot;
static uint32_t          s_fx_busy_us, s_fx_peak_us;   /* vom Effekt-Task, im Lastfenster abgeholt */
static volatile uint8_t  s_cpu_fx_pct;

int audio_fx_core_pct(void) { return s_cpu_fx_pct; }

static void fx_task(void *arg)
{
    (void)arg;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        uint32_t t0 = (uint32_t)esp_timer_get_time();
        int k = s_fx_slot;
        synth_render_fx(&s_dry[k], s_out[k]);
        rec_feed(s_out[k], AUDIO_BLOCK);   /* Demo-Aufnahme für den Browser (meist sofort zurück) */
        uint32_t dt = (uint32_t)esp_timer_get_time() - t0;
        __atomic_fetch_add(&s_fx_busy_us, dt, __ATOMIC_RELAXED);
        if (dt > __atomic_load_n(&s_fx_peak_us, __ATOMIC_RELAXED)) __atomic_store_n(&s_fx_peak_us, dt, __ATOMIC_RELAXED);
        xSemaphoreGive(s_fx_done);
    }
}

/* Trockenen Block k rechnen (Kern 1) und die Last je Sekunde auswerten */
static inline void render_dry(int k)
{
    int64_t now = esp_timer_get_time();
    uint32_t t0 = (uint32_t)now;
    swarm_audio_pre(now);                 /* MES-Swarm-Folger: Takt des Leiters an den Sequencer */
    demo_process(AUDIO_BLOCK);            /* Demo-Song: Noten und Parameterfahrten, sampelgenau */
    seq_process(AUDIO_BLOCK);
    swarm_audio_post(now, AUDIO_BLOCK * 1000000LL / SYNTH_SAMPLE_RATE);
    synth_set_tempo(seq_tempo());
    synth_render_dry(&s_dry[k], AUDIO_BLOCK);
    uint32_t dt = (uint32_t)esp_timer_get_time() - t0;
    s_busy_us += dt;
    if (dt > s_peak_us) s_peak_us = dt;
    uint32_t win = t0 + dt - s_win_start_us;
    if (win >= 1000000) {
        s_cpu_pct = (uint8_t)(s_busy_us * 100u / win > 255 ? 255 : s_busy_us * 100u / win);
        uint32_t fxb = __atomic_exchange_n(&s_fx_busy_us, 0, __ATOMIC_RELAXED);
        uint32_t fxp = __atomic_exchange_n(&s_fx_peak_us, 0, __ATOMIC_RELAXED);
        s_cpu_fx_pct = (uint8_t)(fxb * 100u / win > 255 ? 255 : fxb * 100u / win);
        uint32_t cyc[SYNTH_LOAD_N];
        synth_take_load(cyc);
        for (int i = 0; i < SYNTH_LOAD_N; i++) {   /* Takte / (µs × MHz), je Kern gezählt */
            uint64_t pc = (uint64_t)cyc[i] * 100u / ((uint64_t)win * CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ);
            s_load_pct[i] = (uint8_t)(pc > 255 ? 255 : pc);
        }
        uint32_t pk = s_peak_us > fxp ? s_peak_us : fxp;   /* längster Block auf einem der beiden Kerne */
        s_cpu_peak_pct = (uint8_t)(pk / 10 > 255 ? 255 : pk / 10);   /* 1 ms = 100 % */
        s_underruns_last = s_underruns_win;
        s_reserve_frames = (uint16_t)(s_min_fill == UINT32_MAX ? 0 : (s_min_fill > 65535 ? 65535 : s_min_fill));
        s_min_fill = UINT32_MAX;
        s_busy_us = s_peak_us = 0;
        s_underruns_win = 0;
        s_win_start_us = t0 + dt;
    }
}

static volatile uint32_t s_audio_loops;   /* Lebenszeichen der Audio-Task (für die Update-Bestätigung) */

static void audio_task(void *arg)
{
    (void)arg;
    int k = 0;
    bool pending = false;                 /* Effekt-Task rechnet gerade Block k ^ 1 */
    s_win_start_us = (uint32_t)esp_timer_get_time();
    for (;;) {
        s_audio_loops++;
        if (usb_audio_is_streaming()) {
            if (!s_was_streaming) { s_was_streaming = true; s_stream_start_us = (uint32_t)esp_timer_get_time(); }
            /* Wecken durch den USB-Interrupt (jede ms), spätestens nach 2 ms */
            ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(2));
            uint32_t target = usb_audio_target_frames();
            uint32_t fill = usb_audio_fifo_frames();
            /* Die ersten 100 ms nach dem Start eines Streams ist der Puffer leer und wird erst
             * gefüllt – das ist kein Aussetzer und zählt auch nicht für die Reserve */
            bool settled = (uint32_t)esp_timer_get_time() - s_stream_start_us > 100000;
            if (settled && fill == 0) { s_underruns++; s_underruns_win++; }
            if (settled && fill < s_min_fill) s_min_fill = fill;
            while (fill < target) {
                render_dry(k);            /* parallel dazu: Effekte von Block k ^ 1 auf Kern 0 */
                bool full = false;
                if (pending) {
                    xSemaphoreTake(s_fx_done, portMAX_DELAY);
                    pending = false;
                    /* nach jedem Block neu nachsehen: ein langer Block (z. B. beim Engine-Wechsel) kann den
                     * Puffer leeren, ohne dass die Prüfung beim Wecken es sieht */
                    uint32_t now_fill = usb_audio_fifo_frames();
                    if (settled && now_fill == 0) { s_underruns++; s_underruns_win++; }
                    if (settled && now_fill < s_min_fill) s_min_fill = now_fill;
                    full = usb_audio_write(s_out[k ^ 1], AUDIO_BLOCK) < AUDIO_BLOCK;
                    fill = now_fill + AUDIO_BLOCK;
                }
                s_fx_slot = k;
                pending = true;
                xTaskNotifyGive(s_fx_task);
                k ^= 1;
                if (full) break;
            }
        } else {
            s_was_streaming = false;
            /* Kein Stream: trotzdem in Echtzeit weiterrechnen, damit Hüllkurven
             * und Noten-Events sauber durchlaufen */
            render_dry(k);
            if (pending) { xSemaphoreTake(s_fx_done, portMAX_DELAY); pending = false; }
            s_fx_slot = k;
            pending = true;
            xTaskNotifyGive(s_fx_task);
            k ^= 1;
            vTaskDelay(1);
        }
    }
}

/* ------------------------------------------------------------------ */
/* MIDI vom Rechner und von der MIDI-Buchse (beides aus der MIDI-Task)  */
/* ------------------------------------------------------------------ */
/* per MIDI Bank Select (CC 0) gewählte Bank je Eingang, -1 = Bank der aktuellen Engine */
static int s_bank_sel[2] = { -1, -1 };

static void on_midi(int src, uint8_t status, uint8_t d1, uint8_t d2)
{
    if (status >= 0xF8) {                     /* MIDI-Clock, Start, Stop → Sequencer */
        if (status == 0xFE || status == 0xFF) return;        /* Active Sensing, Reset */
        if (!midi_clock_accept(src, status, (uint32_t)(esp_timer_get_time() / 1000))) return;
        if (!swarm_following()) seq_midi_realtime(status);   /* als MES-Swarm-Folger gilt der Takt des Leiters */
        return;
    }
    if ((status & 0xF0) == 0xB0 && (d1 == 0 || d1 == 32)) {   /* Bank Select: CC 0 = Bank (Engine) */
        if (d1 == 0) s_bank_sel[src] = d2 < PRESET_BANKS ? d2 : -1;
        return;
    }
    if ((status & 0xF0) == 0xC0) {            /* Program Change → Preset in der gewählten Bank */
        int bank = s_bank_sel[src] >= 0 ? s_bank_sel[src] : (int)synth_get_param(P_ENGINE);
        int index = PRESET_INDEX(bank, d1 % PRESET_SLOTS);
        if (preset_load(index) == ESP_OK) {
            char msg[16];
            snprintf(msg, sizeof(msg), "preset %d", index);
            web_broadcast(msg);
        }
        return;
    }
    if ((status & 0xF0) == 0x90 && d2) s_last_note_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    /* MES-Swarm-Leiter: Noten auf die Geräte verteilen (false = spielt ein anderes Gerät) */
    if ((status & 0xE0) == 0x80 && !swarm_route_note(status, d1, d2)) return;
    synth_midi(status, d1, d2);
}
static void on_midi_usb(uint8_t status, uint8_t d1, uint8_t d2) { on_midi(MIDI_SRC_USB, status, d1, d2); }
static void on_midi_din(uint8_t status, uint8_t d1, uint8_t d2) { on_midi(MIDI_SRC_DIN, status, d1, d2); }

/* ------------------------------------------------------------------ */
/* BOOT-Taste und Status-LED                                           */
/* ------------------------------------------------------------------ */
static void ui_task(void *arg)
{
    (void)arg;
    led_strip_handle_t leds[2] = {NULL, NULL};
    const int led_pins[2] = {CONFIG_SYNTH_LED_GPIO, CONFIG_SYNTH_LED_GPIO2};
    for (int i = 0; i < 2; i++) {
        if (led_pins[i] < 0 || (i == 1 && led_pins[1] == led_pins[0])) continue;
        led_strip_config_t strip_cfg = {
            .strip_gpio_num = led_pins[i],
            .max_leds = 1,
            .led_model = LED_MODEL_WS2812,
            .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
        };
        led_strip_rmt_config_t rmt_cfg = { .resolution_hz = 10 * 1000 * 1000 };
        if (led_strip_new_rmt_device(&strip_cfg, &rmt_cfg, &leds[i]) != ESP_OK) leds[i] = NULL;
    }
    gpio_config_t io = { .pin_bit_mask = 1ULL << BOOT_GPIO, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE };
    gpio_config(&io);

    uint32_t pressed_ms = 0, t = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(20));
        t += 20;

        /* Taste */
        bool down = gpio_get_level(BOOT_GPIO) == 0;
        if (down) {
            pressed_ms += 20;
            if (pressed_ms == 5000) {
                ESP_LOGW(TAG, "WLAN wird zurückgesetzt");
                wifi_forget_credentials();
                vTaskDelay(pdMS_TO_TICKS(300));
                esp_restart();
            }
        } else if (pressed_ms) {
            if (pressed_ms < 800) {
                /* nächstes Preset in der Bank der aktuellen Engine */
                int bank = (int)synth_get_param(P_ENGINE), cur = preset_current();
                int slot = (cur >= 0 && cur / PRESET_SLOTS == bank) ? cur % PRESET_SLOTS : -1;
                for (int i = 0; i < PRESET_SLOTS; i++) {
                    slot = (slot + 1) % PRESET_SLOTS;
                    if (preset_load(PRESET_INDEX(bank, slot)) == ESP_OK) break;
                }
                char msg[16];
                snprintf(msg, sizeof(msg), "preset %d", preset_current());
                web_broadcast(msg);
            } else {
                synth_panic();
            }
            pressed_ms = 0;
        }

        /* Demo-Song zu Ende: vorigen Klang und Sound B wiederherstellen. Solange er läuft, wechselt er selbst
         * Engines und Klänge – dann kein Preset nachladen. */
        if (demo_poll()) perf_reapply();

        /* Engine-Wechsel ohne Preset: zuletzt gewähltes Preset der Engine laden (sonst Platz 1) */
        int pl = demo_current() >= 0 ? -1 : preset_poll(t);
        if (pl >= 0) {
            char msg[24];
            snprintf(msg, sizeof(msg), "preset %d", pl);
            web_broadcast(msg);
        }

        /* Pattern-Kette und Spielhilfen */
        int cr = __atomic_exchange_n(&s_chain_req, -1, __ATOMIC_ACQ_REL);
        if (cr >= 0) pattern_queue(cr);
        if (pattern_poll_switch()) web_broadcast("seqreload");
        const char *pm = perf_poll();
        if (pm) web_broadcast(pm);

        /* LED (gedimmt) */
        if (!leds[0] && !leds[1]) continue;
        uint8_t r = 0, g = 0, b = 0;
        uint32_t now = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
        if (down)                                 { r = 20; g = 20; b = 0; }
        else if (now - s_last_note_ms < 60)       { r = 25; g = 25; b = 25; }
        else if (usb_audio_is_streaming())        { g = 18; }
        else if (wifi_is_ap_mode())               { b = (t / 500) % 2 ? 20 : 0; }
        else if (wifi_is_connected())             { g = 10; b = 14; }
        else                                      { r = 15; }
        for (int i = 0; i < 2; i++) {
            if (!leds[i]) continue;
            led_strip_set_pixel(leds[i], 0, r, g, b);
            led_strip_refresh(leds[i]);
        }
    }
}

/* ------------------------------------------------------------------ */
void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    ESP_LOGI(TAG, "MES Multi-Engine Synth, Firmware %s (%s %s)", esp_app_get_description()->version,
             esp_app_get_description()->date, esp_app_get_description()->time);

    synth_init();
    seq_init();
    preset_load(0);
    pattern_load(PATTERN_INDEX((int)synth_get_param(P_ENGINE), 0), false);
    perf_init();
    seq_set_hooks(seq_note_out, seq_chain_req);
    synth_set_note_out(arp_note_out);

    rec_init();
    s_fx_done = xSemaphoreCreateBinary();
    xTaskCreatePinnedToCore(fx_task, "fx", 4096, NULL, configMAX_PRIORITIES - 3, &s_fx_task, 0);
    xTaskCreatePinnedToCore(audio_task, "audio", 6144, NULL, configMAX_PRIORITIES - 4, &s_audio_task, 1);
    midi_din_init(on_midi_din);           /* vor der MIDI-Task, die beide Eingänge bedient */
    usb_audio_midi_init(on_midi_usb, s_audio_task);
    xTaskCreatePinnedToCore(ui_task, "ui", 4096, NULL, 3, NULL, 0);

    mes_wifi_start();
    swarm_start();
    web_server_start();
    panel_task_start();

    /* Absicherung beim Update über WLAN: Eine neu installierte Firmware startet zunächst „auf Probe“.
     * Erst wenn sie 20 s stabil läuft (Audio-Task lebt, Webserver läuft, Speicher reicht), wird sie
     * bestätigt. Stürzt sie vorher ab oder hängt, setzt der Bootloader beim nächsten Neustart
     * automatisch auf die vorherige Firmware zurück. */
    const esp_partition_t *running = esp_ota_get_running_partition();
    esp_ota_img_states_t st = ESP_OTA_IMG_UNDEFINED;
    bool on_trial = running && esp_ota_get_state_partition(running, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY;
    if (on_trial) ESP_LOGW(TAG, "Neue Firmware läuft auf Probe – Bestätigung nach 20 s stabilem Betrieb");
    const esp_partition_t *bad = esp_ota_get_last_invalid_partition();
    if (bad) {
        esp_app_desc_t d;
        if (esp_ota_get_partition_description(bad, &d) == ESP_OK)
            ESP_LOGW(TAG, "Firmware %s in %s war fehlerhaft und wurde zurückgesetzt", d.version, bad->label);
    }
    uint32_t loops0 = s_audio_loops;
    int64_t t0 = esp_timer_get_time();

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(2000));
        if (on_trial && esp_timer_get_time() - t0 > 20000000) {
            bool healthy = s_audio_loops - loops0 > 1000 && web_server_running() &&
                           heap_caps_get_free_size(MALLOC_CAP_INTERNAL) > 16 * 1024;
            if (healthy) {
                esp_ota_mark_app_valid_cancel_rollback();
                on_trial = false;
                ESP_LOGI(TAG, "Neue Firmware bestätigt");
                web_broadcast("otaok");
            } else if (esp_timer_get_time() - t0 > 60000000) {
                ESP_LOGE(TAG, "Neue Firmware läuft nicht stabil – zurück zur vorherigen");
                esp_ota_mark_app_invalid_rollback_and_reboot();
            }
        }
        ESP_LOGI(TAG, "USB %s, Audio %s, Stimmen %d, CPU %u %% (Engine %u, Chorus %u, Delay %u, Hall %u; Spitze %u %%), Reserve %.1f ms, Aussetzer %" PRIu32 ", freier RAM %u KB (PSRAM %u KB)",
                 usb_is_mounted() ? "verbunden" : "getrennt",
                 usb_audio_is_streaming() ? "läuft" : "aus",
                 synth_active_voices(), (unsigned)s_cpu_pct, (unsigned)s_load_pct[SYNTH_LOAD_ENGINE],
                 (unsigned)s_load_pct[SYNTH_LOAD_CHORUS], (unsigned)s_load_pct[SYNTH_LOAD_DELAY],
                 (unsigned)s_load_pct[SYNTH_LOAD_REVERB], (unsigned)s_cpu_peak_pct, s_reserve_frames / 48.0, s_underruns,
                 (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
                 (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
        static uint32_t din_rx0, din_tx0;
        uint32_t din_rx, din_tx;
        midi_din_stats(&din_rx, &din_tx);
        if (din_rx != din_rx0 || din_tx != din_tx0)
            ESP_LOGI(TAG, "MIDI-Buchsen: %" PRIu32 " Nachrichten empfangen, %" PRIu32 " gesendet", din_rx, din_tx);
        din_rx0 = din_rx; din_tx0 = din_tx;
    }
}
