/* MIDI über die Buchsen (UART1), siehe midi_din.h */
#include <string.h>
#include "midi_din.h"

#ifdef SYNTH_HOST
/* PC-Test: Bytes liefert und nimmt test/midi_test.c */
bool din_hw_init(void);
int  din_hw_read(uint8_t *b, int cap);
int  din_hw_write(const uint8_t *b, int n);
#else
#include "sdkconfig.h"
#include "driver/uart.h"
#include "esp_log.h"

#define DIN_UART UART_NUM_1
static const char *TAG = "midi_din";

static bool din_hw_init(void)
{
    if (CONFIG_SYNTH_MIDI_DIN_TX < 0 && CONFIG_SYNTH_MIDI_DIN_RX < 0) return false;
    const uart_config_t cfg = {
        .baud_rate  = 31250,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    /* Kein Sendepuffer im Treiber: uart_tx_chars() füllt nur den Hardware-FIFO und wartet nie */
    esp_err_t e = uart_driver_install(DIN_UART, 512, 0, 0, NULL, 0);
    if (e != ESP_OK) { ESP_LOGE(TAG, "UART: %s", esp_err_to_name(e)); return false; }
    if ((e = uart_param_config(DIN_UART, &cfg)) == ESP_OK &&
        /* Die Transistorstufe invertiert den Ausgang. Vor uart_set_pin(), sonst sendet der Pin ein Störbyte. */
        (e = uart_set_line_inverse(DIN_UART, UART_SIGNAL_TXD_INV)) == ESP_OK &&
        (e = uart_set_pin(DIN_UART, CONFIG_SYNTH_MIDI_DIN_TX, CONFIG_SYNTH_MIDI_DIN_RX,
                          UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE)) == ESP_OK)
        /* Jedes Byte sofort melden; voreingestellt käme es erst nach 120 Bytes oder gut 3 ms Pause an */
        e = uart_set_rx_full_threshold(DIN_UART, 1);
    if (e != ESP_OK) {
        ESP_LOGE(TAG, "UART: %s", esp_err_to_name(e));
        uart_driver_delete(DIN_UART);
        return false;
    }
    ESP_LOGI(TAG, "MIDI-Buchsen an UART1: TX GPIO%d, RX GPIO%d", CONFIG_SYNTH_MIDI_DIN_TX, CONFIG_SYNTH_MIDI_DIN_RX);
    return true;
}
static int din_hw_read(uint8_t *b, int cap)        { return uart_read_bytes(DIN_UART, b, (uint32_t)cap, 0); }
static int din_hw_write(const uint8_t *b, int n)   { return uart_tx_chars(DIN_UART, (const char *)b, (uint32_t)n); }
#endif

static midi_din_handler_t s_handler;
static bool               s_ok;
static volatile bool      s_thru;
static bool               s_thru_was;
static volatile uint32_t  s_n_rx, s_n_tx;

/* ---- Sendepuffer (nur MIDI-Task): ganze Nachrichten hinein, Bytes hinaus ---- */
#define TX_N 512
static uint8_t  s_tx[TX_N];
static uint32_t s_tx_w, s_tx_r;

static uint32_t tx_free(void) { return TX_N - (s_tx_w - s_tx_r); }

static void tx_put(uint8_t st, uint8_t d1, uint8_t d2, int len)
{
    if (tx_free() < (uint32_t)len) return;
    const uint8_t m[3] = { st, d1, d2 };
    for (int i = 0; i < len; i++) s_tx[s_tx_w++ % TX_N] = m[i];
    s_n_tx++;
}

static void tx_flush(void)
{
    while (s_tx_w != s_tx_r) {
        uint32_t at = s_tx_r % TX_N, n = s_tx_w - s_tx_r;
        if (n > TX_N - at) n = TX_N - at;
        int w = din_hw_write(&s_tx[at], (int)n);
        if (w <= 0) return;
        s_tx_r += (uint32_t)w;
        if ((uint32_t)w < n) return;           /* Hardware-FIFO voll: nächste Millisekunde weiter */
    }
}

/* ---- Noten vom Audio-Task: ein Schreiber, ein Leser ---- */
#define NQ_N 256
static uint8_t           s_nq[NQ_N][3];
static volatile uint32_t s_nq_w, s_nq_r;
static uint32_t          s_on[MIDI_DIN_SRC_N][4];   /* gesendete, noch klingende Noten */

void midi_din_note(int src, uint8_t status, uint8_t note, uint8_t vel, bool enabled)
{
    if (!s_ok) return;
    note &= 0x7F;
    uint32_t *w32 = &s_on[src][note >> 5], bit = 1u << (note & 31);
    bool on = (status & 0xF0) == 0x90 && vel;
    if (on ? !enabled : !(*w32 & bit)) return;
    uint32_t w = s_nq_w, used = w - __atomic_load_n(&s_nq_r, __ATOMIC_ACQUIRE);
    /* Note-On nur, solange Platz für die Note-Offs bleibt */
    if (used >= (on ? NQ_N - 64u : (uint32_t)NQ_N)) return;
    uint8_t *m = s_nq[w % NQ_N];
    m[0] = status; m[1] = note; m[2] = vel & 0x7F;
    if (on) *w32 |= bit; else *w32 &= ~bit;
    __atomic_store_n(&s_nq_w, w + 1, __ATOMIC_RELEASE);
}

/* ---- Eingang: Bytes zu Nachrichten (Running Status, Echtzeit mitten in Nachrichten) ---- */
static uint8_t s_st, s_need, s_have, s_d[2];

static void message(uint8_t st, uint8_t d1, uint8_t d2, int len)
{
    s_n_rx++;
    if (s_thru) tx_put(st, d1, d2, len);
    if (s_handler && (st < 0xF0 || st >= 0xF8)) s_handler(st, d1, d2);
}

static void parse(uint8_t b)
{
    if (b >= 0xF8) {                           /* Clock, Start, Stop …: unterbricht nichts */
        if (b != 0xF9 && b != 0xFD) message(b, 0, 0, 1);
        return;
    }
    if (b >= 0x80) {
        s_have = 0;
        s_st = b;
        if (b < 0xF0)                    s_need = (b & 0xE0) == 0xC0 ? 1 : 2;
        else if (b == 0xF1 || b == 0xF3) s_need = 1;
        else if (b == 0xF2)              s_need = 2;
        else {                                 /* SysEx (Daten überlesen), Tune Request, undefiniert */
            s_st = 0;
            if (b == 0xF6) message(b, 0, 0, 1);
        }
        return;
    }
    if (!s_st) return;
    s_d[s_have++] = b;
    if (s_have < s_need) return;
    uint8_t st = s_st;
    s_have = 0;
    if (st >= 0xF0) s_st = 0;                  /* Running Status nur für Kanalnachrichten */
    message(st, s_d[0], s_need == 2 ? s_d[1] : 0, 1 + s_need);
}

/* ------------------------------------------------------------------ */
void midi_din_init(midi_din_handler_t handler)
{
    s_handler = handler;
    s_ok = din_hw_init();
}

bool midi_din_available(void) { return s_ok; }
void midi_din_set_thru(bool on) { s_thru = on; }

void midi_din_stats(uint32_t *received, uint32_t *sent)
{
    if (received) *received = s_n_rx;
    if (sent)     *sent = s_n_tx;
}

void midi_din_poll(void)
{
    if (!s_ok) return;
    bool thru = s_thru;
    if (s_thru_was && !thru) {
        /* Thru ausgeschaltet: durchgereichte Noten loslassen, ihre Note-Offs kommen nicht mehr hinaus */
        if (tx_free() < 16 * 6) { tx_flush(); return; }
        for (int c = 0; c < 16; c++) { tx_put((uint8_t)(0xB0 | c), 64, 0, 3); tx_put((uint8_t)(0xB0 | c), 123, 0, 3); }
    }
    s_thru_was = thru;

    uint8_t b[64];
    int n;
    while ((n = din_hw_read(b, sizeof(b))) > 0) {
        for (int i = 0; i < n; i++) parse(b[i]);
        if (n < (int)sizeof(b)) break;
    }
    /* Eigene Noten warten, wenn es eng wird: Thru kann nicht warten */
    while (tx_free() >= TX_N / 2 && __atomic_load_n(&s_nq_w, __ATOMIC_ACQUIRE) != s_nq_r) {
        const uint8_t *m = s_nq[s_nq_r % NQ_N];
        tx_put(m[0], m[1], m[2], 3);
        __atomic_store_n(&s_nq_r, s_nq_r + 1, __ATOMIC_RELEASE);
    }
    tx_flush();
}

bool midi_clock_accept(int src, uint8_t status, uint32_t now_ms)
{
    static int      holder = -1;               /* sendet gerade Clock, -1 = niemand */
    static uint32_t last;
    if (holder >= 0 && now_ms - last > 500) holder = -1;
    if (holder >= 0 && holder != src) return false;
    if (status == 0xF8) { holder = src; last = now_ms; }
    return true;
}
