/*
 * USB-Teil: TinyUSB-Initialisierung, Audio-Callbacks und MIDI-Empfang.
 *
 * Takt: Der Rechner holt jede Millisekunde ein Audiopaket ab. Nach jedem
 * gesendeten Paket weckt der Interrupt den Audio-Task, der den FIFO wieder
 * bis zur Zielmarke auffüllt. Die Synth-Engine läuft so exakt im USB-Takt,
 * es gibt keine Taktdrift und kein Resampling.
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_private/usb_phy.h"
#include "tusb.h"
#include "usb_audio_midi.h"
#include "midi_din.h"

static const char *TAG = "usb";

static usb_phy_handle_t   s_phy;
static usb_midi_handler_t s_midi_handler;
static TaskHandle_t       s_audio_task;
static volatile bool      s_streaming;
static volatile bool      s_mounted;

/* ------------------------------------------------------------------ */
/* Geräte-Status                                                       */
/* ------------------------------------------------------------------ */
void tud_mount_cb(void)   { s_mounted = true;  ESP_LOGI(TAG, "Mit Rechner verbunden"); }
void tud_umount_cb(void)  { s_mounted = false; s_streaming = false; ESP_LOGI(TAG, "Vom Rechner getrennt"); }
void tud_suspend_cb(bool remote_wakeup_en) { (void)remote_wakeup_en; s_streaming = false; }
void tud_resume_cb(void)  {}

bool usb_is_mounted(void)         { return s_mounted; }
bool usb_audio_is_streaming(void) { return s_streaming; }

/* ------------------------------------------------------------------ */
/* Audio-FIFO                                                          */
/* ------------------------------------------------------------------ */
uint32_t usb_audio_fifo_frames(void)
{
    tu_fifo_t *ff = tud_audio_get_ep_in_ff();
    return ff ? tu_fifo_count(ff) / SYNTH_USB_BYTES_PER_FRAME : 0;
}

uint32_t usb_audio_target_frames(void)
{
    /* Flusskontrolle sendet 48 Frames/ms, solange der FIFO um die Schwelle
     * (halbe Tiefe) gefüllt ist. Wir halten ihn knapp darüber. */
    uint16_t thr = tud_audio_get_ep_in_fifo_threshold();
    if (thr == 0) thr = CFG_TUD_AUDIO_FUNC_1_EP_IN_SW_BUF_SZ / 2;
    return thr / SYNTH_USB_BYTES_PER_FRAME + SYNTH_USB_SAMPLE_RATE / 1000;
}

uint32_t usb_audio_write(const int16_t *frames, uint32_t n)
{
    uint16_t written = tud_audio_write(frames, (uint16_t)(n * SYNTH_USB_BYTES_PER_FRAME));
    return written / SYNTH_USB_BYTES_PER_FRAME;
}

/* Aus dem USB-Interrupt: ein Paket ist raus → Audio-Task wecken */
bool tud_audio_tx_done_isr(uint8_t rhport, uint16_t n_bytes_sent, uint8_t func_id,
                           uint8_t ep_in, uint8_t cur_alt_setting)
{
    (void)rhport; (void)n_bytes_sent; (void)func_id; (void)ep_in; (void)cur_alt_setting;
    if (s_audio_task) {
        BaseType_t woken = pdFALSE;
        vTaskNotifyGiveFromISR(s_audio_task, &woken);
        portYIELD_FROM_ISR(woken);
    }
    return true;
}

/* ------------------------------------------------------------------ */
/* Audio-Steuerrequests                                                */
/* ------------------------------------------------------------------ */
bool tud_audio_set_itf_cb(uint8_t rhport, tusb_control_request_t const *p_request)
{
    (void)rhport;
    uint8_t itf = tu_u16_low(p_request->wIndex);
    uint8_t alt = tu_u16_low(p_request->wValue);
    if (itf == ITF_NUM_AUDIO_STREAMING) {
        s_streaming = (alt != 0);
        ESP_LOGI(TAG, "Audio-Stream %s", s_streaming ? "gestartet" : "gestoppt");
    }
    return true;
}

bool tud_audio_set_itf_close_ep_cb(uint8_t rhport, tusb_control_request_t const *p_request)
{
    (void)rhport;
    if (tu_u16_low(p_request->wIndex) == ITF_NUM_AUDIO_STREAMING) s_streaming = false;
    return true;
}

bool tud_audio_get_req_entity_cb(uint8_t rhport, tusb_control_request_t const *p_request)
{
    uint8_t ctrl_sel  = tu_u16_high(p_request->wValue);
    uint8_t entity_id = tu_u16_high(p_request->wIndex);

    if (entity_id == UAC2_ENTITY_CLOCK) {
        if (ctrl_sel == AUDIO20_CS_CTRL_SAM_FREQ) {
            if (p_request->bRequest == AUDIO20_CS_REQ_CUR) {
                /* Die Antwort über diese Funktion teilt der Flusskontrolle die Rate mit */
                audio20_control_cur_4_t cur = { .bCur = (int32_t)tu_htole32(SYNTH_USB_SAMPLE_RATE) };
                return tud_audio_buffer_and_schedule_control_xfer(rhport, p_request, &cur, sizeof(cur));
            }
            if (p_request->bRequest == AUDIO20_CS_REQ_RANGE) {
                audio20_control_range_4_n_t(1) range = { .wNumSubRanges = tu_htole16(1) };
                range.subrange[0].bMin = (int32_t)SYNTH_USB_SAMPLE_RATE;
                range.subrange[0].bMax = (int32_t)SYNTH_USB_SAMPLE_RATE;
                range.subrange[0].bRes = 0;
                return tud_audio_buffer_and_schedule_control_xfer(rhport, p_request, &range, sizeof(range));
            }
        } else if (ctrl_sel == AUDIO20_CS_CTRL_CLK_VALID && p_request->bRequest == AUDIO20_CS_REQ_CUR) {
            audio20_control_cur_1_t valid = { .bCur = 1 };
            return tud_audio_buffer_and_schedule_control_xfer(rhport, p_request, &valid, sizeof(valid));
        }
    }
    ESP_LOGD(TAG, "Unbehandelter GET: Entity %u, Control %u", entity_id, ctrl_sel);
    return false;
}

