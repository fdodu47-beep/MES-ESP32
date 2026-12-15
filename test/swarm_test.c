/*
 * PC-Test für MES-Swarm: Pakete, Zeitabgleich, Takterzeugung mit dem echten Sequencer, Leiterwahl, Notenverteilung.
 *
 *   gcc -O2 -Wall -Wextra -Werror -std=gnu11 -DSYNTH_HOST -Imain test/swarm_test.c main/swarm_proto.c \
 *       main/synth.c main/eng_*.c main/seq.c main/seq_factory.c main/presets_factory.c -lm -o swarm_test
 *   ./swarm_test
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "swarm_proto.h"
#include "seq.h"
#include "synth.h"

static int g_fail;
#define CHECK(c, ...) do { if (!(c)) { g_fail++; printf("FEHLER %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint32_t rng = 12345;
static int64_t jitter(int64_t max) { rng = rng * 1664525u + 1013904223u; return (int64_t)((rng >> 8) % (uint32_t)(2 * max + 1)) - max; }

/* ------------------------------------------------------------------ */
static void test_packets(void)
{
    /* Beispiel aus der Spezifikation */
    static const uint8_t ex[] = { 0x4D, 0x57, 0x01, 0x10, 0x00, 0x01, 0xD4, 0xC3, 0xB2, 0xA1, 0x2A, 0x00,
                                  0x40, 0x42, 0x0F, 0, 0, 0, 0, 0, 0x00, 0x00, 0xF0, 0x42, 0x60, 0, 0, 0, 0x01, 0x05, 0x00 };
    sw_msg_t m = { 0 };
    m.h.group = 0; m.h.flags = SW_F_LEADER; m.h.src = 0xA1B2C3D4; m.h.seq = 42; m.h.type = SW_BEAT;
    m.u.beat.t_us = 1000000; m.u.beat.bpm = 120.f; m.u.beat.tick = 96; m.u.beat.running = 1; m.u.beat.pattern = 5;
    uint8_t buf[SW_MAX_PACKET];
    int n = sw_encode(&m, buf, sizeof(buf));
    CHECK(n == (int)sizeof(ex) && !memcmp(buf, ex, sizeof(ex)), "BEAT-Beispiel der Spezifikation (Länge %d)", n);

    /* Hin und zurück für alle Typen */
    const uint8_t types[] = { SW_HELLO, SW_BYE, SW_BEAT, SW_TRANSPORT, SW_SYNC_REQ, SW_SYNC_RESP, SW_NOTE, SW_VOICEMAP,
                              SW_PARAM, SW_PRESET, SW_PATTERN, SW_PANIC, SW_PLAYED, SW_KEY };
    for (size_t k = 0; k < sizeof(types); k++) {
        sw_msg_t a = { 0 }, b;
        a.h.type = types[k]; a.h.group = 7; a.h.src = 0x12345678; a.h.seq = 999;
        a.u.hello.platform = 1; a.u.hello.fw[0] = 0; a.u.hello.fw[1] = 15; a.u.hello.role = 2; a.u.hello.prio = 100;
        strcpy(a.u.hello.name, "mes-\"ab\"");
        if (types[k] == SW_BEAT) { a.u.beat.bpm = 133.5f; a.u.beat.t_us = 0x0102030405060708ull; a.u.beat.tick = 7; }
        if (types[k] == SW_TRANSPORT) { a.u.transport.cmd = 1; a.u.transport.t_us = 5; a.u.transport.tick = 9; }
        if (types[k] == SW_SYNC_RESP) { a.u.sync_resp.target = 3; a.u.sync_resp.t1 = 1; a.u.sync_resp.t2 = 2; a.u.sync_resp.t3 = 3; }
        if (types[k] == SW_NOTE) { a.u.note.target = 0; a.u.note.status = 0x90; a.u.note.note = 60; a.u.note.vel = 100; }
        if (types[k] == SW_VOICEMAP) { a.u.voicemap.mode = 1; a.u.voicemap.count = 2; a.u.voicemap.m[1].id = 77; a.u.voicemap.m[1].hi = 127; }
        if (types[k] == SW_PARAM) { a.u.param.param = 12; a.u.param.value = 0.25f; }
        if (types[k] == SW_PRESET) { a.u.preset.bank = 3; a.u.preset.slot = 9; }
        if (types[k] == SW_PATTERN) { a.u.pattern.index = 300; }
        if (types[k] == SW_PLAYED) { a.u.played.note = 61; a.u.played.vel = 90; a.u.played.gen = 2; }
        if (types[k] == SW_KEY) { a.u.key.root = 9; a.u.key.scale = SW_SCALE_DORIAN; }
        n = sw_encode(&a, buf, sizeof(buf));
        CHECK(n >= SW_HDR_LEN && n <= SW_MAX_PACKET, "Typ %02X: Länge %d", types[k], n);
        CHECK(sw_decode(buf, n, &b), "Typ %02X lässt sich nicht lesen", types[k]);
        CHECK(b.h.type == a.h.type && b.h.group == 7 && b.h.src == 0x12345678 && b.h.seq == 999, "Typ %02X: Kopf", types[k]);
        if (types[k] == SW_HELLO) CHECK(!strcmp(b.u.hello.name, "mes-'ab'") && b.u.hello.fw[1] == 15, "HELLO: Name/Version");
        if (types[k] == SW_BEAT) CHECK(b.u.beat.bpm == 133.5f && b.u.beat.t_us == a.u.beat.t_us && b.u.beat.tick == 7, "BEAT");
        if (types[k] == SW_VOICEMAP) CHECK(b.u.voicemap.count == 2 && b.u.voicemap.m[1].id == 77 && b.u.voicemap.m[1].hi == 127, "VOICEMAP");
        if (types[k] == SW_PARAM) CHECK(b.u.param.param == 12 && b.u.param.value == 0.25f, "PARAM");
        if (types[k] == SW_PATTERN) CHECK(b.u.pattern.index == 300, "PATTERN");
        if (types[k] == SW_PLAYED) CHECK(b.u.played.note == 61 && b.u.played.vel == 90 && b.u.played.gen == 2, "PLAYED");
        if (types[k] == SW_KEY) CHECK(b.u.key.root == 9 && b.u.key.scale == SW_SCALE_DORIAN, "KEY");
        /* abgeschnittene Pakete werden verworfen */
        if (n > SW_HDR_LEN) CHECK(!sw_decode(buf, n - 1, &b), "Typ %02X: abgeschnitten angenommen", types[k]);
    }
    /* falsche Kennung, Version, unbekannter Typ */
    m.h.type = SW_PANIC;
    n = sw_encode(&m, buf, sizeof(buf));
    sw_msg_t x;
    buf[0] = 0; CHECK(!sw_decode(buf, n, &x), "falsche Kennung angenommen"); buf[0] = 0x4D;
    buf[2] = 2; CHECK(!sw_decode(buf, n, &x), "falsche Version angenommen"); buf[2] = 1;
    buf[3] = 0x55; CHECK(!sw_decode(buf, n, &x), "unbekannter Typ angenommen");

    sw_dedup_t d = { 0 };
    CHECK(sw_dedup_check(&d, 5, 1) && !sw_dedup_check(&d, 5, 1) && sw_dedup_check(&d, 6, 1), "Doppel-Erkennung");
}

