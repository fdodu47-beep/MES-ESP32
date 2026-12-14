/*
 * Step-Sequencer (plattformunabhängig)
 *
 * Bis zu 32 Schritte, je Schritt beliebig viele von 25 Tönen (2 Oktaven ab
 * Grundton), also auch Akkorde. Pro Schritt: Accent (lauter), Tie (Ton hält in
 * den nächsten Schritt), Velocity, Wahrscheinlichkeit und Ratchets (der Schritt
 * wird 2-4-mal angeschlagen). Pattern-Ketten: nach n Durchläufen folgt ein
 * anderes Pattern. Tempo intern (BPM, Swing) oder per MIDI-Clock aus der DAW.
 *
 * Thread-Modell: seq_process() läuft im Audio-Task direkt vor synth_render().
 * Alle anderen Funktionen dürfen aus beliebigen Tasks aufgerufen werden.
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SEQ_STEPS     32
#define SEQ_ROWS      25
#define SEQ_NAME_LEN  20

#define SEQ_F_ACCENT  0x01
#define SEQ_F_TIE     0x02

typedef struct {
    uint32_t notes;   /* Bit n = Ton base_note + n */
    uint8_t  flags;   /* SEQ_F_* */
    uint8_t  vel;     /* 0 = Standard (92, mit Accent 127), sonst 1..127 */
    uint8_t  prob;    /* Wahrscheinlichkeit in %, 0 = immer (100 %) */
    uint8_t  ratchet; /* 0/1 = einfach, 2..4 = so oft im Schritt angeschlagen */
} seq_step_t;

typedef struct {
    uint32_t   magic;
    char       name[SEQ_NAME_LEN];
    float      bpm;        /* 40..240 */
    float      swing;      /* 0..0.5  (verzögert jeden 2. Schritt) */
    float      gate;       /* 0.05..1 (Tonlänge relativ zum Schritt) */
    uint8_t    length;     /* 1..32 Schritte */
    uint8_t    base_note;  /* MIDI-Note der untersten Zeile, 12..96 */
    int16_t    preset;     /* passendes Sound-Preset (Bank * 128 + Platz) oder -1 */
    int16_t    chain;      /* Kette: danach folgendes Pattern (globaler Index) oder -1 */
    uint8_t    repeats;    /* Durchläufe vor dem Wechsel zum nächsten Pattern (1..16) */
    uint8_t    _r;
    seq_step_t steps[SEQ_STEPS];
} seq_pattern_t;

/* 0x53455200: Aufbau ab 0.11.0 (32 Schritte, Velocity/Wahrscheinlichkeit/Ratchet, Kette) */
#define SEQ_MAGIC (0x53455200u | SEQ_STEPS)

void seq_init(void);

/* Audio-Task: vor jedem synth_render()-Block aufrufen */
void seq_process(int frames);

/* Transport */
void seq_play(bool on);
bool seq_is_playing(void);
int  seq_current_step(void);        /* -1 = gestoppt */
bool seq_external_clock(void);      /* true = folgt MIDI-Clock */

/* MES-Swarm: Folger bekommen den Takt als Clock-Ticks (24 pro Viertel, wie MIDI-Clock).
 * seq_follow(true) hält den Sequencer im externen Takt, auch wenn kurz keine Ticks kommen;
 * bpm ist der Startwert für die Tonlänge, bis die Ticks gemessen sind.
 * seq_locate(): Sequencer starten bzw. springen, sodass der nächste Tick die Nummer tick hat. */
void  seq_follow(bool on, float bpm);
bool  seq_following(void);
void  seq_locate(uint32_t tick);
/* Position seit dem Start in Ticks (24 pro Viertel), ohne Swing; zählt im Audio-Task */
double seq_position_ticks(void);

/* MIDI-Echtzeit (0xF8 Clock, 0xFA Start, 0xFB Continue, 0xFC Stop) */
void seq_midi_realtime(uint8_t status);

/* Rückmeldungen an die Firmware (dürfen NULL sein, laufen im Audio-Task):
 * note: jede gespielte Note (z. B. für MIDI an die DAW),
 * chain: das nächste Pattern einer Kette soll vorbereitet werden (seq_load_next aufrufen) */
void seq_set_hooks(void (*note)(uint8_t status, uint8_t note, uint8_t vel), void (*chain)(int next_index));
/* Kette: nächstes Pattern, wird erst am Ende des aktuellen Durchlaufs übernommen */
void seq_load_next(const seq_pattern_t *p);
/* zählt Pattern-Wechsel durch Ketten (die Oberfläche lädt dann neu) */
uint32_t seq_serial(void);
/* Tempo in BPM (intern oder aus der MIDI-Clock), für den Arpeggiator */
float seq_tempo(void);

/* Pattern bearbeiten */
const seq_pattern_t *seq_get(void);
void seq_load(const seq_pattern_t *p);            /* komplettes Pattern übernehmen */
void seq_clear(void);
void seq_set_cell(int step, int row, bool on);
void seq_set_flag(int step, uint8_t flag, bool on);
void seq_set_vel(int step, int vel);          /* 0 = Standard */
void seq_set_prob(int step, int prob);        /* 0/100 = immer */
void seq_set_ratchet(int step, int n);        /* 1..4 */
void seq_set_chain(int next_index, int repeats);
void seq_set_bpm(float bpm);
void seq_set_swing(float swing);
void seq_set_gate(float gate);
void seq_set_length(int length);
void seq_set_base(int base_note);
void seq_set_name(const char *name);

/* Werks-Patterns (seq_factory.c): je Engine eine Bank mit SEQ_BANK_SIZE Plätzen,
 * globaler Index = Bank * SEQ_BANK_SIZE + Platz (wie bei den Presets) */
#define SEQ_BANK_SIZE 128
#define SEQ_INDEX(bank, slot) ((bank) * SEQ_BANK_SIZE + (slot))
int  seq_factory_count(void);                     /* Anzahl aller Werks-Patterns */
int  seq_factory_bank_count(int bank);            /* belegte Plätze einer Bank */
bool seq_factory_get(int index, seq_pattern_t *out);

#ifdef __cplusplus
}
#endif
