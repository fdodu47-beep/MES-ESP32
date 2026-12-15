/*
 * MES - Multi-Engine Synth - Kern (siehe synth.h): Parameter, MIDI, Engine-Umschaltung
 * und die gemeinsame Effekt-Kette. Die Klangerzeugung steckt in eng_*.c.
 *
 * Steuerrate: Engines rechnen Hüllkurven, LFO, Tonhöhe und Filterkoeffizienten
 * alle CTRL_DIV Samples (= 3 kHz) neu.
 */
#include <math.h>
#include <string.h>
#include "synth.h"
#include "synth_dsp.h"

#ifdef SYNTH_HOST
/* ---- PC-Test-Build: einfache Ersatzfunktionen ------------------------ */
#include <stdlib.h>
#define SYNTH_LOGI(...) ((void)0)
#define SYNTH_CYC() 0u
#define SYNTH_YIELD() ((void)0)
typedef struct { uint8_t st, d1, d2; } midi_ev_t;
static midi_ev_t s_hostq[256];
static unsigned  s_hq_w, s_hq_r;
static bool q_send(const midi_ev_t *e) { if (s_hq_w - s_hq_r >= 256) return false; s_hostq[s_hq_w++ & 255] = *e; return true; }
static bool q_recv(midi_ev_t *e) { if (s_hq_w == s_hq_r) return false; *e = s_hostq[s_hq_r++ & 255]; return true; }
static void q_create(void) {}
static void *buf_alloc_large(size_t n) { return calloc(1, n); }
static void *buf_alloc_small(size_t n) { return calloc(1, n); }
#else
/* ---- ESP-IDF ---------------------------------------------------------- */
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_cpu.h"
#define SYNTH_CYC() ((uint32_t)esp_cpu_get_cycle_count())   /* Taktzähler: kostet einen Takt */
#define SYNTH_YIELD() vTaskDelay(1)
static const char *TAG = "synth";
#define SYNTH_LOGI(...) ESP_LOGI(TAG, __VA_ARGS__)
typedef struct { uint8_t st, d1, d2; } midi_ev_t;
static QueueHandle_t s_evq;
static void q_create(void) { s_evq = xQueueCreate(256, sizeof(midi_ev_t)); }
static bool q_send(const midi_ev_t *e) { return xQueueSend(s_evq, e, 0) == pdTRUE; }
static bool q_recv(midi_ev_t *e) { return xQueueReceive(s_evq, e, 0) == pdTRUE; }
static void *buf_alloc_large(size_t n) { return heap_caps_calloc(1, n, MALLOC_CAP_SPIRAM); }
static void *buf_alloc_small(size_t n) { return heap_caps_calloc(1, n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); }
#endif

float    g_sine[SINE_N + 1];
float    g_sclip[SCLIP_N + 2];
uint32_t g_noise = 0x12345678u;
volatile int g_vlimit;   /* Stimmenlimit, 0 = alle */
volatile int g_hq;       /* Qualitätsstufe bei 1–2 Stimmen */

/* ------------------------------------------------------------------------ */
/* Gemeinsame Parameter                                                      */
/* name, label, group, unit, min, max, def, step, curve, options, cc        */
/* ------------------------------------------------------------------------ */
static const param_def_t s_shared[P_ENGINE_BASE] = {
    [P_ENGINE]      = {"engine", "Engine", "Klangerzeugung", "", 0, NUM_ENGINES - 1, 0, 1, CURVE_ENUM,
                       "Poly VA|Mono 3-OSC|Acid Bass|Poly DCO|FM 4-OP|Drums|String Machine|Wavetable|Macro Osc|Saiten & Mallets|Orgel|Chiptune|Ambient|Modular", 3},
    [P_DRIVE]       = {"drive", "Drive", "Drive & Chorus", "%", 0, 1, 0, 0, CURVE_LIN, "", 89},
    [P_CHORUS_MODE] = {"chorus_mode", "Chorus", "Drive & Chorus", "", 0, 3, 0, 1, CURVE_ENUM, "Aus|I|II|I+II", 95},
    [P_CHORUS_MIX]  = {"chorus_mix", "Chorus-Anteil", "Drive & Chorus", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 93},
    [P_DLY_TIME]    = {"dly_time", "Zeit", "Delay", "s", 0.02f, 0.75f, 0.3f, 0, CURVE_LOG, "", 30},
    [P_DLY_FB]      = {"dly_fb", "Feedback", "Delay", "%", 0, 0.9f, 0.35f, 0, CURVE_LIN, "", 31},
    [P_DLY_MIX]     = {"dly_mix", "Anteil", "Delay", "%", 0, 1, 0.2f, 0, CURVE_LIN, "", 94},
    [P_REV_SIZE]    = {"rev_size", "Raumgröße", "Hall", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 87},
    [P_REV_DAMP]    = {"rev_damp", "Dämpfung", "Hall", "%", 0, 1, 0.4f, 0, CURVE_LIN, "", 88},
    [P_REV_MIX]     = {"rev_mix", "Anteil", "Hall", "%", 0, 1, 0, 0, CURVE_LIN, "", 91},
    [P_VEL_SENS]    = {"vel_sens", "Velocity", "Master", "%", 0, 1, 0.7f, 0, CURVE_LIN, "", 85},
    [P_BEND_RANGE]  = {"bend_range", "Pitchbend-Bereich", "Master", "st", 0, 12, 2, 1, CURVE_LIN, "", 86},
    [P_VOLUME]      = {"volume", "Lautstärke", "Master", "%", 0, 1, 0.7f, 0, CURVE_LIN, "", 7},
};

static const param_def_t s_unused = {"", "", "", "", 0, 1, 0, 0, CURVE_LIN, "", -1};

static const engine_t *const s_engines[NUM_ENGINES] = { &eng_va, &eng_mono, &eng_acid, &eng_dco, &eng_fm, &eng_drum, &eng_str,
                                                        &eng_wt, &eng_macro, &eng_pluck, &eng_organ, &eng_chip, &eng_amb, &eng_mod };

void *synth_alloc(size_t n)
{
    void *p = buf_alloc_large(n);
    return p ? p : buf_alloc_small(n);
}

const char *synth_engine_name(int e) { return (e >= 0 && e < NUM_ENGINES) ? s_engines[e]->name : ""; }

const param_def_t *synth_param_def_for(int engine, int id)
{
    if (id < 0 || id >= NUM_PARAMS) return &s_unused;
    if (id < P_ENGINE_BASE) return &s_shared[id];
    if (engine < 0 || engine >= NUM_ENGINES) engine = 0;
    const param_def_t *d = &s_engines[engine]->defs[id - P_ENGINE_BASE];
    return d->name ? d : &s_unused;
}

/* ------------------------------------------------------------------------ */
/* Zustand                                                                   */
/* ------------------------------------------------------------------------ */
static volatile float    s_params[NUM_PARAMS];
static volatile uint32_t s_dirty[2];   /* 64-Bit-Maske als 2 x 32 Bit (atomar) */