/* ------------------------------------------------------------------ */
static void test_sync(void)
{
    sw_sync_t s; sw_sync_reset(&s);
    const int64_t off = 123456789;                 /* Leiterzeit − eigene Zeit */
    int64_t best_err = 0;
    for (int i = 0; i < 8; i++) {
        int64_t t1 = 1000000 + i * 250000;
        int64_t up = 1500 + (i == 3 ? 0 : 1500 + jitter(1000)), down = 1500 + (i == 3 ? 0 : 1500 + jitter(1000));
        int64_t t2 = t1 + up + off, t3 = t2 + 200, t4 = t3 - off + down;
        sw_sync_add(&s, t1, t2, t3, t4);
    }
    int64_t o, rtt;
    CHECK(sw_sync_offset(&s, &o, &rtt), "kein Versatz");
    best_err = o - off;
    CHECK(llabs(best_err) <= 100, "Versatz-Fehler %lld µs", (long long)best_err);
    CHECK(rtt == 3000, "kürzeste Laufzeit %lld", (long long)rtt);
}

/* ------------------------------------------------------------------ */
/* Folger mit dem echten Sequencer: Leiter läuft mit 120 BPM, BEAT auf jedem Viertel mit etwas Laufzeit,
 * der Folger hat eine andere Uhr (Versatz) und einen um 1 ms ungenauen Zeitabgleich. Die Schrittwechsel
 * des Folgers müssen nahe an den Schrittzeiten des Leiters liegen. */
