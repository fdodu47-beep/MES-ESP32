/*
 * Step-Sequencer (siehe seq.h)
 */
#include <string.h>
#include "seq.h"
#include "synth.h"

#define SR ((float)SYNTH_SAMPLE_RATE)

static seq_pattern_t s_pat;            /* aktuelles Pattern (wird live bearbeitet) */
static seq_pattern_t s_incoming;       /* neues Pattern, übernimmt der Audio-Task */
static volatile uint32_t s_incoming_ready;

/* Transport-Anforderungen aus anderen Tasks */
#define REQ_PLAY     1u
#define REQ_STOP     2u
#define REQ_START    4u   /* MIDI Start: von vorn */
static volatile uint32_t s_req;
static volatile uint32_t s_clk_pending;   /* empfangene MIDI-Clocks */

/* Zustand des Audio-Tasks */
static volatile bool s_playing;
static volatile int  s_step = -1;
static float    s_t, s_step_len, s_off_at;
static uint32_t s_sounding;        /* klingende Töne (Bit = Zeile) */
static uint32_t s_to_release;      /* Töne, die bei s_off_at enden */
static uint8_t  s_sounding_base;   /* Grundton zur Zeit des Anschlags */
static bool     s_ext;             /* folgt MIDI-Clock */
static float    s_since_clk;       /* Samples seit letzter Clock */
static float    s_clk_interval = SR * 60.f / 120.f / 24.f;
static int      s_clk_count;

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

/* ------------------------------------------------------------------ */
static void release_mask(uint32_t mask)
{
    for (int r = 0; r < SEQ_ROWS; r++)
        if (mask & (1u << r)) synth_midi(0x80, (uint8_t)(s_sounding_base + r), 0);
    s_sounding &= ~mask;
}

static void all_off(void)
{
    release_mask(s_sounding);
    s_to_release = 0;
}

static float step_length(int step)
{
    if (s_ext) return s_clk_interval * 6.f;      /* 6 Clocks = 1/16 */
    float base = SR * 60.f / clampf(s_pat.bpm, 40.f, 240.f) / 4.f;
    float sw = clampf(s_pat.swing, 0.f, 0.5f);
    return (step & 1) ? base * (1.f - sw) : base * (1.f + sw);
}

static void start_step(int step)
{
    int len = s_pat.length < 1 ? 1 : (s_pat.length > SEQ_STEPS ? SEQ_STEPS : s_pat.length);
    s_step = step % len;
    const seq_step_t *st = &s_pat.steps[s_step];
    uint32_t notes = st->notes & ((1u << SEQ_ROWS) - 1);

    /* Grundton geändert? Dann alte Töne sauber beenden */
    if (s_sounding && s_sounding_base != s_pat.base_note) all_off();

    /* Töne aus einem Tie, die in diesem Schritt nicht mehr vorkommen, enden erst
     * nach dem Anschlag der neuen: Mono-Engines gleiten dann legato hinüber (Slide) */
    uint32_t leftover = s_sounding & ~notes;

    /* Neue Töne anschlagen; per Tie gehaltene gleiche Töne klingen weiter */
    uint8_t vel = (st->flags & SEQ_F_ACCENT) ? 127 : 92;
    s_sounding_base = s_pat.base_note;
    for (int r = 0; r < SEQ_ROWS; r++) {
        uint32_t bit = 1u << r;
        if (!(notes & bit) || (s_sounding & bit)) continue;
        synth_midi(0x90, (uint8_t)(s_sounding_base + r), vel);
        s_sounding |= bit;
    }

    release_mask(leftover);

    /* Was hält per Tie in den nächsten Schritt? Gleiche Töne klingen durch,
     * andere halten bis zum Anschlag des nächsten Schritts (Slide) */
    uint32_t hold = (st->flags & SEQ_F_TIE) ? notes : 0;
    s_to_release = notes & ~hold;

    s_step_len = step_length(s_step);
    s_off_at = s_step_len * clampf(s_pat.gate, 0.05f, 1.f);
    s_t = 0.f;
}