static int      s_cur = -1;            /* aktive Engine im Audio-Task */
static float    s_bend;                /* -1..1 */
static float    s_mod;                 /* Modwheel 0..1 */
static bool     s_sustain;
static uint32_t s_sus[4];              /* vom Pedal gehaltene Noten */

static float   *s_dl, *s_dr;
static int      s_dlen, s_dw;
static float    s_dsmooth;   /* geglättete Delayzeit in Samples */

/* Effekte schlafen, solange nichts klingt: Zähler stiller Samples (Eingang und Ausklang unter FX_QUIET) */
#define FX_QUIET 1e-6f       /* -120 dB */
static int      s_ch_quiet, s_dly_quiet, s_rev_quiet;

/* Chorus (Juno-Stil): eine modulierte Verzögerung, links/rechts gegenphasig */
#define CH_LEN 1024
static float    s_ch[CH_LEN];
static int      s_chw;
static float    s_ch_ph;

/* Hall (Freeverb-Struktur: 8 Kammfilter + 4 Allpässe je Kanal) */
#define REV_COMBS  8
#define REV_APS    4
#define REV_SPREAD 23
typedef struct { float *buf; int len, lenH, idx; float store; } rcomb_t;   /* lenH: Länge im Modus „Sparsam“ */
typedef struct { float *buf; int len, lenH, idx; } rap_t;
static rcomb_t  s_cL[REV_COMBS], s_cR[REV_COMBS];
static rap_t    s_aL[REV_APS], s_aR[REV_APS];
static bool     s_rev_ok;
static int      s_rev_maxlen;  /* so lange muss der Ausklang still sein, bevor der Hall schläft */

/* Spielhilfen ------------------------------------------------------------ */
static synth_perf_t s_perf, s_perf_next;      /* s_perf gehört dem Audio-Task */
static volatile uint32_t s_perf_seq;          /* gerade = stabil (Seqlock) */
static uint32_t     s_perf_seen;
static float        s_pb[NUM_PARAMS], s_pb_next[NUM_PARAMS];   /* Sound B */
static volatile int s_pb_state;               /* 0 = nichts Neues, 1 = neue Werte, 2 = B aus */
static bool         s_pb_on;                  /* Sound B hat Werte */
static int          s_curB = -1;              /* Engine von Sound B im Audio-Task, -1 = aus */
static volatile float s_tempo = 120.f;
static void (*s_note_out)(uint8_t, uint8_t, uint8_t);
static volatile int8_t s_learn[128];
static volatile int s_learn_arm = -1, s_learn_event = -1;

/* Arpeggiator */
#define ARP_MAXN 16
static uint8_t  s_arp_n[ARP_MAXN], s_arp_v[ARP_MAXN], s_arp_cnt;   /* gehaltene Noten in Anschlagreihenfolge */
static uint8_t  s_arp_keys;          /* tatsächlich gedrückte Tasten (für Latch) */
static bool     s_arp_run;
static float    s_arp_phase, s_arp_gate_left;
static int      s_arp_idx, s_arp_dir = 1;
static uint8_t  s_arp_play[ARP_MAXN * 4], s_arp_play_cnt;   /* gerade klingende Arp-Noten */
static uint32_t s_arp_rng = 0x2468ACEu;

/* ------------------------------------------------------------------------ */
/* Parameter                                                                 */
/* ------------------------------------------------------------------------ */
static inline int cur_engine(void)
{
    int e = (int)s_params[P_ENGINE];
    return (e >= 0 && e < NUM_ENGINES) ? e : 0;
}

const param_def_t *synth_param_def(int id) { return synth_param_def_for(cur_engine(), id); }

static float clamp_param(const param_def_t *d, float v)
{
    if (!(v == v)) v = d->def;          /* NaN */
    if (v < d->min) v = d->min;
    if (v > d->max) v = d->max;
    if (d->step > 0) v = roundf(v / d->step) * d->step;
    return v;
}

static inline void mark(int id) { __atomic_fetch_or(&s_dirty[id >> 5], 1u << (id & 31), __ATOMIC_RELAXED); }

void synth_set_param(int id, float value)
{
    if (id < 0 || id >= NUM_PARAMS) return;
    if (id == P_ENGINE) {
        int e = (int)clamp_param(&s_shared[P_ENGINE], value);
        if (e != cur_engine()) {
            /* andere Engine: deren Parameter auf Standard, sonst hätten sie fremde Werte */
            for (int i = P_ENGINE_BASE; i < NUM_PARAMS; i++) s_params[i] = synth_param_def_for(e, i)->def;
            s_params[P_ENGINE] = (float)e;
            __atomic_fetch_or(&s_dirty[0], 0xFFFFFFFFu, __ATOMIC_RELAXED);
            __atomic_fetch_or(&s_dirty[1], 0xFFFFFFFFu, __ATOMIC_RELAXED);
            return;
        }
    }
    s_params[id] = clamp_param(synth_param_def(id), value);
    mark(id);
}

float synth_get_param(int id)
{
    return (id >= 0 && id < NUM_PARAMS) ? s_params[id] : 0.f;
}

void synth_set_param_cc(int id, uint8_t cc)
{
    if (id < 0 || id >= NUM_PARAMS) return;
    const param_def_t *d = synth_param_def(id);
    float n = (cc > 127 ? 127 : cc) / 127.f, v;
    switch (d->curve) {
    case CURVE_LOG:  v = d->min * powf(d->max / d->min, n); break;
    case CURVE_ENUM: v = d->min + floorf(n * (d->max - d->min + 1.f) * 0.999f); break;
    default:         v = d->min + n * (d->max - d->min); break;
    }
    synth_set_param(id, v);
}

void synth_get_all(float *dst)
{
    for (int i = 0; i < NUM_PARAMS; i++) dst[i] = s_params[i];
}

void synth_set_all(const float *src)
{
    /* P_ENGINE (Index 0) zuerst: legt fest, wie die übrigen Werte gelten */
    for (int i = 0; i < NUM_PARAMS; i++) synth_set_param(i, src[i]);
}

void synth_reset_defaults(void)
{
    for (int i = 0; i < NUM_PARAMS; i++)
        if (i != P_ENGINE) synth_set_param(i, synth_param_def(i)->def);
}

uint64_t synth_take_dirty(void)
{
    uint64_t lo = __atomic_exchange_n(&s_dirty[0], 0, __ATOMIC_ACQ_REL);
    uint64_t hi = __atomic_exchange_n(&s_dirty[1], 0, __ATOMIC_ACQ_REL);
    return lo | (hi << 32);
}

/* ------------------------------------------------------------------------ */
/* Spielhilfen: Einstellungen                                                */
/* ------------------------------------------------------------------------ */
void synth_perf_defaults(synth_perf_t *p)
{
    memset(p, 0, sizeof(*p));
    p->arp_mode = ARP_UP; p->arp_rate = ARP_R16; p->arp_oct = 1; p->arp_gate = 0.5f;
    p->layer_mode = LAYER_OFF; p->split = 60; p->layer_oct = 0; p->layer_level = 1.f;
}

