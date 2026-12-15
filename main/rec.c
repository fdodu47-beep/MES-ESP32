/*
 * Aufnahme der Demo-Songs (siehe rec.h)
 */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "rec.h"
#include "demo.h"
#include "web_server.h"

static const char *TAG = "rec";

#define RING_FRAMES  32768             /* 0,68 s Vorrat (128 KB im PSRAM) */
#define BLK_BYTES    2048
#define BLK_FRAMES   2041              /* (2048 - 2 × 4) × 2 / 2 + 1 */
#define MSG_BLOCKS   6                 /* ca. 0,26 s je Nachricht */
#define MAX_INFLIGHT 4

static int16_t          *s_ring;       /* Stereo-Frames */
static volatile uint32_t s_w, s_r;     /* Frames, laufend gezählt */
static volatile int      s_fd = -1;    /* angemeldeter Browser */
static volatile bool     s_active;     /* nimmt gerade auf (Effekt-Task) */
static volatile bool     s_end;        /* Song zu Ende: Rest senden */
static volatile uint32_t s_lost;
static volatile int      s_inflight;
static TaskHandle_t      s_task;
static volatile bool     s_pcm;        /* true: unkomprimiert senden ("MESP"), sonst IMA-ADPCM ("MESA") */

/* ---- IMA ADPCM ---- */
static const int16_t k_step[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
    5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
    27086, 29794, 32767};
static const int8_t k_idx[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

typedef struct { int pred, idx; } ima_t;
static ima_t s_ch[2];

static uint8_t ima_nibble(ima_t *c, int x)
{
    int step = k_step[c->idx], diff = x - c->pred, code = 0;
    if (diff < 0) { code = 8; diff = -diff; }
    int dq = step >> 3;
    if (diff >= step) { code |= 4; diff -= step; dq += step; }
    step >>= 1;
    if (diff >= step) { code |= 2; diff -= step; dq += step; }
    step >>= 1;
    if (diff >= step) { code |= 1; dq += step; }
    c->pred += (code & 8) ? -dq : dq;
    if (c->pred > 32767) c->pred = 32767;
    if (c->pred < -32768) c->pred = -32768;
    c->idx += k_idx[code];
    if (c->idx < 0) c->idx = 0;
    if (c->idx > 88) c->idx = 88;
    return (uint8_t)code;
}

static inline int16_t ring_at(uint32_t frame, int ch) { return s_ring[(frame % RING_FRAMES) * 2 + ch]; }

/* Einen Block aus dem Ring (ab s_r, n Frames, Rest mit Stille) kodieren */
static void encode_block(uint8_t *out, uint32_t n)
{
    uint32_t r = s_r;
    for (int c = 0; c < 2; c++) {
        int16_t x = n ? ring_at(r, c) : 0;
        s_ch[c].pred = x;   /* erster Frame unkomprimiert im Kopf */
        out[c * 4] = (uint8_t)(x & 0xFF);
        out[c * 4 + 1] = (uint8_t)((uint16_t)x >> 8);
        out[c * 4 + 2] = (uint8_t)s_ch[c].idx;
        out[c * 4 + 3] = 0;
    }
    uint8_t *p = out + 8;
    for (uint32_t g = 0; g < (BLK_FRAMES - 1) / 8; g++) {
        for (int c = 0; c < 2; c++) {
            for (int k = 0; k < 4; k++) {
                uint32_t f0 = 1 + g * 8 + k * 2, f1 = f0 + 1;
                int a = f0 < n ? ring_at(r + f0, c) : 0, b = f1 < n ? ring_at(r + f1, c) : 0;
                uint8_t lo = ima_nibble(&s_ch[c], a), hi = ima_nibble(&s_ch[c], b);
                *p++ = (uint8_t)(lo | (hi << 4));
            }
        }
    }
    s_r = r + n;
}

/* Unkomprimiert: n Frames aus dem Ring kopieren */
static void copy_block(uint8_t *out, uint32_t n)
{
    uint32_t r = s_r;
    int16_t *o = (int16_t *)out;
    for (uint32_t i = 0; i < n; i++) { o[2 * i] = ring_at(r + i, 0); o[2 * i + 1] = ring_at(r + i, 1); }
    s_r = r + n;
}

static void sent_cb(void) { __atomic_fetch_sub(&s_inflight, 1, __ATOMIC_ACQ_REL); }

static void rec_task(void *arg)
{
    (void)arg;
    uint32_t block = 0;
    uint8_t *msg = NULL;
    size_t len = 0;
    int nb = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(20));
        int fd = s_fd;
        if (fd < 0) { block = 0; nb = 0; if (msg) { free(msg); msg = NULL; } continue; }
        for (;;) {
            uint32_t avail = s_w - s_r;
            bool end = s_end && !s_active;
            if (avail < BLK_FRAMES && !end) break;
            const bool pcm = s_pcm;
            const size_t bb = pcm ? BLK_FRAMES * 4 : BLK_BYTES;   /* Bytes je Block */
            if (avail) {
                if (!msg) { msg = heap_caps_malloc(12 + MSG_BLOCKS * bb, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); len = 12; }
                if (!msg) break;
                uint32_t n = avail < BLK_FRAMES ? avail : BLK_FRAMES;
                if (pcm) { copy_block(msg + len, n); len += n * 4; }
                else     { encode_block(msg + len, n); len += BLK_BYTES; }
                nb++;
            }
            bool last = end && s_w == s_r;
            if (nb && (nb == MSG_BLOCKS || last)) {
                while (__atomic_load_n(&s_inflight, __ATOMIC_ACQUIRE) >= MAX_INFLIGHT && s_fd == fd) vTaskDelay(pdMS_TO_TICKS(10));
                memcpy(msg, pcm ? "MESP" : "MESA", 4);
                uint32_t first = block;
                memcpy(msg + 4, &first, 4);
                uint16_t n16 = (uint16_t)nb, fl = last ? 1 : 0;
                memcpy(msg + 8, &n16, 2);
                memcpy(msg + 10, &fl, 2);
                __atomic_fetch_add(&s_inflight, 1, __ATOMIC_ACQ_REL);
                if (!web_send_binary(fd, msg, len, sent_cb)) {   /* übernimmt msg in jedem Fall */
                    sent_cb();
                    s_fd = -1;
                }
                msg = NULL;
                block += (uint32_t)nb;
                nb = 0;
            }
            if (last) {
                char t[48];
                snprintf(t, sizeof(t), "demo recend %lu %lu", (unsigned long)block, (unsigned long)s_lost);
                web_send_text(fd, t);
                ESP_LOGI(TAG, "Aufnahme fertig: %lu Blöcke, %lu Frames verloren", (unsigned long)block, (unsigned long)s_lost);
                s_end = false;
                s_fd = -1;
                block = 0;
                break;
            }
            if (s_fd != fd) break;
        }
    }
}