static void test_follow(void)
{
    const float bpm = 120.f;
    const double tpus = bpm * SW_PPQN / 60e6;
    const int64_t off = 5000000000LL;              /* Leiterzeit = eigene Zeit + off */
    const int64_t off_est = off + 1700;             /* Abgleich liegt 1,7 ms daneben */
    int64_t start_l = off + 2000000;                /* Leiter startet bei eigener Zeit 2 s */

    seq_init();
    seq_set_length(16);
    for (int s = 0; s < 16; s++) seq_set_cell(s, s % 5, true);
    seq_follow(true, bpm);

    sw_clock_t c; sw_clock_reset(&c);
    sw_gen_t g; sw_gen_reset(&g);
    int last_step = -2, changes = 0;
    double max_err = 0;
    int64_t next_beat_l = start_l;
    bool started = false;
    for (int64_t now = 1000000; now < 12000000; now += 1000) {   /* Blöcke zu 1 ms */
        int64_t now_l = now + off;
        if (!started && now_l >= start_l) {
            sw_transport_t t = { SW_TR_START, (uint64_t)start_l, 0 };
            sw_clock_transport(&c, &t, bpm, off_est);
            started = true;
        }
        if (started && now_l >= next_beat_l + 3000) {           /* BEAT kommt 3 ms später an */
            sw_beat_t b = { (uint64_t)next_beat_l, bpm, (uint32_t)llround((next_beat_l - start_l) * tpus), 1, 0 };
            sw_clock_beat(&c, &b, off_est);
            next_beat_l += 500000;
        }
        /* Neustart mitten im Lauf (zweiter Start bei 7 s) */
        if (now == 7000000) {
            sw_transport_t t = { SW_TR_START, (uint64_t)(now_l), 0 };
            sw_clock_transport(&c, &t, bpm, off_est);
            start_l = next_beat_l = now_l;
        }
        sw_gen_out_t o;
        sw_gen_step(&g, &c, now, &o);
        if (o.stop) seq_midi_realtime(0xFC);
        if (o.locate) seq_locate(o.locate_tick);
        for (int i = 0; i < o.ticks; i++) seq_midi_realtime(0xF8);
        seq_process(48);
        int st = seq_current_step();
        if (st != last_step && st >= 0 && last_step != -2) {
            /* erwartete Zeit dieses Schrittwechsels beim Leiter (in eigener Zeit) */
            int64_t base = now >= 7000000 ? 7000000 : start_l - off;
            double k = round((double)(now - base) / 125000.0);          /* 1/16 bei 120 BPM = 125 ms */
            double expect = base + k * 125000.0;
            double err = fabs((double)now - expect);
            if (err > max_err) max_err = err;
            if (getenv("SWDBG")) printf("t=%lld step %d err %.0f\n", (long long)now, st, (double)now - expect);
            changes++;
        }
        last_step = st;
    }
    printf("Folger: %d Schrittwechsel, größte Abweichung %.2f ms\n", changes, max_err / 1000.0);
    CHECK(changes > 70, "zu wenige Schrittwechsel (%d)", changes);
    CHECK(max_err <= 2000, "Abweichung %.2f ms zu groß", max_err / 1000.0);
    CHECK(fabs(seq_tempo() - bpm) < 2.f, "Tempo des Folgers %.2f", seq_tempo());

    /* Stopp */
    sw_transport_t t = { SW_TR_STOP, 0, 0 };
    sw_clock_transport(&c, &t, bpm, off_est);
    sw_gen_out_t o;
    sw_gen_step(&g, &c, 13000000, &o);
    CHECK(o.stop, "Stopp nicht weitergegeben");
    seq_midi_realtime(0xFC);
    seq_process(48);
    CHECK(!seq_is_playing(), "Sequencer läuft nach Stopp weiter");
    seq_follow(false, 0.f);
}