/* ------------------------------------------------------------------ */
void seq_process(int frames)
{
    if (__atomic_exchange_n(&s_incoming_ready, 0, __ATOMIC_ACQ_REL)) {
        all_off();
        memcpy(&s_pat, &s_incoming, sizeof(s_pat));
    }

    uint32_t req = __atomic_exchange_n(&s_req, 0, __ATOMIC_ACQ_REL);
    if (req & REQ_STOP) { s_playing = false; s_step = -1; all_off(); }
    if (req & REQ_START) { all_off(); s_playing = true; s_step = -1; s_clk_count = 0; }
    if ((req & REQ_PLAY) && !s_playing) { s_playing = true; s_step = -1; }

    /* MIDI-Clock auswerten */
    uint32_t clk = __atomic_exchange_n(&s_clk_pending, 0, __ATOMIC_ACQ_REL);
    s_since_clk += (float)frames;
    if (clk) {
        float interval = s_since_clk / (float)clk;
        if (s_ext) s_clk_interval += (interval - s_clk_interval) * 0.2f;
        else s_clk_interval = interval;
        s_since_clk = 0.f;
        s_ext = true;
    } else if (s_ext && s_since_clk > SR * 0.5f) {
        s_ext = false;                     /* Clock weg → wieder internes Tempo */
    }

    if (!s_playing) return;

    if (s_ext) {
        /* Schritte werden von der Clock geschaltet (6 Clocks = 1/16) */
        for (uint32_t i = 0; i < clk; i++) {
            if (s_clk_count % 6 == 0) start_step(s_step + 1);
            s_clk_count++;
        }
        if (s_step < 0) return;
        s_t += (float)frames;
        if (s_to_release && s_t >= s_off_at) { release_mask(s_to_release); s_to_release = 0; }
        return;
    }

    if (s_step < 0) start_step(0);
    float remaining = (float)frames;
    while (remaining > 0.f) {
        /* nächstes Ereignis: Ton-Ende oder nächster Schritt */
        float next_evt = s_step_len;
        if (s_to_release && s_off_at < next_evt) next_evt = s_off_at;
        float adv = next_evt - s_t;
        if (adv < 0.f) adv = 0.f;
        if (adv > remaining) { s_t += remaining; break; }
        s_t += adv;
        remaining -= adv;
        if (s_to_release && s_t >= s_off_at) { release_mask(s_to_release); s_to_release = 0; }
        if (s_t >= s_step_len) start_step(s_step + 1);   /* setzt s_t = 0 */
    }
}

/* ------------------------------------------------------------------ */
void seq_init(void)
{
    if (!seq_factory_get(0, &s_pat)) {
        memset(&s_pat, 0, sizeof(s_pat));
        s_pat.magic = SEQ_MAGIC;
        s_pat.bpm = 120.f; s_pat.gate = 0.5f; s_pat.length = 16; s_pat.base_note = 48; s_pat.preset = -1;
    }
}

void seq_play(bool on) { __atomic_fetch_or(&s_req, on ? REQ_PLAY : REQ_STOP, __ATOMIC_ACQ_REL); }
bool seq_is_playing(void) { return s_playing; }
int  seq_current_step(void) { return s_playing ? s_step : -1; }
bool seq_external_clock(void) { return s_ext; }

void seq_midi_realtime(uint8_t status)
{
    switch (status) {
    case 0xF8: __atomic_fetch_add(&s_clk_pending, 1, __ATOMIC_ACQ_REL); break;
    case 0xFA: __atomic_fetch_or(&s_req, REQ_START, __ATOMIC_ACQ_REL); break;
    case 0xFB: __atomic_fetch_or(&s_req, REQ_PLAY, __ATOMIC_ACQ_REL); break;
    case 0xFC: __atomic_fetch_or(&s_req, REQ_STOP, __ATOMIC_ACQ_REL); break;
    default: break;
    }
}

const seq_pattern_t *seq_get(void) { return &s_pat; }

void seq_load(const seq_pattern_t *p)
{
    memcpy(&s_incoming, p, sizeof(s_incoming));
    s_incoming.magic = SEQ_MAGIC;
    __atomic_store_n(&s_incoming_ready, 1, __ATOMIC_RELEASE);
    /* sofort sichtbar machen, damit die Oberfläche den neuen Stand liest */
    if (!s_playing) memcpy(&s_pat, &s_incoming, sizeof(s_pat));
}

void seq_clear(void)
{
    for (int i = 0; i < SEQ_STEPS; i++) { s_pat.steps[i].notes = 0; s_pat.steps[i].flags = 0; }
}

void seq_set_cell(int step, int row, bool on)
{
    if (step < 0 || step >= SEQ_STEPS || row < 0 || row >= SEQ_ROWS) return;
    if (on) __atomic_fetch_or(&s_pat.steps[step].notes, 1u << row, __ATOMIC_RELAXED);
    else    __atomic_fetch_and(&s_pat.steps[step].notes, ~(1u << row), __ATOMIC_RELAXED);
}

void seq_set_flag(int step, uint8_t flag, bool on)
{
    if (step < 0 || step >= SEQ_STEPS) return;
    if (on) s_pat.steps[step].flags |= flag; else s_pat.steps[step].flags &= (uint8_t)~flag;
}

void seq_set_bpm(float v)    { s_pat.bpm = clampf(v, 40.f, 240.f); }
void seq_set_swing(float v)  { s_pat.swing = clampf(v, 0.f, 0.5f); }
void seq_set_gate(float v)   { s_pat.gate = clampf(v, 0.05f, 1.f); }
void seq_set_length(int v)   { s_pat.length = (uint8_t)(v < 1 ? 1 : v > SEQ_STEPS ? SEQ_STEPS : v); }
void seq_set_base(int v)     { s_pat.base_note = (uint8_t)(v < 12 ? 12 : v > 96 ? 96 : v); }
void seq_set_name(const char *n)
{
    size_t i = 0;
    for (; n && n[i] && i < SEQ_NAME_LEN - 1; i++) s_pat.name[i] = n[i];
    s_pat.name[i] = 0;
}
