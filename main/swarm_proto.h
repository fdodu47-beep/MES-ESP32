/*
 * MES-Swarm: plattformunabhängiger Teil des Protokolls (siehe docs/specs/swarm-protocol.de.md)
 *
 * Pakete kodieren und dekodieren, Zeitabgleich (wie NTP), Taktmodell und Takterzeugung für Folger,
 * Leiterwahl und Notenverteilung. Ohne ESP-IDF, damit es auf dem PC getestet werden kann
 * (test/swarm_test.c). Funk, Task und Einstellungen stehen in swarm.c.
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SW_VERSION      1
#define SW_HDR_LEN      12
#define SW_MAX_PACKET   250              /* ESP-NOW v1 */
#define SW_MAX_PAYLOAD  (SW_MAX_PACKET - SW_HDR_LEN)
#define SW_MAX_MEMBERS  8
#define SW_NAME_LEN     16
#define SW_PPQN         24               /* Ticks pro Viertel, wie MIDI-Clock */
#define SW_MAX_GEN      3                /* Schwarm-Musik: höchstens so viele Antworten auf Antworten */

enum {
    SW_HELLO = 0x01, SW_BYE = 0x02,
    SW_BEAT = 0x10, SW_TRANSPORT = 0x11, SW_SYNC_REQ = 0x12, SW_SYNC_RESP = 0x13,
    SW_NOTE = 0x20, SW_VOICEMAP = 0x21, SW_PLAYED = 0x22, SW_KEY = 0x23,
    SW_PARAM = 0x30, SW_PRESET = 0x31, SW_PATTERN = 0x32,
    SW_PANIC = 0x7F,
};

#define SW_F_LEADER  0x01
#define SW_F_REPEAT  0x02

enum { SW_ROLE_FOLLOWER = 0, SW_ROLE_LEADER = 1, SW_ROLE_AUTO = 2 };
enum { SW_PLATFORM_MINI = 0, SW_PLATFORM_PRO = 1, SW_PLATFORM_VCV = 2 };
enum { SW_TR_STOP = 0, SW_TR_START = 1, SW_TR_CONTINUE = 2, SW_TR_LOCATE = 3 };
enum { SW_MAP_OFF = 0, SW_MAP_ROUND = 1, SW_MAP_LAYER = 2, SW_MAP_SPLIT = 3 };

typedef struct {
    uint8_t  type, group, flags;
    uint32_t src;
    uint16_t seq;
} sw_hdr_t;

typedef struct {
    uint8_t platform, fw[3], role, prio, free_voices, engine;
    char    name[SW_NAME_LEN + 1];
} sw_hello_t;

typedef struct { uint64_t t_us; float bpm; uint32_t tick; uint8_t running; uint16_t pattern; } sw_beat_t;
typedef struct { uint8_t cmd; uint64_t t_us; uint32_t tick; } sw_transport_t;
typedef struct { uint64_t t1; } sw_sync_req_t;
typedef struct { uint32_t target; uint64_t t1, t2, t3; } sw_sync_resp_t;
typedef struct { uint32_t target; uint8_t status, note, vel; } sw_note_t;
typedef struct { uint32_t id; uint8_t voices, lo, hi; } sw_map_entry_t;
typedef struct { uint8_t mode, count; sw_map_entry_t m[SW_MAX_MEMBERS]; } sw_voicemap_t;
typedef struct { uint8_t note, vel, gen; } sw_played_t;          /* Schwarm-Musik: hier gespielte Note */
typedef struct { uint8_t root, scale; } sw_key_t;                 /* gemeinsame Tonart und Skala */
typedef struct { uint32_t target; uint16_t param; float value; } sw_param_t;
typedef struct { uint32_t target; uint8_t engine, bank, slot; } sw_preset_t;
typedef struct { uint32_t target; uint16_t index; } sw_pattern_t;