void synth_set_perf(const synth_perf_t *in)
{
    synth_perf_t p = *in;
    if (p.arp_mode >= ARP_MODES) p.arp_mode = ARP_UP;
    if (p.arp_rate >= ARP_RATES) p.arp_rate = ARP_R16;
    if (p.arp_oct < 1) p.arp_oct = 1;
    if (p.arp_oct > 4) p.arp_oct = 4;
    if (!(p.arp_gate >= 0.05f)) p.arp_gate = 0.05f;
    if (p.arp_gate > 1.f) p.arp_gate = 1.f;
    if (p.layer_mode > LAYER_SPLIT) p.layer_mode = LAYER_OFF;
    if (p.split > 127) p.split = 127;
    if (p.layer_oct < -3) p.layer_oct = -3;
    if (p.layer_oct > 3) p.layer_oct = 3;
    if (!(p.layer_level >= 0.f)) p.layer_level = 0.f;
    if (p.layer_level > 1.5f) p.layer_level = 1.5f;
    __atomic_fetch_add(&s_perf_seq, 1, __ATOMIC_ACQ_REL);   /* ungerade: wird geschrieben */
    s_perf_next = p;
    __atomic_fetch_add(&s_perf_seq, 1, __ATOMIC_ACQ_REL);
}

void synth_get_perf(synth_perf_t *p)
{
    uint32_t a;
    do { a = __atomic_load_n(&s_perf_seq, __ATOMIC_ACQUIRE); *p = s_perf_next; }
    while ((a & 1) || a != __atomic_load_n(&s_perf_seq, __ATOMIC_ACQUIRE));
}

void synth_set_layer_params(const float *v)
{
    for (int i = 0; i < 50 && __atomic_load_n(&s_pb_state, __ATOMIC_ACQUIRE) != 0; i++) SYNTH_YIELD();   /* vorige Übergabe abwarten */
    if (v) memcpy(s_pb_next, v, sizeof(s_pb_next));
    __atomic_store_n(&s_pb_state, v ? 1 : 2, __ATOMIC_RELEASE);
}

bool synth_try_set_layer_params(const float *v)
{
    if (__atomic_load_n(&s_pb_state, __ATOMIC_ACQUIRE) != 0) return false;
    if (v) memcpy(s_pb_next, v, sizeof(s_pb_next));
    __atomic_store_n(&s_pb_state, v ? 1 : 2, __ATOMIC_RELEASE);
    return true;
}

int  synth_layer_engine(void) { return s_curB; }
void synth_set_tempo(float bpm) { if (bpm >= 20.f && bpm <= 400.f) s_tempo = bpm; }

static volatile bool s_fx_off, s_rev_hold, s_rev_lite;
static bool          s_fx_was_off;   /* gehört dem Audio-Task */
static float         s_rev_prevL, s_rev_prevR;   /* Hall „Sparsam“: letzter Wert für die Interpolation */

static void reverb_clear(void)
{
    if (!s_rev_ok) return;
    for (int i = 0; i < REV_COMBS; i++) {
        memset(s_cL[i].buf, 0, s_cL[i].len * sizeof(float)); s_cL[i].store = 0.f; s_cL[i].idx = 0;
        memset(s_cR[i].buf, 0, s_cR[i].len * sizeof(float)); s_cR[i].store = 0.f; s_cR[i].idx = 0;
    }
    for (int i = 0; i < REV_APS; i++) {
        memset(s_aL[i].buf, 0, s_aL[i].len * sizeof(float)); s_aL[i].idx = 0;
        memset(s_aR[i].buf, 0, s_aR[i].len * sizeof(float)); s_aR[i].idx = 0;
    }
    s_rev_prevL = s_rev_prevR = 0.f;
}

bool synth_fx_off(void) { return s_fx_off; }
void synth_set_fx_off(bool off)
{
    if (off == s_fx_off) return;
    if (off) { s_fx_off = true; return; }
    /* Wiedereinschalten: erst die Puffer leeren (der Audio-Task fasst sie nicht an, solange s_fx_off gilt),
     * sonst klängen Reste von vor dem Ausschalten nach */
    SYNTH_YIELD(); SYNTH_YIELD();
    if (s_dlen) { memset(s_dl, 0, s_dlen * sizeof(float)); memset(s_dr, 0, s_dlen * sizeof(float)); }
    memset(s_ch, 0, sizeof(s_ch));
    reverb_clear();
    s_fx_off = false;
}

bool synth_reverb_lite(void) { return s_rev_lite; }
void synth_set_reverb_lite(bool lite)
{
    if (lite == s_rev_lite) return;
    s_rev_hold = true;               /* Audio-Task lässt den Hall aus, während die Puffer umgestellt werden */
    SYNTH_YIELD(); SYNTH_YIELD();
    reverb_clear();
    s_rev_lite = lite;
    s_rev_hold = false;
}
int  synth_voice_limit(void) { return g_vlimit; }
void synth_set_voice_limit(int n)
{
    if (n < 0 || n > SYNTH_MAX_VOICES) n = 0;
    g_vlimit = n;
    g_hq = (n == 1 || n == 2);
}
void synth_set_note_out(void (*fn)(uint8_t, uint8_t, uint8_t)) { s_note_out = fn; }

void synth_learn_arm(int param) { s_learn_arm = (param >= 0 && param < NUM_PARAMS) ? param : -1; }
int  synth_learn_armed(void) { return s_learn_arm; }
void synth_learn_set(uint8_t cc, int param) { if (cc < 128) s_learn[cc] = (int8_t)((param >= 0 && param < NUM_PARAMS) ? param : -1); }
int  synth_learn_get(uint8_t cc) { return cc < 128 ? s_learn[cc] : -1; }
int  synth_learn_take_event(void) { return __atomic_exchange_n(&s_learn_event, -1, __ATOMIC_ACQ_REL); }

/* ------------------------------------------------------------------------ */
/* MIDI-Eingang                                                              */
/* ------------------------------------------------------------------------ */
void synth_midi(uint8_t status, uint8_t d1, uint8_t d2)
{
    midi_ev_t e = { status, (uint8_t)(d1 & 0x7F), (uint8_t)(d2 & 0x7F) };
    q_send(&e);
}

void synth_panic(void) { synth_midi(0xB0, 120, 0); }

/* ------------------------------------------------------------------------ */
/* Noten an Sound A und B verteilen (Layer/Split)                            */
/* ------------------------------------------------------------------------ */
static const float *s_pa_cur, *s_pb_cur;   /* Parameter des laufenden Blocks */

static inline int b_note(int n)
{
    n += 12 * s_perf.layer_oct;
    return n < 0 ? -1 : n > 127 ? -1 : n;
}

