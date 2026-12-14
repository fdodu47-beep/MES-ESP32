/*
 * Step-Sequencer (siehe seq.h)
 */
#include <string.h>
#include <math.h>
#include "seq.h"
#include "synth.h"

#define SR ((float)SYNTH_SAMPLE_RATE)

static seq_pattern_t s_pat;            /* aktuelles Pattern (wird live bearbeitet) */
static seq_pattern_t s_incoming;       /* neues Pattern, übernimmt der Audio-Task */
static volatile uint32_t s_incoming_ready;
static seq_pattern_t s_next;           /* nächstes Pattern einer Kette, übernommen am Ende des Durchlaufs */
static volatile uint32_t s_next_ready;
static void (*s_note_hook)(uint8_t, uint8_t, uint8_t);
static void (*s_chain_hook)(int);
static int      s_loops;               /* Durchläufe des aktuellen Patterns */
static bool     s_chain_requested;
static uint32_t s_rng = 0x1234567u;
static volatile uint32_t s_serial;    /* zählt Pattern-Wechsel im Audio-Task (für die Oberfläche) */
/* Ratchets: weitere Anschläge innerhalb des Schritts */
static int      s_rat_left;
static float    s_rat_next, s_rat_len;
static uint32_t s_rat_notes;
static uint8_t  s_rat_vel;

/* Transport-Anforderungen aus anderen Tasks */
#define REQ_PLAY     1u
#define REQ_STOP     2u
#define REQ_START    4u   /* MIDI Start: von vorn */
#define REQ_LOCATE   8u   /* MES-Swarm: auf s_locate_tick springen */
static volatile uint32_t s_req;
static volatile uint32_t s_clk_pending;   /* empfangene MIDI-Clocks */
static volatile uint32_t s_locate_tick;
static volatile bool     s_follow;        /* MES-Swarm-Folger: immer externer Takt */
static volatile float    s_follow_bpm = 120.f;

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
static double   s_pos_ticks;       /* Position in Ticks seit dem Start (für MES-Swarm) */
static uint32_t s_tick_abs;        /* externer Takt: Nummer des nächsten Ticks seit dem Start */

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline uint32_t rnd32(void) { s_rng = s_rng * 1664525u + 1013904223u; return s_rng >> 8; }

static void note(uint8_t st, uint8_t n, uint8_t v)
{
    synth_midi(st, n, v);
    if (s_note_hook) s_note_hook(st, n, v);
}