/* Einstieg in einen laufenden Schwarm: der Folger muss beim richtigen Schritt einsetzen */
static void test_join(void)
{
    seq_init();
    seq_set_length(16);
    seq_follow(true, 120.f);
    seq_locate(6 * 5 + 2);                  /* mitten in Schritt 5 */
    seq_process(48);
    for (int i = 0; i < 4; i++) { seq_midi_realtime(0xF8); seq_process(48); }   /* Ticks 32..35 */
    CHECK(seq_current_step() == 5, "vor dem nächsten Schritt: %d", seq_current_step());
    seq_midi_realtime(0xF8); seq_process(48);                                   /* Tick 36 = Schritt 6 */
    CHECK(seq_current_step() == 6, "Einstieg: Schritt %d statt 6", seq_current_step());
    seq_midi_realtime(0xFC); seq_process(48);
    seq_follow(false, 0.f);
}

/* Leiter ohne externen Takt: Position läuft mit dem Tempo */
static void test_leader_pos(void)
{
    seq_init();
    seq_set_bpm(120.f);
    seq_play(true);
    for (int i = 0; i < 2000; i++) seq_process(48);                 /* 2 s */
    double p = seq_position_ticks();
    CHECK(fabs(p - 96.0) < 0.2, "Position nach 2 s bei 120 BPM: %.2f statt 96", p);
    seq_play(false);
    seq_process(48);
}

/* ------------------------------------------------------------------ */
static void test_elect(void)
{
    sw_member_t m[4] = { 0 };
    m[0].id = 50; m[0].hello.role = SW_ROLE_AUTO; m[0].hello.prio = 100;
    m[1].id = 40; m[1].hello.role = SW_ROLE_AUTO; m[1].hello.prio = 100;
    m[2].id = 30; m[2].hello.role = SW_ROLE_FOLLOWER; m[2].hello.prio = 200;
    CHECK(sw_elect(m, 3) == 40, "Auto: kleinere ID");
    m[0].hello.prio = 101;
    CHECK(sw_elect(m, 3) == 50, "Auto: höhere Priorität");
    m[3].id = 99; m[3].hello.role = SW_ROLE_LEADER; m[3].hello.prio = 0;
    CHECK(sw_elect(m, 4) == 99, "fester Leiter vor Auto");
    CHECK(sw_elect(&m[2], 1) == 0, "nur Folger: kein Leiter");
}