void rec_init(void)
{
    s_ring = heap_caps_calloc(RING_FRAMES * 2, sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_ring) { ESP_LOGW(TAG, "Kein PSRAM: Demo-Aufnahme nicht verfügbar"); return; }
    xTaskCreatePinnedToCore(rec_task, "rec", 3072, NULL, 2, &s_task, 0);
}

bool rec_available(void) { return s_ring != NULL; }

bool rec_arm(int fd, bool pcm)
{
    if (!s_ring) return false;
    s_fd = -1;
    vTaskDelay(pdMS_TO_TICKS(30));   /* laufende Übertragung an einen anderen Browser endet */
    s_active = false;
    s_end = false;
    s_lost = 0;
    s_r = s_w;
    s_pcm = pcm;
    s_fd = fd;
    return true;
}

void rec_disarm(void) { s_fd = -1; s_active = false; s_end = false; }

void rec_feed(const int16_t *lr, int frames)
{
    if (s_fd < 0 || !s_ring) return;
    if (demo_audible()) {
        if (!s_active) { s_active = true; s_end = false; }
        uint32_t w = s_w;
        if (RING_FRAMES - (w - s_r) < (uint32_t)frames) { s_lost += (uint32_t)frames; return; }   /* WLAN zu langsam */
        for (int i = 0; i < frames; i++) {
            uint32_t k = ((w + (uint32_t)i) % RING_FRAMES) * 2;
            s_ring[k] = lr[i * 2];
            s_ring[k + 1] = lr[i * 2 + 1];
        }
        __atomic_store_n(&s_w, w + (uint32_t)frames, __ATOMIC_RELEASE);
    } else if (s_active) {
        s_active = false;
        s_end = true;
    }
}
