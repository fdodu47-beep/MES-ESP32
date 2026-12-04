/*
 * Beispiel-Patterns für den Sequencer.
 *
 * Schreibweise je Schritt: Zeilen (0 = Grundton, 12 = Oktave höher)
 * durch Komma getrennt, dahinter optional 'a' (Accent) und/oder 't' (Tie),
 * 'v<n>' Velocity, 'p<n>' Wahrscheinlichkeit in %, 'r<n>' Ratchet (2-4).
 * "-" = Pause.  Beispiel: "0,7,12a" = Akkord mit Accent.
 * Tie auf einen anderen Ton = Slide (Mono-Engines gleiten legato hinüber).
 *
 * Jede Engine hat eine eigene Bank mit 128 Patterns. Die Bank eines Patterns
 * ist die Engine seines Sounds (preset / 128). Die handgeschriebenen Patterns
 * unten belegen die ersten Plätze ihrer Bank, die übrigen erzeugt
 * tools/gen_patterns.py in seq_factory_more.inc.
 */
#include <string.h>
#include <stdlib.h>
#include "seq.h"
#include "presets_factory.h"
#include "synth.h"

typedef struct {
    const char *name;
    float bpm, swing, gate;
    uint8_t base;
    int16_t preset;         /* Werks-Sound: PRESET_INDEX(Engine, Platz), siehe presets_factory.c */
    const char *steps[SEQ_STEPS];
} seq_factory_t;

static const seq_factory_t s_factory[] = {
    { "Acid Line", 126, 0.08f, 0.50f, 36, PRESET_INDEX(ENG_ACID, 0),
      { "0a", "0", "12", "0", "3t", "3", "0a", "-", "10", "0", "12a", "0", "5t", "7", "0", "15a" } },

    { "Berlin Arp", 118, 0.0f, 0.35f, 41, PRESET_INDEX(ENG_VA, 4),
      { "4a", "11", "16", "19", "4", "11", "16", "19", "0a", "7", "12", "16", "0", "7", "12", "16" } },

    { "Techno Bass", 130, 0.0f, 0.40f, 36, PRESET_INDEX(ENG_VA, 6),
      { "-", "-", "0a", "-", "-", "-", "0", "-", "-", "-", "0a", "-", "-", "-", "0", "3" } },

    { "House Stabs", 124, 0.15f, 0.25f, 48, PRESET_INDEX(ENG_VA, 11),
      { "-", "-", "3,7,10,14a", "-", "-", "-", "3,7,10,14", "-", "-", "3,7,10,14", "-", "-",
        "5,8,12,15a", "-", "-", "-" } },

    { "Ambient Pad", 80, 0.0f, 1.0f, 41, PRESET_INDEX(ENG_VA, 1),
      { "0,7,11,16t", "0,7,11,16t", "0,7,11,16t", "0,7,11,16t", "0,7,11,16t", "0,7,11,16t", "0,7,11,16t", "0,7,11,16",
        "7,11,14,19t", "7,11,14,19t", "7,11,14,19t", "7,11,14,19t", "7,11,14,19t", "7,11,14,19t", "7,11,14,19t", "7,11,14,19" } },

    { "Trance Gate", 138, 0.0f, 0.45f, 41, PRESET_INDEX(ENG_VA, 12),
      { "4,11,16,19a", "4,11,16,19", "-", "4,11,16,19", "4,11,16,19a", "-", "4,11,16,19", "4,11,16,19",
        "0,7,12,16a", "0,7,12,16", "-", "0,7,12,16", "0,7,12,16a", "-", "0,7,12,16", "0,7,12,16" } },

    { "Synthpop Bass", 112, 0.0f, 0.60f, 29, PRESET_INDEX(ENG_VA, 14),
      { "4a", "16", "4", "16", "4a", "16", "4", "16", "0a", "12", "0", "12", "0a", "12", "2", "14" } },

    { "Melodie", 100, 0.10f, 0.80f, 60, PRESET_INDEX(ENG_VA, 3),
      { "0a", "-", "4", "7", "12t", "12", "11", "7", "9t", "9", "7", "4", "5a", "4", "2", "0" } },
    { "Acid Slide", 132, 0.06f, 0.55f, 36, PRESET_INDEX(ENG_ACID, 2),
      { "0a", "12t", "0", "-", "0", "3a", "0t", "10", "0", "12a", "-", "0t", "7", "0a", "15t", "12" } },

    { "Mono Lead", 110, 0.0f, 0.90f, 57, PRESET_INDEX(ENG_MONO, 1),
      { "0", "-", "3t", "5", "7a", "-", "10t", "12", "10", "7", "5t", "3", "0a", "-", "-", "-" } },

    { "Funk Mono", 104, 0.14f, 0.45f, 33, PRESET_INDEX(ENG_MONO, 3),
      { "0a", "-", "12", "0", "-", "0", "10t", "12", "0a", "-", "7", "-", "5", "7", "10t", "12" } },

    { "DCO Stabs", 120, 0.10f, 0.30f, 48, PRESET_INDEX(ENG_DCO, 2),
      { "0,4,7,11a", "-", "-", "0,4,7,11", "-", "-", "2,5,9,12a", "-", "-", "-", "2,5,9,12", "-",
        "3,7,10,14a", "-", "-", "-" } },
    /* Drums: Zeile 0 = Bassdrum (36), 1 Rim, 2 Snare, 3 Clap, 5 Tom tief, 6 Hi-Hat zu,
     * 9 Tom mitte, 10 Hi-Hat offen, 12 Tom hoch, 13 Becken, 20 Cowbell (Grundton C2 = 36) */
    { "Techno 909", 130, 0.0f, 0.5f, 36, PRESET_INDEX(ENG_DRUM, 0),
      { "0,6a,13", "6", "10", "6", "0,3,6a", "6", "10", "6", "0,6a", "6", "10", "6", "0,3,6a", "6", "10", "6" } },

    { "Electro 808", 112, 0.06f, 0.5f, 36, PRESET_INDEX(ENG_DRUM, 1),
      { "0a,6", "-", "6", "0", "2a,6", "-", "6,20", "-", "6", "0", "0,6", "-", "2a,6", "20", "6,1", "6" } },

    { "House Groove", 124, 0.12f, 0.5f, 36, PRESET_INDEX(ENG_DRUM, 0),
      { "0a", "6", "10", "6", "0,3a", "6", "10", "6", "0a", "6", "10", "6", "0,3a", "6", "10,5", "12,6" } },

    { "FM Keys", 96, 0.10f, 0.85f, 48, PRESET_INDEX(ENG_FM, 0),
      { "0,7,11,16a", "-", "-", "0,7,11,16", "-", "-", "2,9,12,17a", "-", "-", "-", "2,9,12,17", "-",
        "4,7,11,16a", "-", "4,7,11,16", "-" } },

    { "String Pad", 84, 0.0f, 1.0f, 41, PRESET_INDEX(ENG_STR, 0),
      { "0,7,12,16t", "0,7,12,16t", "0,7,12,16t", "0,7,12,16", "-", "-", "-", "-",
        "3,7,10,15t", "3,7,10,15t", "3,7,10,15t", "3,7,10,15", "-", "-", "-", "-" } },
#include "seq_factory_more.inc"
};