static void test_alloc(void)
{
    sw_alloc_t a;
    uint32_t ids[3] = { 30, 10, 20 };
    sw_alloc_init(&a, SW_MAP_ROUND);
    sw_alloc_members(&a, ids, 3);
    uint32_t t1 = sw_alloc_note_on(&a, 60), t2 = sw_alloc_note_on(&a, 64), t3 = sw_alloc_note_on(&a, 67);
    CHECK(t1 != t2 && t2 != t3 && t1 != t3, "reihum: drei Noten auf drei Geräte (%u %u %u)", t1, t2, t3);
    CHECK(sw_alloc_note_off(&a, 64) == t2, "Note-Off geht an dasselbe Gerät");
    CHECK(sw_alloc_note_on(&a, 70) == t2, "freies Gerät bekommt die nächste Note");
    CHECK(sw_alloc_note_on(&a, 60) == t1, "wiederholte Note bleibt beim Gerät");
    CHECK(sw_alloc_note_off(&a, 99) == 0, "unbekanntes Note-Off an alle");

    sw_alloc_init(&a, SW_MAP_SPLIT);
    sw_alloc_members(&a, ids, 3);
    CHECK(sw_alloc_note_on(&a, 20) == 10 && sw_alloc_note_on(&a, 66) == 20 && sw_alloc_note_on(&a, 120) == 30, "Split nach Tonlage");

    sw_alloc_init(&a, SW_MAP_LAYER);
    sw_alloc_members(&a, ids, 3);
    CHECK(sw_alloc_note_on(&a, 60) == 0 && sw_alloc_note_off(&a, 60) == 0, "Layer: an alle");
}

/* Schwarm-Musik: Skalen und Antworten */
static bool in_scale(int note, int root, int scale)
{
    static const int8_t sc[SW_NUM_SCALES][13] = { {0,2,4,5,7,9,11,-1}, {0,2,3,5,7,8,10,-1}, {0,2,3,5,7,9,10,-1},
        {0,2,4,7,9,-1}, {0,3,5,7,10,-1}, {0,1,2,3,4,5,6,7,8,9,10,11,-1} };
    int pc = ((note - root) % 12 + 12) % 12;
    for (int i = 0; sc[scale][i] >= 0; i++) if (sc[scale][i] == pc) return true;
    return false;
}

static void key_of(const int *notes, int n, uint8_t *r, uint8_t *sc)
{
    float h[12] = { 0 };
    for (int k = 0; k < 4; k++) for (int i = 0; i < n; i++) h[notes[i] % 12] += (i % 4 == 0) ? 1.5f : 1.f;
    sw_key_detect(h, r, sc);
}

static void test_key(void)
{
    uint8_t r, sc;
    /* Berlin Arp (Grundton F2 = 41): A E A C / F C F A */
    static const int berlin[] = { 45, 52, 57, 60, 45, 52, 57, 60, 41, 48, 53, 57, 41, 48, 53, 57 };
    key_of(berlin, 16, &r, &sc);
    CHECK((r == 9 && sc == SW_SCALE_MINOR) || (r == 0 && sc == SW_SCALE_MAJOR) || (r == 5 && sc == SW_SCALE_MAJOR),
          "Berlin Arp: a-Moll, C-Dur oder F-Dur erwartet, nicht %u/%u", r, sc);
    static const int cmaj[] = { 60, 62, 64, 65, 67, 69, 71, 72, 67, 64, 60 };
    key_of(cmaj, 11, &r, &sc);
    CHECK(r == 0 && sc == SW_SCALE_MAJOR, "C-Dur-Tonleiter: %u/%u", r, sc);
    static const int amin[] = { 57, 60, 64, 57, 59, 60, 62, 64, 65, 64, 62, 60, 59, 57, 56, 57 };
    key_of(amin, 16, &r, &sc);
    CHECK(r == 9 && sc == SW_SCALE_MINOR, "a-Moll-Melodie: %u/%u", r, sc);
    static const int acid[] = { 36, 36, 48, 36, 39, 39, 36, 46, 36, 48, 36, 41, 43, 36, 51 };
    key_of(acid, 15, &r, &sc);
    CHECK(r == 0 && sc == SW_SCALE_MINOR, "Acid Line: c-Moll erwartet, nicht %u/%u", r, sc);
}