bool tud_audio_set_req_entity_cb(uint8_t rhport, tusb_control_request_t const *p_request, uint8_t *buf)
{
    (void)rhport; (void)buf;
    uint8_t ctrl_sel  = tu_u16_high(p_request->wValue);
    uint8_t entity_id = tu_u16_high(p_request->wIndex);
    /* Feste Rate: SET_CUR der Abtastrate wird akzeptiert (nur 48 kHz ist angeboten) */
    return entity_id == UAC2_ENTITY_CLOCK && ctrl_sel == AUDIO20_CS_CTRL_SAM_FREQ &&
           p_request->bRequest == AUDIO20_CS_REQ_CUR;
}

/* ------------------------------------------------------------------ */
/* Tasks                                                               */
/* ------------------------------------------------------------------ */
static void tusb_task(void *arg)
{
    (void)arg;
    /* Init in diesem Task, damit der USB-Interrupt auf Kern 1 landet (weg vom WLAN) */
    tusb_rhport_init_t dev_init = { .role = TUSB_ROLE_DEVICE, .speed = TUSB_SPEED_AUTO };
    if (!tusb_init(SYNTH_USB_RHPORT, &dev_init)) {
        ESP_LOGE(TAG, "TinyUSB-Initialisierung fehlgeschlagen");
        vTaskDelete(NULL);
    }
    ESP_LOGI(TAG, "TinyUSB läuft");
    for (;;) tud_task();
}

/* Ausgangspuffer: ein Schreiber (Audio-Task), ein Leser (MIDI-Task) */
#define MIDI_OUT_N 256
static uint8_t s_mo[MIDI_OUT_N][3];
static volatile uint32_t s_mo_w, s_mo_r;

void usb_midi_send(uint8_t status, uint8_t d1, uint8_t d2)
{
    uint32_t w = s_mo_w;
    if (w - __atomic_load_n(&s_mo_r, __ATOMIC_ACQUIRE) >= MIDI_OUT_N) return;   /* voll: verwerfen */
    s_mo[w % MIDI_OUT_N][0] = status; s_mo[w % MIDI_OUT_N][1] = d1 & 0x7F; s_mo[w % MIDI_OUT_N][2] = d2 & 0x7F;
    __atomic_store_n(&s_mo_w, w + 1, __ATOMIC_RELEASE);
}

static void midi_task(void *arg)
{
    (void)arg;
    uint8_t pkt[4];
    for (;;) {
        /* ausgehende Noten verschicken (ohne angeschlossenen Rechner verwerfen) */
        while (__atomic_load_n(&s_mo_w, __ATOMIC_ACQUIRE) != s_mo_r) {
            uint8_t *m = s_mo[s_mo_r % MIDI_OUT_N];
            if (tud_midi_mounted()) {
                uint8_t len = (m[0] & 0xF0) == 0xC0 || (m[0] & 0xF0) == 0xD0 ? 2 : 3;
                if (tud_midi_stream_write(0, m, len) != len) break;   /* Puffer voll: später weiter */
            }
            __atomic_store_n(&s_mo_r, s_mo_r + 1, __ATOMIC_RELEASE);
        }
        while (tud_midi_available() && tud_midi_packet_read(pkt)) {
            uint8_t cin = pkt[0] & 0x0F;   /* Code Index Number */
            if (!s_midi_handler) continue;
            if (cin >= 0x8 && cin <= 0xE) s_midi_handler(pkt[1], pkt[2], pkt[3]);
            else if (cin == 0xF && pkt[1] >= 0xF8) s_midi_handler(pkt[1], 0, 0);   /* Clock/Start/Stop */
        }
        midi_din_poll();               /* MIDI-Buchsen (UART), gleiche Task */
        vTaskDelay(1);
    }
}

void usb_audio_midi_init(usb_midi_handler_t midi_handler, TaskHandle_t audio_task)
{
    s_midi_handler = midi_handler;
    s_audio_task = audio_task;
    usb_desc_init_serial();

    usb_phy_config_t phy_conf = {
        .controller = USB_PHY_CTRL_OTG,
#if CONFIG_IDF_TARGET_ESP32P4
        /* ESP32-P4: USB-C-Buchse "USB OTG" = OTG 2.0 High-Speed mit UTMI-PHY (TinyUSB-Port 1) */
        .target     = USB_PHY_TARGET_UTMI,
        .otg_speed  = USB_PHY_SPEED_HIGH,
#else
        .target     = USB_PHY_TARGET_INT,
#endif
        .otg_mode   = USB_OTG_MODE_DEVICE,
    };
    ESP_ERROR_CHECK(usb_new_phy(&phy_conf, &s_phy));

    xTaskCreatePinnedToCore(tusb_task, "tusb", 4096, NULL, configMAX_PRIORITIES - 1, NULL, 1);
    xTaskCreatePinnedToCore(midi_task, "midi", 3072, NULL, configMAX_PRIORITIES - 6, NULL, 1);
}
