/*
 * PC-Test für die MIDI-Buchsen: Bytes zu Nachrichten, Thru, Noten an den Ausgang, zwei Taktquellen.
 *
 *   gcc -O2 -Wall -Wextra -Werror -std=gnu11 -DSYNTH_HOST -Imain test/midi_test.c main/midi_din.c -o midi_test
 *   ./midi_test
 */
#include <stdio.h>
#include <string.h>
#include "midi_din.h"

static int g_fail;
#define CHECK(c, name) do { if (!(c)) { g_fail++; printf("FEHLER %s:%d: %s\n", __FILE__, __LINE__, name); } } while (0)

static uint8_t in[8192], out[65536], got[8192];
static int in_n, in_r, out_n, got_n, fifo_free;

bool din_hw_init(void) { return true; }
int din_hw_read(uint8_t *b, int cap)
{
    int n = in_n - in_r < cap ? in_n - in_r : cap;
    memcpy(b, in + in_r, (size_t)n); in_r += n;
    return n;
}
int din_hw_write(const uint8_t *b, int n)
{
    if (n > fifo_free) n = fifo_free;
    memcpy(out + out_n, b, (size_t)n); out_n += n; fifo_free -= n;
    return n;
}
static void on_msg(uint8_t s, uint8_t a, uint8_t b) { got[got_n++] = s; got[got_n++] = a; got[got_n++] = b; }

static void feed(const uint8_t *b, int n) { memcpy(in + in_n, b, (size_t)n); in_n += n; }
static void polls(int ms) { while (ms--) { fifo_free = 128; midi_din_poll(); } }
static void reset(void) { in_n = in_r = out_n = got_n = 0; }
#define FEED(...) do { const uint8_t t_[] = { __VA_ARGS__ }; feed(t_, sizeof(t_)); } while (0)
#define IS(buf, n, name, ...) do { const uint8_t t_[] = { __VA_ARGS__ }; \
    CHECK((n) == (int)sizeof(t_) && !memcmp(buf, t_, sizeof(t_)), name); } while (0)

int main(void)
{
    midi_din_note(MIDI_DIN_SEQ, 0x90, 60, 100, true);      /* vor dem Einrichten: nichts */
    midi_din_init(on_msg);
    polls(1);
    CHECK(out_n == 0, "vor init gesendet");

    /* Eingang */
    FEED(60, 1, 0x91, 60, 100, 64, 101, 0x91, 60, 0);
    polls(1); IS(got, got_n, "Running Status", 0x91, 60, 100, 0x91, 64, 101, 0x91, 60, 0); reset();
    FEED(0x90, 0xF8, 60, 0xFE, 100, 0xF8);
    polls(1); IS(got, got_n, "Echtzeit in Nachricht", 0xF8, 0, 0, 0xFE, 0, 0, 0x90, 60, 100, 0xF8, 0, 0); reset();
    FEED(0xC2, 5, 6, 0xD0, 7, 0xE0, 1, 2);
    polls(1); IS(got, got_n, "2-Byte-Nachrichten", 0xC2, 5, 0, 0xC2, 6, 0, 0xD0, 7, 0, 0xE0, 1, 2); reset();
    FEED(0x90, 0xF0, 1, 2, 0xF8, 3, 0xF7, 4, 5, 0xF2, 1, 2, 3, 4, 0x80, 60, 0);
    polls(1); IS(got, got_n, "SysEx und System Common", 0xF8, 0, 0, 0x80, 60, 0); reset();
    FEED(0x90, 60); polls(3); CHECK(got_n == 0, "halbe Nachricht"); FEED(99);
    polls(1); IS(got, got_n, "Nachricht über zwei Abfragen", 0x90, 60, 99); CHECK(out_n == 0, "Thru aus"); reset();

    /* Thru */
    midi_din_set_thru(true);
    FEED(0xB3, 74, 10, 74, 11, 0xF8, 0xC1, 9, 0xF0, 1, 0xF7, 0xF2, 1, 2);
    polls(1); IS(out, out_n, "Thru", 0xB3, 74, 10, 0xB3, 74, 11, 0xF8, 0xC1, 9, 0xF2, 1, 2); reset();
    midi_din_set_thru(false);
    polls(2); CHECK(out_n == 96 && out[0] == 0xB0 && out[4] == 123 && out[93] == 0xBF && out[94] == 123, "Thru aus lässt Noten los"); reset();

    /* Noten an den Ausgang */
    midi_din_note(MIDI_DIN_SEQ, 0x90, 60, 100, false);
    midi_din_note(MIDI_DIN_SEQ, 0x80, 60, 0, true);
    polls(1); CHECK(out_n == 0, "ausgeschaltet"); 
    midi_din_note(MIDI_DIN_SEQ, 0x90, 60, 100, true);
    midi_din_note(MIDI_DIN_ARP, 0x80, 60, 0, true);        /* andere Quelle: gehört nicht dazu */
    midi_din_note(MIDI_DIN_SEQ, 0x80, 60, 0, false);       /* inzwischen ausgeschaltet: trotzdem loslassen */
    midi_din_note(MIDI_DIN_SEQ, 0x80, 60, 0, false);
    polls(1); IS(out, out_n, "Note-Off nach dem Ausschalten", 0x90, 60, 100, 0x80, 60, 0); reset();

    /* Überlast: Leitung schafft 3 Bytes je ms, trotzdem bleibt nichts hängen */
    int on[128] = { 0 };
    for (int t = 0; t < 400; t++) {
        for (int k = 0; k < 8; k++) midi_din_note(MIDI_DIN_SEQ, t & 1 ? 0x80 : 0x90, (uint8_t)(40 + k), t & 1 ? 0 : 90, true);
        fifo_free = 3; midi_din_poll();
    }
    for (int k = 0; k < 8; k++) midi_din_note(MIDI_DIN_SEQ, 0x80, (uint8_t)(40 + k), 0, true);
    for (int t = 0; t < 2000; t++) { fifo_free = 3; midi_din_poll(); }
    CHECK(out_n % 3 == 0 && out_n > 900, "Überlast: ganze Nachrichten");
    for (int i = 0; i + 2 < out_n; i += 3) on[out[i + 1] & 127] = (out[i] & 0xF0) == 0x90;
    for (int i = 0; i < 128; i++) CHECK(!on[i], "Überlast: hängende Note");
    reset();

    /* Zwei Taktquellen */
    uint32_t t = 10000;
    CHECK(midi_clock_accept(MIDI_SRC_DIN, 0xFA, t), "Start ohne Takt");
    CHECK(midi_clock_accept(MIDI_SRC_USB, 0xF8, t), "USB-Takt");
    CHECK(!midi_clock_accept(MIDI_SRC_DIN, 0xF8, t + 10), "zweiter Takt ignoriert");
    CHECK(!midi_clock_accept(MIDI_SRC_DIN, 0xFC, t + 20), "Stop der zweiten Quelle ignoriert");
    CHECK(midi_clock_accept(MIDI_SRC_USB, 0xFC, t + 20), "Stop der Taktquelle");
    CHECK(midi_clock_accept(MIDI_SRC_DIN, 0xF8, t + 600), "Übernahme nach 0,5 s Pause");
    CHECK(!midi_clock_accept(MIDI_SRC_USB, 0xF8, t + 610), "USB wartet jetzt");

    uint32_t rx, tx;
    midi_din_stats(&rx, &tx);
    CHECK(rx > 0 && tx > 0, "Zähler");
    if (g_fail) printf("%d Fehler\n", g_fail);
    else printf("MIDI-Buchsen: alle Prüfungen bestanden\n");
    return g_fail != 0;
}