static void test_respond(void)
{
    CHECK(sw_scale_snap(61, 0, SW_SCALE_MAJOR) == 60 || sw_scale_snap(61, 0, SW_SCALE_MAJOR) == 62, "Snap C#");
    CHECK(sw_scale_snap(64, 0, SW_SCALE_MAJOR) == 64, "Snap E bleibt");
    CHECK(sw_scale_step(60, 2, 0, SW_SCALE_MAJOR) == 64, "C + Terz = E");
    CHECK(sw_scale_step(60, 4, 0, SW_SCALE_MAJOR) == 67, "C + Quinte = G");
    CHECK(sw_scale_step(60, 7, 0, SW_SCALE_MAJOR) == 72, "C + Oktave");
    CHECK(sw_scale_step(60, -2, 0, SW_SCALE_MAJOR) == 57, "C - Terz = A");
    CHECK(sw_scale_step(57, 2, 9, SW_SCALE_MINOR) == 60, "a-Moll: A + Terz = C");
    CHECK(sw_scale_step(5, -9, 0, SW_SCALE_MAJOR) <= 127, "unten bleibt im Bereich");

    sw_resp_cfg_t c = { SW_CHAR_HARMONY, 100, 4, 2, 0, 9, SW_SCALE_MINOR };
    sw_answer_t a;
    int total = 0;
    for (int ch = 0; ch < SW_NUM_CHARS; ch++) {
        c.character = (uint8_t)ch;
        for (uint32_t r = 1; r < 200; r++) {
            int note = 36 + (int)(r * 7 % 60);
            if (!sw_respond(&c, (uint8_t)note, 100, 0, r * 2654435761u, &a)) { CHECK(0, "Charakter %d antwortet nicht", ch); continue; }
            total++;
            CHECK(a.n >= 1 && a.n <= SW_ANSWER_MAX && a.gen == 1, "Charakter %d: Antwort", ch);
            for (int i = 0; i < a.n; i++) {
                CHECK(in_scale(a.note[i], 9, SW_SCALE_MINOR), "Charakter %d: Note %d nicht in a-Moll", ch, a.note[i]);
                CHECK(a.at[i] >= 4 && a.at[i] <= 4 + 4, "Charakter %d: Einsatz %d", ch, a.at[i]);
                CHECK(a.vel[i] >= 1 && a.vel[i] <= 127, "Velocity");
                CHECK(abs(a.note[i] - note) <= 14, "Charakter %d: Sprung von %d nach %d zu groß", ch, note, a.note[i]);
            }
        }
    }
    CHECK(total == SW_NUM_CHARS * 199, "Antworten: %d", total);
    /* Ketten enden: Generation 2 bei Tiefe 2 antwortet nicht mehr */
    CHECK(!sw_respond(&c, 60, 100, 2, 7, &a), "Kette endet nicht");
    CHECK(sw_respond(&c, 60, 100, 1, 7, &a) && a.gen == 2 && a.vel[0] < 100, "zweite Generation leiser");
    /* Wahrscheinlichkeit */
    c.prob = 0;
    CHECK(!sw_respond(&c, 60, 100, 0, 7, &a), "Wahrscheinlichkeit 0 antwortet");
    c.prob = 50; int yes = 0;
    for (uint32_t r = 1; r < 2001; r++) yes += sw_respond(&c, 60, 100, 0, r * 2654435761u, &a);
    CHECK(yes > 850 && yes < 1150, "Wahrscheinlichkeit 50 %%: %d von 2000", yes);
}

int main(void)
{
    synth_init();
    test_packets();
    test_sync();
    test_elect();
    test_alloc();
    test_respond();
    test_key();
    test_leader_pos();
    test_join();
    test_follow();
    if (g_fail) { printf("%d Fehler\n", g_fail); return 1; }
    printf("MES-Swarm: alle Tests bestanden\n");
    return 0;
}