/* ------------------------------------------------------------------ */
static void release_mask(uint32_t mask)
{
    for (int r = 0; r < SEQ_ROWS; r++)
        if (mask & (1u << r)) note(0x80, (uint8_t)(s_sounding_base + r), 0);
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

static int pat_len(void) { return s_pat.length < 1 ? 1 : (s_pat.length > SEQ_STEPS ? SEQ_STEPS : s_pat.length); }

static void start_step(int step)
{
    int len = pat_len();
    /* Ende eines Durchlaufs: Ketten auswerten */
    if (step >= len) {
        s_loops++;
        if (__atomic_exchange_n(&s_next_ready, 0, __ATOMIC_ACQ_REL)) {
            all_off();
            memcpy(&s_pat, &s_next, sizeof(s_pat));
            s_serial++;
            s_loops = 0;
            s_chain_requested = false;
            len = pat_len();
        }
        step = 0;
    }
    s_step = step % len;
    /* Letzter Schritt des letzten Durchlaufs vor einem Kettenwechsel: nächstes Pattern anfordern */
    int reps = s_pat.repeats < 1 ? 1 : s_pat.repeats;
    if (s_pat.chain >= 0 && !s_chain_requested && s_step >= (len > 4 ? len - 4 : 0) && s_loops + 1 >= reps && s_chain_hook) {
        s_chain_requested = true;
        s_chain_hook(s_pat.chain);
    }
    const seq_step_t *st = &s_pat.steps[s_step];
    uint32_t notes = st->notes & ((1u << SEQ_ROWS) - 1);
    /* Wahrscheinlichkeit: Schritt fällt aus wie eine Pause */
    if (st->prob > 0 && st->prob < 100 && (int)(rnd32() % 100u) >= st->prob) notes = 0;

    /* Grundton geändert? Dann alte Töne sauber beenden */
    if (s_sounding && s_sounding_base != s_pat.base_note) all_off();

    /* Töne aus einem Tie, die in diesem Schritt nicht mehr vorkommen, enden erst
     * nach dem Anschlag der neuen: Mono-Engines gleiten dann legato hinüber (Slide) */
    uint32_t leftover = s_sounding & ~notes;

    /* Neue Töne anschlagen; per Tie gehaltene gleiche Töne klingen weiter */
    int v = st->vel ? st->vel : 92;
    if (st->flags & SEQ_F_ACCENT) v = st->vel ? v + 35 : 127;
    uint8_t vel = (uint8_t)(v > 127 ? 127 : v < 1 ? 1 : v);
    s_sounding_base = s_pat.base_note;
    for (int r = 0; r < SEQ_ROWS; r++) {
        uint32_t bit = 1u << r;
        if (!(notes & bit) || (s_sounding & bit)) continue;
        note(0x90, (uint8_t)(s_sounding_base + r), vel);
        s_sounding |= bit;
    }

    release_mask(leftover);

    s_step_len = step_length(s_step);
    int rat = st->ratchet > 1 ? (st->ratchet > 4 ? 4 : st->ratchet) : 1;
    if (rat > 1 && notes) {
        /* Ratchet: Schritt in gleiche Teile, jeder Teil neu angeschlagen, kein Tie */
        s_rat_len = s_step_len / (float)rat;
        s_rat_left = rat - 1;
        s_rat_next = s_rat_len;
        s_rat_notes = notes;
        s_rat_vel = vel;
        s_to_release = notes;
        s_off_at = s_rat_len * clampf(s_pat.gate, 0.05f, 0.9f);
    } else {
        s_rat_left = 0;
        /* Was hält per Tie in den nächsten Schritt? Gleiche Töne klingen durch,
         * andere halten bis zum Anschlag des nächsten Schritts (Slide) */
        uint32_t hold = (st->flags & SEQ_F_TIE) ? notes : 0;
        s_to_release = notes & ~hold;
        s_off_at = s_step_len * clampf(s_pat.gate, 0.05f, 1.f);
    }
    s_t = 0.f;
}

/* nächster Ratchet-Anschlag innerhalb des Schritts */
static void ratchet_hit(void)
{
    release_mask(s_sounding & s_rat_notes);
    for (int r = 0; r < SEQ_ROWS; r++)
        if (s_rat_notes & (1u << r)) { note(0x90, (uint8_t)(s_sounding_base + r), (uint8_t)(s_rat_vel * 7 / 8 + 8)); s_sounding |= 1u << r; }
    s_to_release = s_rat_notes;
    s_off_at = s_rat_next + s_rat_len * clampf(s_pat.gate, 0.05f, 0.9f);
    s_rat_next += s_rat_len;
    s_rat_left--;
}

/* ------------------------------------------------------------------ */
void seq_process(int frames)
{
    if (__atomic_exchange_n(&s_incoming_ready, 0, __ATOMIC_ACQ_REL)) {
        all_off();
        memcpy(&s_pat, &s_incoming, sizeof(s_pat));
        s_loops = 0;
        s_chain_requested = false;
        s_rat_left = 0;
    }

    uint32_t req = __atomic_exchange_n(&s_req, 0, __ATOMIC_ACQ_REL);
    if (req & REQ_STOP) { s_playing = false; s_step = -1; s_rat_left = 0; all_off(); }
    if (req & REQ_START) { all_off(); s_playing = true; s_step = -1; s_clk_count = 0; s_loops = 0; s_chain_requested = false; s_pos_ticks = 0.; s_tick_abs = 0; }
    if (req & REQ_LOCATE) {
        /* Der nächste Tick hat die Nummer t. Fällt er auf einen Schrittanfang, startet dort der Schritt;
         * sonst setzt der Sequencer mit dem nächsten Schritt ein. */
        uint32_t t = s_locate_tick;
        int len = pat_len();
        uint32_t next_step = (t + 5u) / 6u;
        all_off();
        s_rat_left = 0;
        s_playing = true;
        s_loops = 0;
        s_chain_requested = false;
        s_clk_count = (int)(t % 6u);
        s_tick_abs = t;
        s_step = next_step == 0 ? -1 : (int)((next_step - 1) % (uint32_t)len);
        s_pos_ticks = t ? (double)t - 1. : 0.;
    }
    if ((req & REQ_PLAY) && !s_playing) { s_playing = true; s_step = -1; s_loops = 0; s_chain_requested = false; s_pos_ticks = 0.; s_tick_abs = 0; }

    /* MIDI-Clock auswerten */
    uint32_t clk = __atomic_exchange_n(&s_clk_pending, 0, __ATOMIC_ACQ_REL);
    s_since_clk += (float)frames;
    if (clk) {
        float interval = s_since_clk / (float)clk;
        if (s_ext) s_clk_interval += (interval - s_clk_interval) * 0.2f;
        else s_clk_interval = interval;
        s_since_clk = 0.f;
        s_ext = true;
    } else if (s_follow) {
        if (!s_ext) { s_ext = true; s_clk_interval = SR * 60.f / clampf(s_follow_bpm, 20.f, 300.f) / 24.f; }
    } else if (s_ext && s_since_clk > SR * 0.5f) {
        s_ext = false;                     /* Clock weg → wieder internes Tempo */
    }

    if (!s_playing) return;

    if (s_ext) {
        /* Schritte werden von der Clock geschaltet (6 Clocks = 1/16) */
        for (uint32_t i = 0; i < clk; i++) {
            if (s_clk_count % 6 == 0) start_step(s_step + 1);
            s_clk_count++;
            s_pos_ticks = (double)s_tick_abs++;
        }
        /* zwischen zwei Ticks weiterzählen, höchstens bis kurz vor den nächsten */
        if (s_tick_abs && s_clk_interval > 1.f) {
            double frac = (double)s_since_clk / (double)s_clk_interval;
            s_pos_ticks = (double)(s_tick_abs - 1) + (frac > 0.99 ? 0.99 : frac);
        }
        if (s_step < 0) return;
        s_t += (float)frames;
        if (s_to_release && s_t >= s_off_at) { release_mask(s_to_release); s_to_release = 0; }
        if (s_rat_left > 0 && s_t >= s_rat_next) ratchet_hit();
        return;
    }

    if (s_step < 0) start_step(0);
    s_pos_ticks += (double)frames * (double)clampf(s_pat.bpm, 40.f, 240.f) * 24. / (60. * (double)SR);
    float remaining = (float)frames;
    while (remaining > 0.f) {
        /* nächstes Ereignis: Ton-Ende oder nächster Schritt */
        float next_evt = s_step_len;
        if (s_to_release && s_off_at < next_evt) next_evt = s_off_at;
        if (s_rat_left > 0 && s_rat_next < next_evt) next_evt = s_rat_next;
        float adv = next_evt - s_t;
        if (adv < 0.f) adv = 0.f;
        if (adv > remaining) { s_t += remaining; break; }
        s_t += adv;
        remaining -= adv;
        if (s_to_release && s_t >= s_off_at) { release_mask(s_to_release); s_to_release = 0; }
        if (s_rat_left > 0 && s_t >= s_rat_next) ratchet_hit();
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
        s_pat.chain = -1; s_pat.repeats = 1;
    }
}

void seq_set_hooks(void (*n)(uint8_t, uint8_t, uint8_t), void (*c)(int)) { s_note_hook = n; s_chain_hook = c; }

void seq_load_next(const seq_pattern_t *p)
{
    memcpy(&s_next, p, sizeof(s_next));
    s_next.magic = SEQ_MAGIC;
    __atomic_store_n(&s_next_ready, 1, __ATOMIC_RELEASE);
}

uint32_t seq_serial(void) { return s_serial; }

float seq_tempo(void)
{
    if (s_ext && s_clk_interval > 1.f) return clampf(SR * 60.f / (s_clk_interval * 24.f), 20.f, 300.f);
    return clampf(s_pat.bpm, 40.f, 240.f);
}

void seq_play(bool on) { __atomic_fetch_or(&s_req, on ? REQ_PLAY : REQ_STOP, __ATOMIC_ACQ_REL); }
bool seq_is_playing(void) { return s_playing; }
int  seq_current_step(void) { return s_playing ? s_step : -1; }
bool seq_external_clock(void) { return s_ext; }

void seq_follow(bool on, float bpm)
{
    if (bpm >= 20.f && bpm <= 300.f) s_follow_bpm = bpm;
    s_follow = on;
}
bool seq_following(void) { return s_follow; }

void seq_locate(uint32_t tick)
{
    __atomic_store_n(&s_locate_tick, tick, __ATOMIC_RELEASE);
    __atomic_fetch_or(&s_req, REQ_LOCATE, __ATOMIC_ACQ_REL);
}

double seq_position_ticks(void) { return s_pos_ticks; }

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
    for (int i = 0; i < SEQ_STEPS; i++) memset(&s_pat.steps[i], 0, sizeof(s_pat.steps[i]));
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

void seq_set_vel(int step, int v)     { if (step >= 0 && step < SEQ_STEPS) s_pat.steps[step].vel = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v); }
void seq_set_prob(int step, int v)    { if (step >= 0 && step < SEQ_STEPS) s_pat.steps[step].prob = (uint8_t)(v <= 0 || v >= 100 ? 0 : v); }
void seq_set_ratchet(int step, int v) { if (step >= 0 && step < SEQ_STEPS) s_pat.steps[step].ratchet = (uint8_t)(v <= 1 ? 0 : v > 4 ? 4 : v); }
void seq_set_chain(int next, int reps)
{
    s_pat.chain = (int16_t)(next < 0 ? -1 : next);
    s_pat.repeats = (uint8_t)(reps < 1 ? 1 : reps > 16 ? 16 : reps);
    s_chain_requested = false;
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