typedef struct {
    sw_hdr_t h;
    union {
        sw_hello_t     hello;
        sw_beat_t      beat;
        sw_transport_t transport;
        sw_sync_req_t  sync_req;
        sw_sync_resp_t sync_resp;
        sw_note_t      note;
        sw_voicemap_t  voicemap;
        sw_played_t    played;
        sw_key_t       key;
        sw_param_t     param;
        sw_preset_t    preset;
        sw_pattern_t   pattern;
    } u;
} sw_msg_t;

/* Paket schreiben: Länge in Byte oder -1 (unbekannter Typ, Puffer zu klein) */
int  sw_encode(const sw_msg_t *m, uint8_t *out, int cap);
/* Paket lesen: false bei falscher Kennung, Version, Länge oder unbekanntem Typ */
bool sw_decode(const uint8_t *in, int len, sw_msg_t *m);

/* ---------- Doppelte Pakete erkennen ---------- */
typedef struct { uint32_t src[32]; uint16_t seq[32]; int pos; } sw_dedup_t;
/* true, wenn (src, seq) neu ist (und merkt es sich) */
bool sw_dedup_check(sw_dedup_t *d, uint32_t src, uint16_t seq);

/* ---------- Zeitabgleich (Versatz Leiterzeit − eigene Zeit) ---------- */
#define SW_SYNC_N 8
typedef struct { int64_t off[SW_SYNC_N], rtt[SW_SYNC_N]; int n, pos; } sw_sync_t;
void sw_sync_reset(sw_sync_t *s);
void sw_sync_add(sw_sync_t *s, int64_t t1, int64_t t2, int64_t t3, int64_t t4);
/* Versatz der Messung mit der kürzesten Laufzeit; false, solange keine Messung vorliegt */
bool sw_sync_offset(const sw_sync_t *s, int64_t *offset, int64_t *rtt);

/* ---------- Taktmodell eines Folgers ----------
 * Aus BEAT/TRANSPORT: welcher Tick gehört zu welcher eigenen Zeit, und wie schnell laufen die Ticks.
 * gen zählt Starts und Sprünge, damit die Takterzeugung neu ansetzt. */
typedef struct {
    bool     valid, running;
    uint32_t tick_b;           /* Tick am Bezugspunkt */
    int64_t  t_b;              /* Bezugspunkt in eigener Zeit (µs) */
    double   ticks_per_us;
    float    bpm;
    uint32_t gen;
} sw_clock_t;

void   sw_clock_reset(sw_clock_t *c);
/* offset = Leiterzeit − eigene Zeit */
void   sw_clock_beat(sw_clock_t *c, const sw_beat_t *b, int64_t offset);
void   sw_clock_transport(sw_clock_t *c, const sw_transport_t *t, float bpm, int64_t offset);
/* Position in Ticks zur eigenen Zeit now (kann negativ sein, wenn der Start in der Zukunft liegt) */
double sw_clock_pos(const sw_clock_t *c, int64_t now);

/* ---------- Takterzeugung beim Folger (läuft im Audio-Task, einmal je Block) ---------- */
#define SW_GEN_MAX_PER_BLOCK 3       /* höchstens so viele Ticks je Block nachholen */
#define SW_GEN_RELOCATE      24      /* ab einem Viertel Abweichung springen */
typedef struct { bool playing; int64_t next; uint32_t gen; } sw_gen_t;
typedef struct {
    int      ticks;        /* so viele Clock-Ticks an den Sequencer geben */
    bool     stop;         /* Sequencer anhalten */
    bool     locate;       /* vor den Ticks: Sequencer auf locate_tick setzen und starten */
    uint32_t locate_tick;
} sw_gen_out_t;
void sw_gen_reset(sw_gen_t *g);
void sw_gen_step(sw_gen_t *g, const sw_clock_t *c, int64_t now, sw_gen_out_t *out);

/* ---------- Mitglieder und Leiterwahl ---------- */
typedef struct {
    uint32_t   id;
    int64_t    last_seen;      /* eigene Zeit in µs */
    sw_hello_t hello;
} sw_member_t;

/* Leiter unter den Mitgliedern (das eigene Gerät gehört dazu): feste Leiter vor Auto, dann höhere Priorität,
 * dann kleinere ID. Folger werden nie Leiter. 0 = keiner. */