#define FACTORY_COUNT ((int)(sizeof(s_factory) / sizeof(s_factory[0])))

int seq_factory_count(void) { return FACTORY_COUNT; }

/* Zuordnung globaler Index (Bank * 128 + Platz) -> Tabelleneintrag */
static int16_t s_map[NUM_ENGINES][SEQ_BANK_SIZE];
static int     s_bank_n[NUM_ENGINES];
static bool    s_mapped;

static void build_map(void)
{
    if (s_mapped) return;
    for (int b = 0; b < NUM_ENGINES; b++) for (int i = 0; i < SEQ_BANK_SIZE; i++) s_map[b][i] = -1;
    for (int i = 0; i < FACTORY_COUNT; i++) {
        int b = s_factory[i].preset / PRESET_BANK_SIZE;
        if (b >= 0 && b < NUM_ENGINES && s_bank_n[b] < SEQ_BANK_SIZE) s_map[b][s_bank_n[b]++] = (int16_t)i;
    }
    s_mapped = true;
}

int seq_factory_bank_count(int bank)
{
    build_map();
    return (bank >= 0 && bank < NUM_ENGINES) ? s_bank_n[bank] : 0;
}

static void parse_step(const char *s, seq_step_t *st)
{
    memset(st, 0, sizeof(*st));
    if (!s || s[0] == '-') return;
    while (*s) {
        if (*s >= '0' && *s <= '9') {
            char *end;
            long row = strtol(s, &end, 10);
            if (row >= 0 && row < SEQ_ROWS) st->notes |= 1u << row;
            s = end;
        } else if ((*s == 'v' || *s == 'p' || *s == 'r') && s[1] >= '0' && s[1] <= '9') {
            char k = *s;
            char *end;
            long v = strtol(s + 1, &end, 10);
            if (k == 'v') st->vel = (uint8_t)(v < 1 ? 1 : v > 127 ? 127 : v);
            else if (k == 'p') st->prob = (uint8_t)(v <= 0 || v >= 100 ? 0 : v);
            else st->ratchet = (uint8_t)(v <= 1 ? 0 : v > 4 ? 4 : v);
            s = end;
        } else {
            if (*s == 'a') st->flags |= SEQ_F_ACCENT;
            if (*s == 't') st->flags |= SEQ_F_TIE;
            s++;
        }
    }
}

bool seq_factory_get(int index, seq_pattern_t *out)
{
    build_map();
    if (index < 0 || index >= NUM_ENGINES * SEQ_BANK_SIZE) return false;
    int e = s_map[index / SEQ_BANK_SIZE][index % SEQ_BANK_SIZE];
    if (e < 0) return false;
    const seq_factory_t *f = &s_factory[e];
    memset(out, 0, sizeof(*out));
    out->magic = SEQ_MAGIC;
    strncpy(out->name, f->name, SEQ_NAME_LEN - 1);
    out->bpm = f->bpm;
    out->swing = f->swing;
    out->gate = f->gate;
    int len = 0;
    while (len < SEQ_STEPS && f->steps[len]) len++;
    out->length = (uint8_t)(len ? len : 16);
    out->chain = -1;
    out->repeats = 1;
    out->base_note = f->base;
    out->preset = f->preset;
    for (int i = 0; i < SEQ_STEPS; i++) parse_step(f->steps[i], &out->steps[i]);
    return true;
}