static void voice_on(uint8_t n, uint8_t v)
{
    const engine_t *a = s_engines[s_cur];
    bool b = s_curB >= 0 && s_perf.layer_mode != LAYER_OFF;
    bool to_a = !b || s_perf.layer_mode == LAYER_LAYER || n >= s_perf.split;
    bool to_b = b && (s_perf.layer_mode == LAYER_LAYER || n < s_perf.split);
    if (to_a) a->note_on(n, v, s_pa_cur);
    if (to_b) { int m = b_note(n); if (m >= 0) s_engines[s_curB]->note_on((uint8_t)m, v, s_pb_cur); }
}

static void voice_off(uint8_t n)
{
    s_engines[s_cur]->note_off(n, s_pa_cur);
    if (s_curB >= 0) { int m = b_note(n); if (m >= 0) s_engines[s_curB]->note_off((uint8_t)m, s_pb_cur); }
}

/* Engine-Wechsel: die alte Engine klingt FADE_LEN Samples lang aus, statt hart abzubrechen (Knacken) */
#define FADE_LEN 480                       /* 10 ms */
static int   s_fade = -1, s_fade_left;     /* ausklingende Engine, -1 = keine */
static float s_pfade[NUM_PARAMS];          /* ihre letzten Parameter */
static float s_plast[NUM_PARAMS];          /* Parameter des letzten Blocks */

static void fade_stop(void)
{
    if (s_fade >= 0 && s_fade != s_cur && s_fade != s_curB) s_engines[s_fade]->kill();
    s_fade = -1;
}

static void all_engines(int what)   /* 0 = kill, 1 = release_all */
{
    if (!what) fade_stop();
    const engine_t *a = s_engines[s_cur];
    if (what) a->release_all(); else a->kill();
    if (s_curB >= 0) { if (what) s_engines[s_curB]->release_all(); else s_engines[s_curB]->kill(); }
}

/* ------------------------------------------------------------------------ */
/* Arpeggiator                                                               */
/* ------------------------------------------------------------------------ */
static void arp_release_playing(void)
{
    for (int i = 0; i < s_arp_play_cnt; i++) {
        voice_off(s_arp_play[i]);
        if (s_note_out) s_note_out(0x80, s_arp_play[i], 0);
    }
    s_arp_play_cnt = 0;
}

static void arp_stop(void)
{
    arp_release_playing();
    s_arp_cnt = 0; s_arp_keys = 0; s_arp_run = false; s_arp_idx = 0; s_arp_dir = 1;
}

static void arp_key(uint8_t n, uint8_t v)
{
    if (v) {
        if (s_perf.arp_latch && s_arp_keys == 0) s_arp_cnt = 0;   /* neuer Griff nach dem Loslassen ersetzt den gehaltenen */
        s_arp_keys++;
        for (int i = 0; i < s_arp_cnt; i++) if (s_arp_n[i] == n) { s_arp_v[i] = v; return; }
        if (s_arp_cnt < ARP_MAXN) { s_arp_n[s_arp_cnt] = n; s_arp_v[s_arp_cnt] = v; s_arp_cnt++; }
        if (!s_arp_run) { s_arp_run = true; s_arp_phase = 1.f; s_arp_idx = 0; s_arp_dir = 1; }   /* sofort loslegen */
    } else {
        if (s_arp_keys) s_arp_keys--;
        if (s_perf.arp_latch) return;
        for (int i = 0; i < s_arp_cnt; i++)
            if (s_arp_n[i] == n) { memmove(&s_arp_n[i], &s_arp_n[i + 1], s_arp_cnt - i - 1); memmove(&s_arp_v[i], &s_arp_v[i + 1], s_arp_cnt - i - 1); s_arp_cnt--; break; }
        if (!s_arp_cnt) { arp_release_playing(); s_arp_run = false; }
    }
}

static void arp_step(void)
{
    arp_release_playing();
    int cnt = s_arp_cnt;
    if (!cnt) { s_arp_run = false; return; }
    uint8_t srt[ARP_MAXN], vel[ARP_MAXN];
    memcpy(srt, s_arp_n, cnt); memcpy(vel, s_arp_v, cnt);
    if (s_perf.arp_mode != ARP_ORDER)            /* aufsteigend sortieren */
        for (int i = 1; i < cnt; i++)
            for (int j = i; j > 0 && srt[j - 1] > srt[j]; j--) {
                uint8_t t = srt[j]; srt[j] = srt[j - 1]; srt[j - 1] = t;
                t = vel[j]; vel[j] = vel[j - 1]; vel[j - 1] = t;
            }
    int oct = s_perf.arp_oct, total = cnt * oct;
    if (s_perf.arp_mode == ARP_CHORD) {
        int o = s_arp_idx % oct;
        for (int i = 0; i < cnt; i++) {
            int n = srt[i] + 12 * o;
            if (n > 127) continue;
            voice_on((uint8_t)n, vel[i]);
            if (s_note_out) s_note_out(0x90, (uint8_t)n, vel[i]);
            s_arp_play[s_arp_play_cnt++] = (uint8_t)n;
        }
        s_arp_idx = (s_arp_idx + 1) % oct;
        return;
    }
    int k;
    switch (s_perf.arp_mode) {
    case ARP_DOWN:   k = total - 1 - (s_arp_idx % total); s_arp_idx = (s_arp_idx + 1) % total; break;
    case ARP_UPDOWN:
        if (total < 2) { k = 0; break; }
        if (s_arp_idx >= total) s_arp_idx = total - 1;
        k = s_arp_idx;
        if (s_arp_idx + s_arp_dir >= total || s_arp_idx + s_arp_dir < 0) s_arp_dir = -s_arp_dir;
        s_arp_idx += s_arp_dir;
        break;
    case ARP_RANDOM:
        /* xorshift; denselben Ton nicht direkt wiederholen */
        do {
            s_arp_rng ^= s_arp_rng << 13; s_arp_rng ^= s_arp_rng >> 17; s_arp_rng ^= s_arp_rng << 5;
            k = (int)(s_arp_rng % (uint32_t)total);
        } while (total > 1 && k == s_arp_dir + 1000);
        s_arp_dir = k - 1000;
        break;
    default:         k = s_arp_idx % total; s_arp_idx = (s_arp_idx + 1) % total; break;
    }
    int n = srt[k % cnt] + 12 * (k / cnt);
    if (n > 127) n -= 12 * ((n - 116) / 12 + 1);
    voice_on((uint8_t)n, vel[k % cnt]);
    if (s_note_out) s_note_out(0x90, (uint8_t)n, vel[k % cnt]);
    s_arp_play[s_arp_play_cnt++] = (uint8_t)n;
}