uint32_t sw_elect(const sw_member_t *m, int n);

/* ---------- Notenverteilung beim Leiter ---------- */
typedef struct {
    uint8_t  mode;
    int      n;
    uint32_t id[SW_MAX_MEMBERS];      /* nach ID sortiert, das eigene Gerät eingeschlossen */
    uint8_t  active[SW_MAX_MEMBERS];  /* zugeteilte, noch klingende Noten */
    uint8_t  lo[SW_MAX_MEMBERS], hi[SW_MAX_MEMBERS];
    uint32_t owner[128];              /* wer die Note gerade spielt (0 = niemand, bei Layer: alle) */
    int      rr;
} sw_alloc_t;

void sw_alloc_init(sw_alloc_t *a, uint8_t mode);
/* Mitgliederliste übernehmen (Noten von Mitgliedern, die fehlen, bleiben bis zum Note-Off zugeordnet) */
void sw_alloc_members(sw_alloc_t *a, const uint32_t *ids, int n);
/* Ziel einer neuen Note: ID eines Mitglieds, 0 = alle (Layer) */
uint32_t sw_alloc_note_on(sw_alloc_t *a, uint8_t note);
/* Ziel des Note-Offs: dasselbe Gerät wie beim Note-On; 0 = alle */
uint32_t sw_alloc_note_off(sw_alloc_t *a, uint8_t note);

/* ---------- Schwarm-Musik: auf gehörte Noten antworten ---------- */
enum { SW_CHAR_ECHO = 0, SW_CHAR_HARMONY = 1, SW_CHAR_COUNTER = 2, SW_CHAR_RHYTHM = 3, SW_NUM_CHARS };
enum { SW_SCALE_MAJOR = 0, SW_SCALE_MINOR, SW_SCALE_DORIAN, SW_SCALE_PENTA_MAJOR, SW_SCALE_PENTA_MINOR,
       SW_SCALE_CHROMATIC, SW_NUM_SCALES };

typedef struct {
    uint8_t character;   /* SW_CHAR_* */
    uint8_t prob;        /* Antwortwahrscheinlichkeit in % */
    uint8_t delay;       /* Verzögerung in Sechzehnteln, 1..16 */
    uint8_t depth;       /* auf Antworten bis zu dieser Generation antworten, 1..SW_MAX_GEN */
    int8_t  octave;      /* Lage der Antwort, -2..+2 */
    uint8_t root, scale; /* Tonart (0 = C) und Skala */
} sw_resp_cfg_t;

#define SW_ANSWER_MAX 3
typedef struct {
    int     n;                       /* Anzahl Noten der Antwort (0 = keine) */
    uint8_t note[SW_ANSWER_MAX], vel[SW_ANSWER_MAX];
    uint8_t at[SW_ANSWER_MAX];       /* Einsatz in Sechzehnteln nach der gehörten Note */
    uint8_t len;                     /* Länge je Note in Zweiunddreißigsteln */
    uint8_t gen;                     /* Generation der Antwort (gehört + 1) */
} sw_answer_t;

/* Note auf die nächste Stufe der Skala ziehen */
uint8_t sw_scale_snap(uint8_t note, uint8_t root, uint8_t scale);
/* Note um deg Stufen der Skala verschieben (deg darf negativ sein) */
uint8_t sw_scale_step(uint8_t note, int deg, uint8_t root, uint8_t scale);
/* Antwort auf eine gehörte Note; rnd = Zufallszahl. false = keine Antwort (Zufall, Generation, Grenzen). */
bool sw_respond(const sw_resp_cfg_t *c, uint8_t note, uint8_t vel, uint8_t gen, uint32_t rnd, sw_answer_t *out);
/* Tonart aus einem Tonklassen-Histogramm schätzen (Krumhansl-Profile, Dur und Moll).
 * hist[0..11] = Gewicht je Tonklasse (C = 0). Gibt die Güte zurück (Korrelation -1..1, < 0.3 = unsicher). */
float sw_key_detect(const float hist[12], uint8_t *root, uint8_t *scale);

#ifdef __cplusplus
}
#endif
