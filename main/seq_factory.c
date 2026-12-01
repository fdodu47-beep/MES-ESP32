/*
 * Beispiel-Patterns für den Sequencer.
 *
 * Schreibweise je Schritt: Zeilen (0 = Grundton, 12 = Oktave höher)
 * durch Komma getrennt, dahinter optional 'a' (Accent) und/oder 't' (Tie).
 * "-" = Pause.  Beispiel: "0,7,12a" = Akkord mit Accent.
 */
#include <string.h>
#include <stdlib.h>
#include "seq.h"

typedef struct {
    const char *name;
    float bpm, swing, gate;
    uint8_t base;
    int8_t preset;          /* Werks-Sound (siehe presets_factory.c) */
    const char *steps[SEQ_STEPS];
} seq_factory_t;

static const seq_factory_t s_factory[] = {
    { "Acid Line", 126, 0.08f, 0.50f, 36, 2,
      { "0a", "0", "12", "0", "3t", "3", "0a", "-", "10", "0", "12a", "0", "5t", "7", "0", "15a" } },

    { "Berlin Arp", 118, 0.0f, 0.35f, 41, 4,
      { "4a", "11", "16", "19", "4", "11", "16", "19", "0a", "7", "12", "16", "0", "7", "12", "16" } },

    { "Techno Bass", 130, 0.0f, 0.40f, 36, 6,
      { "-", "-", "0a", "-", "-", "-", "0", "-", "-", "-", "0a", "-", "-", "-", "0", "3" } },

    { "House Stabs", 124, 0.15f, 0.25f, 48, 11,
      { "-", "-", "3,7,10,14a", "-", "-", "-", "3,7,10,14", "-", "-", "3,7,10,14", "-", "-",
        "5,8,12,15a", "-", "-", "-" } },

    { "Ambient Pad", 80, 0.0f, 1.0f, 41, 1,
      { "0,7,11,16t", "0,7,11,16t", "0,7,11,16t", "0,7,11,16t", "0,7,11,16t", "0,7,11,16t", "0,7,11,16t", "0,7,11,16",
        "7,11,14,19t", "7,11,14,19t", "7,11,14,19t", "7,11,14,19t", "7,11,14,19t", "7,11,14,19t", "7,11,14,19t", "7,11,14,19" } },

    { "Trance Gate", 138, 0.0f, 0.45f, 41, 12,
      { "4,11,16,19a", "4,11,16,19", "-", "4,11,16,19", "4,11,16,19a", "-", "4,11,16,19", "4,11,16,19",
        "0,7,12,16a", "0,7,12,16", "-", "0,7,12,16", "0,7,12,16a", "-", "0,7,12,16", "0,7,12,16" } },

    { "Synthpop Bass", 112, 0.0f, 0.60f, 29, 14,
      { "4a", "16", "4", "16", "4a", "16", "4", "16", "0a", "12", "0", "12", "0a", "12", "2", "14" } },

    { "Melodie", 100, 0.10f, 0.80f, 60, 3,
      { "0a", "-", "4", "7", "12t", "12", "11", "7", "9t", "9", "7", "4", "5a", "4", "2", "0" } },
};

#define FACTORY_COUNT ((int)(sizeof(s_factory) / sizeof(s_factory[0])))

int seq_factory_count(void) { return FACTORY_COUNT; }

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
        } else {
            if (*s == 'a') st->flags |= SEQ_F_ACCENT;
            if (*s == 't') st->flags |= SEQ_F_TIE;
            s++;
        }
    }
}

bool seq_factory_get(int index, seq_pattern_t *out)
{
    if (index < 0 || index >= FACTORY_COUNT) return false;
    const seq_factory_t *f = &s_factory[index];
    memset(out, 0, sizeof(*out));
    out->magic = SEQ_MAGIC;
    strncpy(out->name, f->name, SEQ_NAME_LEN - 1);
    out->bpm = f->bpm;
    out->swing = f->swing;
    out->gate = f->gate;
    out->length = SEQ_STEPS;
    out->base_note = f->base;
    out->preset = f->preset;
    for (int i = 0; i < SEQ_STEPS; i++) parse_step(f->steps[i], &out->steps[i]);
    return true;
}