/* Fortschreiben um `frames` Samples (im Audio-Task, vor dem Rendern) */
static void arp_tick(int frames)
{
    if (!s_arp_run) return;
    static const float beats[ARP_RATES] = {1.f, 0.5f, 1.f / 3.f, 0.25f, 1.f / 6.f, 0.125f};
    float step = SR * 60.f / s_tempo * beats[s_perf.arp_rate];
    float inc = frames / step;
    if (s_arp_play_cnt && s_arp_gate_left > 0.f) {
        s_arp_gate_left -= inc;
        if (s_arp_gate_left <= 0.f) arp_release_playing();
    }
    s_arp_phase += inc;
    if (s_arp_phase >= 1.f) {
        s_arp_phase -= floorf(s_arp_phase);
        arp_step();
        s_arp_gate_left = s_perf.arp_gate >= 0.99f ? 0.f : s_perf.arp_gate;   /* 100 % = gebunden bis zum nächsten Schritt */
    }
}

/* ------------------------------------------------------------------------ */
/* MIDI-Ereignisse                                                           */
/* ------------------------------------------------------------------------ */
static void handle_cc(uint8_t cc, uint8_t val)
{
    /* MIDI-Learn: der nächste CC (außer Bank/Sustain/Notfall) wird dem gewählten Parameter zugeordnet */
    if (s_learn_arm >= 0 && cc != 0 && cc != 32 && cc != 64 && cc < 120) {
        int prm = s_learn_arm;
        for (int i = 0; i < 128; i++) if (s_learn[i] == prm) s_learn[i] = -1;   /* ein CC je Parameter */
        s_learn[cc] = (int8_t)prm;
        s_learn_arm = -1;
        s_learn_event = cc | (prm << 8);
    }
    if (cc < 120 && cc != 64 && s_learn[cc] >= 0) { synth_set_param_cc(s_learn[cc], val); return; }
    switch (cc) {
    case 1:   s_mod = val / 127.f; return;
    case 64:
        s_sustain = val >= 64;
        if (!s_sustain) {
            for (int n = 0; n < 128; n++)
                if (s_sus[n >> 5] & (1u << (n & 31))) voice_off((uint8_t)n);
            memset(s_sus, 0, sizeof(s_sus));
        }
        return;
    case 120: /* All Sound Off: sofort stumm */
        arp_stop();
        all_engines(0);
        s_sustain = false;
        memset(s_sus, 0, sizeof(s_sus));
        return;
    case 123: /* All Notes Off */
        arp_stop();
        all_engines(1);
        s_sustain = false;
        memset(s_sus, 0, sizeof(s_sus));
        return;
    default:
        break;
    }
    int e = cur_engine();
    for (int i = 0; i < NUM_PARAMS; i++) {
        int8_t c = synth_param_def_for(e, i)->cc;
        if (c == (int8_t)cc) synth_set_param_cc(i, val);
    }
}

static void process_events(void)
{
    midi_ev_t e;
    while (q_recv(&e)) {
        uint8_t n = e.d1;
        switch (e.st & 0xF0) {
        case 0x90:
            if (e.d2) {
                if (s_perf.arp_on) { arp_key(n, e.d2); break; }
                s_sus[n >> 5] &= ~(1u << (n & 31));
                voice_on(n, e.d2);
                break;
            }
            /* Note-On mit Velocity 0 = Note-Off */
            __attribute__((fallthrough));
        case 0x80:
            if (s_perf.arp_on) { arp_key(n, 0); break; }
            if (s_sustain) s_sus[n >> 5] |= 1u << (n & 31);
            else voice_off(n);
            break;
        case 0xB0: handle_cc(e.d1, e.d2); break;
        case 0xE0: s_bend = (float)(((int)e.d2 << 7 | e.d1) - 8192) / 8192.f; break;
        default: break;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* Effekte                                                                   */
/* ------------------------------------------------------------------------ */
/* Hall blockweise: jeder Filter rechnet CTRL_DIV Samples am Stück, Index und Zustand bleiben in Registern */
static inline void rev_comb_blk(rcomb_t *c, const float *in, float *acc, int n, int len, float fb, float d1, float d2)
{
    float *buf = c->buf, st = c->store;
    int idx = c->idx;
    for (int i = 0; i < n; i++) {
        float out = buf[idx];
        st = out * d2 + st * d1;
        buf[idx] = in[i] + st * fb;
        if (++idx >= len) idx = 0;
        acc[i] += out;
    }
    c->idx = idx; c->store = st;
}

static inline void rev_ap_blk(rap_t *a, float *x, int n, int len)
{
    float *buf = a->buf;
    int idx = a->idx;
    for (int i = 0; i < n; i++) {
        float b = buf[idx];
        buf[idx] = x[i] + b * 0.5f;
        if (++idx >= len) idx = 0;
        x[i] = b - x[i];
    }
    a->idx = idx;
}

static inline float delay_read(const float *buf, int len, int w, float d)
{
    float rp = (float)w - d;
    if (rp < 0.f) rp += (float)len;
    int i0 = (int)rp;
    /* Rundung: w - d knapp unter 0 ergibt nach +len genau len -> zurück in den Puffer */
    if (i0 >= len) { i0 -= len; rp -= (float)len; }
    if (i0 < 0) { i0 = 0; rp = 0.f; }
    int i1 = i0 + 1;
    if (i1 >= len) i1 = 0;
    float f = rp - (float)i0;
    return buf[i0] + (buf[i1] - buf[i0]) * f;
}

static void reverb_init(void)
{
    static const int comb_len[REV_COMBS] = {1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617};
    static const int ap_len[REV_APS] = {556, 441, 341, 225};
    const float scale = SR / 44100.f;
    int total = 0;
    for (int i = 0; i < REV_COMBS; i++) total += 2 * (int)((comb_len[i] + REV_SPREAD) * scale);
    for (int i = 0; i < REV_APS; i++) total += 2 * (int)((ap_len[i] + REV_SPREAD) * scale);
    float *mem = buf_alloc_large(total * sizeof(float));
    if (!mem) { s_rev_ok = false; return; }          /* ohne PSRAM kein Hall */
    for (int i = 0; i < REV_COMBS; i++) {
        s_cL[i] = (rcomb_t){ mem, (int)(comb_len[i] * scale), 0, 0, 0 };                mem += s_cL[i].len;
        s_cR[i] = (rcomb_t){ mem, (int)((comb_len[i] + REV_SPREAD) * scale), 0, 0, 0 }; mem += s_cR[i].len;
        s_cL[i].lenH = s_cL[i].len / 2; s_cR[i].lenH = s_cR[i].len / 2;
    }
    for (int i = 0; i < REV_APS; i++) {
        s_aL[i] = (rap_t){ mem, (int)(ap_len[i] * scale), 0, 0 };                mem += s_aL[i].len;
        s_aR[i] = (rap_t){ mem, (int)((ap_len[i] + REV_SPREAD) * scale), 0, 0 }; mem += s_aR[i].len;
        s_aL[i].lenH = s_aL[i].len / 2; s_aR[i].lenH = s_aR[i].len / 2;
    }
    s_rev_maxlen = s_cR[REV_COMBS - 1].len;   /* längster Kammfilter plus alle Allpässe hintereinander */
    for (int i = 0; i < REV_APS; i++) s_rev_maxlen += s_aR[i].len;
    s_rev_ok = true;
}

/* ------------------------------------------------------------------------ */
/* Init                                                                      */
/* ------------------------------------------------------------------------ */
void synth_init(void)
{
    for (int i = 0; i <= SINE_N; i++) g_sine[i] = sinf(2.f * PI_F * (float)i / SINE_N);
    for (int i = 0; i <= SCLIP_N + 1; i++) {   /* Sättigungskurve 0..3 (+1 Punkt Reserve), siehe softclip() */
        float x = 3.f * (float)i / SCLIP_N;
        g_sclip[i] = x >= 3.f ? 1.f : x * (27.f + x * x) / (27.f + 9.f * x * x);
    }
    for (int i = 0; i < NUM_PARAMS; i++) s_params[i] = synth_param_def_for(0, i)->def;
    s_dirty[0] = s_dirty[1] = 0;
    q_create();

    /* Delay-Puffer: bevorzugt PSRAM (0,8 s), sonst kürzer im internen RAM */
    int want = (int)(0.8f * SR);
    s_dl = buf_alloc_large(want * sizeof(float));
    s_dr = s_dl ? buf_alloc_large(want * sizeof(float)) : NULL;
    if (!s_dl || !s_dr) {
        want = (int)(0.25f * SR);
        s_dl = buf_alloc_small(want * sizeof(float));
        s_dr = buf_alloc_small(want * sizeof(float));
    }
    s_dlen = (s_dl && s_dr) ? want : 0;
    s_dw = 0;
    s_dsmooth = s_shared[P_DLY_TIME].def * SR;
    memset(s_ch, 0, sizeof(s_ch));
    reverb_init();
    for (int e = 0; e < NUM_ENGINES; e++) if (s_engines[e]->init) s_engines[e]->init();
    for (int i = 0; i < 128; i++) s_learn[i] = -1;
    synth_perf_defaults(&s_perf);
    s_perf_next = s_perf;
    s_curB = -1; s_pb_on = false; s_pb_state = 0;
    s_cur = 0;
    s_engines[0]->reset();
    SYNTH_LOGI("Synth bereit: %d Engines, Delay-Puffer %.2f s, Hall %s", NUM_ENGINES, s_dlen / SR,
               s_rev_ok ? "aktiv" : "nicht verfügbar (kein PSRAM)");
}

int synth_active_voices(void)
{
    int n = (s_cur >= 0) ? s_engines[s_cur]->active() : 0;
    int b = s_curB;
    if (b >= 0 && b != s_cur) n += s_engines[b]->active();
    return n;
}

/* ------------------------------------------------------------------------ */
/* Render                                                                    */
/* ------------------------------------------------------------------------ */
#ifdef SYNTH_HOST
/* PC-Test: zählt ungültige Werte (NaN/unendlich) im Ausgang */
static unsigned s_host_bad;
unsigned synth_host_bad(void) { unsigned n = s_host_bad; s_host_bad = 0; return n; }
/* PC-Test: welche Effekte gerade rechnen (Bit 0 Chorus, 1 Delay, 2 Hall) */
int synth_host_fx_awake(void)
{
    return (s_ch_quiet <= CH_LEN) | (s_dly_quiet < s_dlen) << 1 | (s_rev_quiet < s_rev_maxlen) << 2;
}
#endif

/* Rechenzeit je Teil in CPU-Takten, für die Lastanzeige */
static uint32_t s_cyc[SYNTH_LOAD_N];
void synth_take_load(uint32_t *cyc)
{
    for (int i = 0; i < SYNTH_LOAD_N; i++) { cyc[i] = s_cyc[i]; s_cyc[i] = 0; }
}

/* Sound B (Layer/Split) an den aktuellen Stand anpassen; im Audio-Task */
static void layer_update(void)
{
    int st = __atomic_load_n(&s_pb_state, __ATOMIC_ACQUIRE);
    if (st == 1) { memcpy(s_pb, s_pb_next, sizeof(s_pb)); s_pb_on = true; }
    else if (st == 2) s_pb_on = false;
    if (st) __atomic_store_n(&s_pb_state, 0, __ATOMIC_RELEASE);
    int want = -1;
    if (s_pb_on && s_perf.layer_mode != LAYER_OFF) {
        int e = (int)s_pb[P_ENGINE];
        if (e >= 0 && e < NUM_ENGINES && e != s_cur) want = e;   /* dieselbe Engine kann nicht zweimal laufen */
    }
    if (want >= 0 && want == s_fade) fade_stop();
    if (want != s_curB) {
        if (s_curB >= 0 && s_curB != s_cur) s_engines[s_curB]->kill();
        s_curB = want;
        if (want >= 0) s_engines[want]->reset();
    }
}

DSP_HOT void synth_render_dry(synth_dry_t *d, int frames)
{
    if (frames > SYNTH_DRY_MAX) frames = SYNTH_DRY_MAX;
    d->frames = frames;
    /* Spielhilfen übernehmen (Seqlock: nur einen stabilen Stand) */
    uint32_t sq = __atomic_load_n(&s_perf_seq, __ATOMIC_ACQUIRE);
    if (!(sq & 1) && sq != s_perf_seen) {
        synth_perf_t np = s_perf_next;
        if (sq == __atomic_load_n(&s_perf_seq, __ATOMIC_ACQUIRE)) {
            bool arp_was = s_perf.arp_on;
            uint8_t lm = s_perf.layer_mode;
            int8_t lo = s_perf.layer_oct;
            uint8_t spl = s_perf.split;
            if (arp_was && (!np.arp_on || (s_perf.arp_latch && !np.arp_latch))) arp_stop();
            if (lm != np.layer_mode || lo != np.layer_oct || spl != np.split || (!arp_was && np.arp_on))
                all_engines(1);   /* hängende Noten vermeiden */
            s_perf = np;
            s_perf_seen = sq;
        }
    }

    /* Engine gewechselt? Alte klingt kurz aus (s_fade), neue startet frisch */
    int e = cur_engine();
    if (e != s_cur) {
        fade_stop();
        if (s_cur != s_curB && s_cur != e) {
            if (s_engines[s_cur]->active()) {
                s_fade = s_cur; s_fade_left = FADE_LEN;
                memcpy(s_pfade, s_plast, sizeof(s_pfade));
            } else {
                s_engines[s_cur]->kill();
            }
        }
        if (e == s_curB) s_curB = -1;            /* B lief auf dieser Engine: B aus, A übernimmt */
        s_cur = e;
        s_engines[e]->reset();
        s_sustain = false;
        memset(s_sus, 0, sizeof(s_sus));
    }
    layer_update();
    const engine_t *eng = s_engines[s_cur];
    const engine_t *engB = s_curB >= 0 ? s_engines[s_curB] : NULL;

    float p[NUM_PARAMS];
    for (int i = 0; i < NUM_PARAMS; i++) p[i] = s_params[i];
    s_pa_cur = p; s_pb_cur = s_pb;
    process_events();
    for (int i = 0; i < NUM_PARAMS; i++) p[i] = s_params[i];   /* CCs aus den Events übernehmen */
    if ((int)p[P_ENGINE] != s_cur) p[P_ENGINE] = (float)s_cur; /* Wechsel erst im nächsten Block */
    engB = s_curB >= 0 ? s_engines[s_curB] : NULL;
    if (engB) {
        synth_ctx_t cb = { .bend = s_bend * s_pb[P_BEND_RANGE], .mod = s_mod, .tempo = s_tempo };
        engB->prepare(s_pb, &cb);
    }
    const float lvlB = s_perf.layer_level;

    synth_ctx_t ctx = { .bend = s_bend * p[P_BEND_RANGE], .mod = s_mod, .tempo = s_tempo };
    eng->prepare(p, &ctx);
    memcpy(s_plast, p, sizeof(s_plast));
    const engine_t *engF = s_fade >= 0 ? s_engines[s_fade] : NULL;
    if (engF) {
        synth_ctx_t cf = { .bend = s_bend * s_pfade[P_BEND_RANGE], .mod = s_mod, .tempo = s_tempo };
        engF->prepare(s_pfade, &cf);
    }

    memcpy(d->p, p, sizeof(d->p));

    for (int base = 0; base < frames; base += CTRL_DIV) {
        float mono[CTRL_DIV] = {0};
        if (s_perf.arp_on) arp_tick(CTRL_DIV);
        uint32_t c0 = SYNTH_CYC();
        eng->block(mono);
        if (engB) {
            float mb[CTRL_DIV] = {0};
            engB->block(mb);
            for (int i = 0; i < CTRL_DIV; i++) mono[i] += mb[i] * lvlB;
        }
        if (engF && s_fade >= 0) {
            float mf[CTRL_DIV] = {0};
            engF->block(mf);
            for (int i = 0; i < CTRL_DIV; i++) {
                mono[i] += mf[i] * ((float)s_fade_left * (1.f / FADE_LEN));
                if (s_fade_left > 0) s_fade_left--;
            }
            if (s_fade_left <= 0) { fade_stop(); engF = NULL; }
        }
        s_cyc[SYNTH_LOAD_ENGINE] += SYNTH_CYC() - c0;
        memcpy(d->mono + base, mono, sizeof(mono));
    }
}

/* Effekte und Ausgang (Chorus, Delay, Hall, Lautstärke, Begrenzer) für einen mit synth_render_dry()
 * gerechneten Block. Kann auf dem anderen Kern laufen, während schon der nächste trockene Block entsteht. */
DSP_HOT void synth_render_fx(const synth_dry_t *d, int16_t *out)
{
    const float *p = d->p;
    const int frames = d->frames;
    const float fb = p[P_DLY_FB], dmix = p[P_DLY_MIX];
    const float vol = p[P_VOLUME] * p[P_VOLUME];               /* annähernd logarithmisch */
    float dtarget = p[P_DLY_TIME] * SR;
    if (dtarget > s_dlen - 2) dtarget = (float)(s_dlen - 2);

    /* Chorus-Modi wie beim Juno-60: I langsam, II schneller, I+II schnell und flach */
    static const float ch_rate[4]  = {0.f, 0.513f, 0.863f, 9.75f};
    static const float ch_depth[4] = {0.f, 1.85f, 1.85f, 0.3f};   /* ms */
    const int   ch_mode = (int)p[P_CHORUS_MODE];
    const float ch_mix = p[P_CHORUS_MIX];
    const float ch_inc = ch_rate[ch_mode & 3] / SR;
    const float ch_center = 3.5f * SR / 1000.f, ch_dep = ch_depth[ch_mode & 3] * SR / 1000.f;
    const float ch_norm = 1.f / (1.f + 0.5f * ch_mix);

    /* Hall-Koeffizienten (Freeverb) */
    const float rev_mix = s_rev_ok ? p[P_REV_MIX] : 0.f;
    const float rev_fb = 0.7f + 0.28f * p[P_REV_SIZE];
    const float rev_d1 = 0.4f * p[P_REV_DAMP], rev_d2 = 1.f - rev_d1;

    const bool fx_off = s_fx_off;
    if (s_fx_was_off && !fx_off) {   /* Puffer sind geleert: Effekte schlafen, bis etwas klingt */
        s_ch_quiet = CH_LEN + 1; s_dly_quiet = s_dlen; s_rev_quiet = s_rev_maxlen;
    }
    s_fx_was_off = fx_off;

    for (int base = 0; base < frames; base += CTRL_DIV) {
        const float *mono = d->mono + base;
        uint32_t c1 = SYNTH_CYC();

        float L[CTRL_DIV], R[CTRL_DIV], in[CTRL_DIV], pk = 0.f;
        for (int i = 0; i < CTRL_DIV; i++) {
            float x = mono[i] * 0.45f, a = fabsf(x);
            in[i] = L[i] = R[i] = x;
            if (a > pk) pk = a;
        }
        const bool quiet = pk < FX_QUIET;   /* Eingang still (oder ungültig) */

        /* Chorus: Mono → Stereo. Schläft, wenn der Eingang länger als der Puffer still ist. */
        if (ch_mode && !fx_off) {
            s_ch_quiet = quiet ? s_ch_quiet + CTRL_DIV : 0;
            if (s_ch_quiet <= CH_LEN && ch_mix <= 0.f) {
                /* Anteil 0: nicht hörbar, nur den Eingang mitschreiben (wie beim Delay), LFO läuft weiter */
                for (int i = 0; i < CTRL_DIV; i++) {
                    s_ch[s_chw] = in[i];
                    if (++s_chw >= CH_LEN) s_chw = 0;
                    s_ch_ph += ch_inc;
                    if (s_ch_ph >= 1.f) s_ch_ph -= 1.f;
                }
            } else if (s_ch_quiet <= CH_LEN) {
                for (int i = 0; i < CTRL_DIV; i++) {
                    s_ch[s_chw] = in[i];
                    s_ch_ph += ch_inc;
                    if (s_ch_ph >= 1.f) s_ch_ph -= 1.f;
                    float tr = 2.f * fabsf(2.f * s_ch_ph - 1.f) - 1.f;
                    float wl = delay_read(s_ch, CH_LEN, s_chw, ch_center + ch_dep * tr);
                    float wr = delay_read(s_ch, CH_LEN, s_chw, ch_center - ch_dep * tr);
                    if (++s_chw >= CH_LEN) s_chw = 0;
                    L[i] = (in[i] + ch_mix * wl) * ch_norm;
                    R[i] = (in[i] + ch_mix * wr) * ch_norm;
                }
            } else {
                for (int i = 0; i < CTRL_DIV; i++) {   /* LFO läuft weiter */
                    s_ch_ph += ch_inc;
                    if (s_ch_ph >= 1.f) s_ch_ph -= 1.f;
                }
            }
        }
        uint32_t c2 = SYNTH_CYC();
        s_cyc[SYNTH_LOAD_CHORUS] += c2 - c1;

        /* Delay (Stereo-Ping-Pong). Schläft, wenn Eingang und Echos einen ganzen Pufferumlauf still sind.
         * Bei Anteil 0 wird nur der Eingang mitgeschrieben (ohne Lesen und Rückkopplung), damit beim
         * Aufdrehen gleich die letzten Töne nachklingen statt Reste von früher. */
        if (!quiet) s_dly_quiet = 0;
        if (s_dlen && !fx_off && s_dly_quiet < s_dlen) {
            if (dmix > 0.f) {
                float opk = 0.f;
                for (int i = 0; i < CTRL_DIV; i++) {
                    s_dsmooth += (dtarget - s_dsmooth) * 0.0005f;
                    float dl = delay_read(s_dl, s_dlen, s_dw, s_dsmooth);
                    float dr = delay_read(s_dr, s_dlen, s_dw, s_dsmooth);
                    s_dl[s_dw] = 0.5f * (L[i] + R[i]) + dr * fb + 1e-20f;   /* Offset verhindert Denormals */
                    s_dr[s_dw] = dl * fb;
                    if (++s_dw >= s_dlen) s_dw = 0;
                    L[i] += dl * dmix;
                    R[i] += dr * dmix;
                    float a = fabsf(dl) + fabsf(dr);
                    if (a > opk) opk = a;
                }
                s_dly_quiet = (quiet && opk < FX_QUIET) ? s_dly_quiet + CTRL_DIV : 0;
            } else {
                for (int i = 0; i < CTRL_DIV; i++) {
                    s_dsmooth += (dtarget - s_dsmooth) * 0.0005f;
                    s_dl[s_dw] = 0.5f * (L[i] + R[i]) + 1e-20f;
                    s_dr[s_dw] = 0.f;
                    if (++s_dw >= s_dlen) s_dw = 0;
                }
                s_dly_quiet = quiet ? s_dly_quiet + CTRL_DIV : 0;
            }
        } else {
            for (int i = 0; i < CTRL_DIV; i++) s_dsmooth += (dtarget - s_dsmooth) * 0.0005f;   /* Zeit gleitet weiter */
        }
        uint32_t c3 = SYNTH_CYC();
        s_cyc[SYNTH_LOAD_DELAY] += c3 - c2;

        /* Hall. Schläft, wenn Eingang und Ausklang länger als der längste Puffer still sind. */
        if (rev_mix > 0.f && !fx_off && !s_rev_hold) {
            float rp = 0.f;
            for (int i = 0; i < CTRL_DIV; i++) { float a = fabsf(L[i]) + fabsf(R[i]); if (a > rp) rp = a; }
            if (rp >= FX_QUIET) s_rev_quiet = 0;
            if (s_rev_quiet < s_rev_maxlen) {
                float rl[CTRL_DIV] = {0}, rr[CTRL_DIV] = {0}, opk = 0.f;
                const float m3 = rev_mix * 3.f;
                if (!s_rev_lite) {
                    float rin[CTRL_DIV];
                    for (int i = 0; i < CTRL_DIV; i++) rin[i] = (L[i] + R[i]) * 0.015f + 1e-20f;
                    for (int c = 0; c < REV_COMBS; c++) {
                        rev_comb_blk(&s_cL[c], rin, rl, CTRL_DIV, s_cL[c].len, rev_fb, rev_d1, rev_d2);
                        rev_comb_blk(&s_cR[c], rin, rr, CTRL_DIV, s_cR[c].len, rev_fb, rev_d1, rev_d2);
                    }
                    for (int c = 0; c < REV_APS; c++) {
                        rev_ap_blk(&s_aL[c], rl, CTRL_DIV, s_aL[c].len);
                        rev_ap_blk(&s_aR[c], rr, CTRL_DIV, s_aR[c].len);
                    }
                    for (int i = 0; i < CTRL_DIV; i++) {
                        L[i] += rl[i] * m3;
                        R[i] += rr[i] * m3;
                        float a = fabsf(rl[i]) + fabsf(rr[i]);
                        if (a > opk) opk = a;
                    }
                } else {
                    /* Sparsam: halbe Abtastrate (halbe Pufferlängen = gleiche Zeiten), Dämpfung entsprechend
                     * angepasst; Eingang paarweise gemittelt, Ausgang linear zurück auf volle Rate */
                    enum { NH = CTRL_DIV / 2 };
                    float rin[NH];
                    for (int j = 0; j < NH; j++)
                        rin[j] = (L[2 * j] + R[2 * j] + L[2 * j + 1] + R[2 * j + 1]) * 0.0075f + 1e-20f;
                    const float d1h = rev_d1 * rev_d1, d2h = 1.f - d1h, fbh = rev_fb;
                    for (int c = 0; c < REV_COMBS; c++) {
                        rev_comb_blk(&s_cL[c], rin, rl, NH, s_cL[c].lenH, fbh, d1h, d2h);
                        rev_comb_blk(&s_cR[c], rin, rr, NH, s_cR[c].lenH, fbh, d1h, d2h);
                    }
                    for (int c = 0; c < REV_APS; c++) {
                        rev_ap_blk(&s_aL[c], rl, NH, s_aL[c].lenH);
                        rev_ap_blk(&s_aR[c], rr, NH, s_aR[c].lenH);
                    }
                    for (int j = 0; j < NH; j++) {
                        float l0 = 0.5f * (s_rev_prevL + rl[j]), r0 = 0.5f * (s_rev_prevR + rr[j]);
                        L[2 * j] += l0 * m3;      R[2 * j] += r0 * m3;
                        L[2 * j + 1] += rl[j] * m3; R[2 * j + 1] += rr[j] * m3;
                        s_rev_prevL = rl[j]; s_rev_prevR = rr[j];
                        float a = fabsf(rl[j]) + fabsf(rr[j]);
                        if (a > opk) opk = a;
                    }
                }
                s_rev_quiet = (rp < FX_QUIET && opk < FX_QUIET) ? s_rev_quiet + CTRL_DIV : 0;
            }
        }
        s_cyc[SYNTH_LOAD_REVERB] += SYNTH_CYC() - c3;

        for (int i = 0; i < CTRL_DIV; i++) {
#ifdef SYNTH_HOST
            if (!(L[i] == L[i]) || !(R[i] == R[i]) || fabsf(L[i]) > 1e6f) s_host_bad++;
#endif
            out[(base + i) * 2]     = (int16_t)(softclip(L[i] * vol) * 32767.f);
            out[(base + i) * 2 + 1] = (int16_t)(softclip(R[i] * vol) * 32767.f);
        }
    }
}

void synth_render(int16_t *out, int frames)
{
    static synth_dry_t d;
    while (frames > 0) {
        int n = frames > SYNTH_DRY_MAX ? SYNTH_DRY_MAX : frames;
        synth_render_dry(&d, n);
        synth_render_fx(&d, out);
        out += 2 * n; frames -= n;
    }
}
