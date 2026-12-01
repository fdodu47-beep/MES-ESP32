/*
 * ESP32 USB Synth - Klangerzeugung (siehe synth.h)
 *
 * Steuerrate: Hüllkurven, LFO, Tonhöhe und Filterkoeffizienten werden alle
 * CTRL_DIV Samples (= 3 kHz) neu berechnet, die Amplitude wird dazwischen
 * linear interpoliert. Das spart Rechenzeit ohne hörbares "Zipper"-Rauschen.
 */
#include <math.h>
#include <string.h>
#include "synth.h"

#ifdef SYNTH_HOST
/* ---- PC-Test-Build: einfache Ersatzfunktionen ------------------------ */
#include <stdlib.h>
#define SYNTH_LOGI(...) ((void)0)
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

#define SR        ((float)SYNTH_SAMPLE_RATE)
#define CTRL_DIV  16
#define CTRL_RATE (SR / CTRL_DIV)
#define PI_F      3.14159265358979f
#define SINE_N    1024

/* ------------------------------------------------------------------------ */
/* Parameter-Tabelle                                                         */
/* name, label, group, unit, min, max, def, step, curve, options, cc        */
/* ------------------------------------------------------------------------ */
const param_def_t g_param_defs[NUM_PARAMS] = {
    [P_OSC1_WAVE]  = {"osc1_wave", "Osc 1", "Oszillatoren", "", 0, 3, 0, 1, CURVE_ENUM, "Saw|Square|Tri|Sine", 14},
    [P_OSC2_WAVE]  = {"osc2_wave", "Osc 2", "Oszillatoren", "", 0, 3, 0, 1, CURVE_ENUM, "Saw|Square|Tri|Sine", 15},
    [P_OSC2_SEMI]  = {"osc2_semi", "Osc 2 Transponierung", "Oszillatoren", "st", -24, 24, 0, 1, CURVE_LIN, "", 16},
    [P_OSC2_FINE]  = {"osc2_fine", "Osc 2 Verstimmung", "Oszillatoren", "ct", -50, 50, 7, 1, CURVE_LIN, "", 17},
    [P_OSC_MIX]    = {"osc_mix", "Mix Osc 1 / 2", "Oszillatoren", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 18},
    [P_PW]         = {"pw", "Pulsbreite", "Oszillatoren", "%", 0.05f, 0.95f, 0.5f, 0, CURVE_LIN, "", 19},
    [P_NOISE]      = {"noise", "Rauschen", "Oszillatoren", "%", 0, 1, 0, 0, CURVE_LIN, "", 20},

    [P_FLT_TYPE]   = {"flt_type", "Typ", "Filter", "", 0, 2, 0, 1, CURVE_ENUM, "Lowpass|Bandpass|Highpass", 21},
    [P_CUTOFF]     = {"cutoff", "Cutoff", "Filter", "Hz", 30, 18000, 1800, 0, CURVE_LOG, "", 74},
    [P_RESO]       = {"reso", "Resonanz", "Filter", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 71},
    [P_FLT_ENV]    = {"flt_env", "Hüllkurve → Cutoff", "Filter", "oct", -5, 5, 2.5f, 0, CURVE_LIN, "", 22},
    [P_KEYTRACK]   = {"keytrack", "Keytracking", "Filter", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 23},

    [P_FENV_A]     = {"fenv_a", "Attack", "Filter-Hüllkurve", "s", 0.001f, 5, 0.005f, 0, CURVE_LOG, "", 24},
    [P_FENV_D]     = {"fenv_d", "Decay", "Filter-Hüllkurve", "s", 0.001f, 5, 0.4f, 0, CURVE_LOG, "", 25},
    [P_FENV_S]     = {"fenv_s", "Sustain", "Filter-Hüllkurve", "%", 0, 1, 0.2f, 0, CURVE_LIN, "", 26},
    [P_FENV_R]     = {"fenv_r", "Release", "Filter-Hüllkurve", "s", 0.001f, 5, 0.4f, 0, CURVE_LOG, "", 27},

    [P_AENV_A]     = {"aenv_a", "Attack", "Amp-Hüllkurve", "s", 0.001f, 5, 0.005f, 0, CURVE_LOG, "", 73},
    [P_AENV_D]     = {"aenv_d", "Decay", "Amp-Hüllkurve", "s", 0.001f, 5, 0.3f, 0, CURVE_LOG, "", 75},
    [P_AENV_S]     = {"aenv_s", "Sustain", "Amp-Hüllkurve", "%", 0, 1, 0.7f, 0, CURVE_LIN, "", 79},
    [P_AENV_R]     = {"aenv_r", "Release", "Amp-Hüllkurve", "s", 0.001f, 5, 0.35f, 0, CURVE_LOG, "", 72},

    [P_LFO_RATE]   = {"lfo_rate", "Rate", "LFO", "Hz", 0.05f, 20, 5, 0, CURVE_LOG, "", 76},
    [P_LFO_WAVE]   = {"lfo_wave", "Form", "LFO", "", 0, 3, 0, 1, CURVE_ENUM, "Sine|Tri|Saw|Square", 28},
    [P_LFO_PITCH]  = {"lfo_pitch", "LFO → Tonhöhe", "LFO", "st", 0, 2, 0, 0, CURVE_LIN, "", 77},
    [P_LFO_FILTER] = {"lfo_filter", "LFO → Cutoff", "LFO", "oct", 0, 4, 0, 0, CURVE_LIN, "", 29},

    [P_DLY_TIME]   = {"dly_time", "Zeit", "Delay", "s", 0.02f, 0.75f, 0.3f, 0, CURVE_LOG, "", 30},
    [P_DLY_FB]     = {"dly_fb", "Feedback", "Delay", "%", 0, 0.9f, 0.35f, 0, CURVE_LIN, "", 31},
    [P_DLY_MIX]    = {"dly_mix", "Anteil", "Delay", "%", 0, 1, 0.2f, 0, CURVE_LIN, "", 94},

    [P_DRIVE]       = {"drive", "Drive (vor Filter)", "Drive & Chorus", "%", 0, 1, 0, 0, CURVE_LIN, "", 89},
    [P_CHORUS_MODE] = {"chorus_mode", "Chorus", "Drive & Chorus", "", 0, 3, 0, 1, CURVE_ENUM, "Aus|I|II|I+II", 95},
    [P_CHORUS_MIX]  = {"chorus_mix", "Chorus-Anteil", "Drive & Chorus", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 93},

    [P_REV_SIZE]   = {"rev_size", "Raumgröße", "Hall", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 87},
    [P_REV_DAMP]   = {"rev_damp", "Dämpfung", "Hall", "%", 0, 1, 0.4f, 0, CURVE_LIN, "", 88},
    [P_REV_MIX]    = {"rev_mix", "Anteil", "Hall", "%", 0, 1, 0, 0, CURVE_LIN, "", 91},

    [P_VEL_SENS]   = {"vel_sens", "Velocity", "Master", "%", 0, 1, 0.7f, 0, CURVE_LIN, "", 85},
    [P_BEND_RANGE] = {"bend_range", "Pitchbend-Bereich", "Master", "st", 0, 12, 2, 1, CURVE_LIN, "", 86},
    [P_VOLUME]     = {"volume", "Lautstärke", "Master", "%", 0, 1, 0.7f, 0, CURVE_LIN, "", 7},
};

/* ------------------------------------------------------------------------ */
/* Zustand                                                                   */
/* ------------------------------------------------------------------------ */
enum { ENV_IDLE = 0, ENV_ATTACK, ENV_DECAY, ENV_RELEASE };

typedef struct { uint8_t stage; float level; } env_t;

typedef struct {
    bool     active, held, sustained;
    uint8_t  note;
    float    velgain;
    uint32_t age;
    float    ph1, ph2, dt1, dt2, idt1, idt2;
    float    ic1, ic2, a1, a2, a3;
    float    amp;
    env_t    aenv, fenv;
} voice_t;

static volatile float    s_params[NUM_PARAMS];
static volatile uint32_t s_dirty[2];   /* 64-Bit-Maske als 2 x 32 Bit (atomar) */

static voice_t  s_v[SYNTH_MAX_VOICES];
static float    s_sine[SINE_N + 1];
static uint32_t s_age, s_noise = 0x12345678u;
static float    s_bend;      /* -1..1 */
static float    s_mod;       /* Modwheel 0..1 */
static bool     s_sustain;
static float    s_lfo_ph;

static float   *s_dl, *s_dr;
static int      s_dlen, s_dw;
static float    s_dsmooth;   /* geglättete Delayzeit in Samples */

/* Chorus (Juno-Stil): eine modulierte Verzögerung, links/rechts gegenphasig */
#define CH_LEN 1024
static float    s_ch[CH_LEN];
static int      s_chw;
static float    s_ch_ph;

/* Hall (Freeverb-Struktur: 8 Kammfilter + 4 Allpässe je Kanal) */
#define REV_COMBS  8
#define REV_APS    4
#define REV_SPREAD 23
typedef struct { float *buf; int len, idx; float store; } rcomb_t;
typedef struct { float *buf; int len, idx; } rap_t;
static rcomb_t  s_cL[REV_COMBS], s_cR[REV_COMBS];
static rap_t    s_aL[REV_APS], s_aR[REV_APS];
static bool     s_rev_ok;

/* ------------------------------------------------------------------------ */
/* Parameter                                                                 */
/* ------------------------------------------------------------------------ */
static float clamp_param(int id, float v)
{
    const param_def_t *d = &g_param_defs[id];
    if (!(v == v)) v = d->def;          /* NaN */
    if (v < d->min) v = d->min;
    if (v > d->max) v = d->max;
    if (d->step > 0) v = roundf(v / d->step) * d->step;
    return v;
}

void synth_set_param(int id, float value)
{
    if (id < 0 || id >= NUM_PARAMS) return;
    s_params[id] = clamp_param(id, value);
    __atomic_fetch_or(&s_dirty[id >> 5], 1u << (id & 31), __ATOMIC_RELAXED);
}

float synth_get_param(int id)
{
    return (id >= 0 && id < NUM_PARAMS) ? s_params[id] : 0.f;
}

void synth_set_param_cc(int id, uint8_t cc)
{
    if (id < 0 || id >= NUM_PARAMS) return;
    const param_def_t *d = &g_param_defs[id];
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
    for (int i = 0; i < NUM_PARAMS; i++) synth_set_param(i, src[i]);
}

void synth_reset_defaults(void)
{
    for (int i = 0; i < NUM_PARAMS; i++) synth_set_param(i, g_param_defs[i].def);
}

uint64_t synth_take_dirty(void)
{
    uint64_t lo = __atomic_exchange_n(&s_dirty[0], 0, __ATOMIC_ACQ_REL);
    uint64_t hi = __atomic_exchange_n(&s_dirty[1], 0, __ATOMIC_ACQ_REL);
    return lo | (hi << 32);
}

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
/* DSP-Bausteine                                                             */
/* ------------------------------------------------------------------------ */
static inline float sine_lu(float t)
{
    float x = t * SINE_N;
    int i = (int)x;
    float f = x - (float)i;
    i &= SINE_N - 1;
    return s_sine[i] + (s_sine[i + 1] - s_sine[i]) * f;
}

static inline float rnd(void)
{
    s_noise = s_noise * 1664525u + 1013904223u;
    return (float)(int32_t)s_noise * 4.6566129e-10f;
}

/* PolyBLEP: glättet die Sprungstelle bei t=0 (bandbegrenzte Saw/Square) */
static inline float polyblep(float t, float dt, float idt)
{
    if (t < dt) { t *= idt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) * idt; return t * t + t + t + 1.f; }
    return 0.f;
}

static inline float osc(int w, float t, float dt, float idt, float pw)
{
    switch (w) {
    case 0:  return 2.f * t - 1.f - polyblep(t, dt, idt);
    case 1: {
        float v = t < pw ? 1.f : -1.f;
        float t2 = t + 1.f - pw;
        if (t2 >= 1.f) t2 -= 1.f;
        return v + polyblep(t, dt, idt) - polyblep(t2, dt, idt);
    }
    case 2:  return 4.f * fabsf(t - 0.5f) - 1.f;
    default: return sine_lu(t);
    }
}

static inline float env_coef(float seconds)
{
    if (seconds < 0.0005f) seconds = 0.0005f;
    return 1.f - expf(-1.f / (seconds * CTRL_RATE));
}

static void env_tick(env_t *e, float ca, float cd, float sus, float cr)
{
    switch (e->stage) {
    case ENV_ATTACK:
        e->level += (1.2f - e->level) * ca;
        if (e->level >= 1.f) { e->level = 1.f; e->stage = ENV_DECAY; }
        break;
    case ENV_DECAY:
        e->level += (sus - e->level) * cd;
        break;
    case ENV_RELEASE:
        e->level -= e->level * cr;
        if (e->level < 0.0003f) { e->level = 0.f; e->stage = ENV_IDLE; }
        break;
    default:
        break;
    }
}

static inline float rev_comb(rcomb_t *c, float in, float fb, float d1, float d2)
{
    float out = c->buf[c->idx];
    c->store = out * d2 + c->store * d1;
    c->buf[c->idx] = in + c->store * fb;
    if (++c->idx >= c->len) c->idx = 0;
    return out;
}

static inline float rev_ap(rap_t *a, float in)
{
    float b = a->buf[a->idx];
    a->buf[a->idx] = in + b * 0.5f;
    if (++a->idx >= a->len) a->idx = 0;
    return b - in;
}

static inline float delay_read(const float *buf, int len, int w, float d)
{
    float rp = (float)w - d;
    if (rp < 0.f) rp += (float)len;
    int i0 = (int)rp, i1 = i0 + 1;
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
        s_cL[i] = (rcomb_t){ mem, (int)(comb_len[i] * scale), 0, 0 };                mem += s_cL[i].len;
        s_cR[i] = (rcomb_t){ mem, (int)((comb_len[i] + REV_SPREAD) * scale), 0, 0 }; mem += s_cR[i].len;
    }
    for (int i = 0; i < REV_APS; i++) {
        s_aL[i] = (rap_t){ mem, (int)(ap_len[i] * scale), 0 };                mem += s_aL[i].len;
        s_aR[i] = (rap_t){ mem, (int)((ap_len[i] + REV_SPREAD) * scale), 0 }; mem += s_aR[i].len;
    }
    s_rev_ok = true;
}

static inline float softclip(float x)
{
    if (x > 3.f) return 1.f;
    if (x < -3.f) return -1.f;
    return x * (27.f + x * x) / (27.f + 9.f * x * x);
}

/* ------------------------------------------------------------------------ */
/* Stimmenverwaltung                                                         */
/* ------------------------------------------------------------------------ */
static void voice_release(voice_t *v)
{
    v->held = false;
    v->sustained = false;
    v->aenv.stage = ENV_RELEASE;
    v->fenv.stage = ENV_RELEASE;
}

static void note_on(uint8_t note, uint8_t vel, const float *p)
{
    int idx = -1;
    for (int i = 0; i < SYNTH_MAX_VOICES && idx < 0; i++)
        if (s_v[i].active && s_v[i].note == note) idx = i;          /* gleiche Note neu anschlagen */
    for (int i = 0; i < SYNTH_MAX_VOICES && idx < 0; i++)
        if (!s_v[i].active) idx = i;                                /* freie Stimme */
    if (idx < 0) {                                                  /* leiseste ausklingende Stimme */
        float best = 2.f;
        for (int i = 0; i < SYNTH_MAX_VOICES; i++)
            if (s_v[i].aenv.stage == ENV_RELEASE && s_v[i].aenv.level < best) { best = s_v[i].aenv.level; idx = i; }
    }
    if (idx < 0) {                                                  /* älteste Stimme */
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < SYNTH_MAX_VOICES; i++)
            if (s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }

    voice_t *v = &s_v[idx];
    if (!v->active) {
        memset(v, 0, sizeof(*v));
        v->ph2 = (float)(s_noise >> 8) * (1.f / 16777216.f);         /* zufällige Phase Osc 2 */
        rnd();
    }
    v->active = true;
    v->held = true;
    v->sustained = false;
    v->note = note;
    v->age = ++s_age;
    float vs = p[P_VEL_SENS];
    v->velgain = (1.f - vs) + vs * ((float)vel / 127.f);
    v->aenv.stage = ENV_ATTACK;   /* Neustart vom aktuellen Pegel: kein Knacken */
    v->fenv.stage = ENV_ATTACK;
}

static void note_off(uint8_t note)
{
    for (int i = 0; i < SYNTH_MAX_VOICES; i++) {
        voice_t *v = &s_v[i];
        if (!v->active || !v->held || v->note != note) continue;
        if (s_sustain) { v->held = false; v->sustained = true; }
        else voice_release(v);
    }
}

static void handle_cc(uint8_t cc, uint8_t val)
{
    switch (cc) {
    case 1:   s_mod = val / 127.f; return;
    case 64:
        s_sustain = val >= 64;
        if (!s_sustain)
            for (int i = 0; i < SYNTH_MAX_VOICES; i++)
                if (s_v[i].active && s_v[i].sustained) voice_release(&s_v[i]);
        return;
    case 120: /* All Sound Off: sofort stumm */
        for (int i = 0; i < SYNTH_MAX_VOICES; i++) s_v[i].active = false;
        s_sustain = false;
        return;
    case 123: /* All Notes Off */
        for (int i = 0; i < SYNTH_MAX_VOICES; i++) if (s_v[i].active) voice_release(&s_v[i]);
        s_sustain = false;
        return;
    default:
        break;
    }
    for (int i = 0; i < NUM_PARAMS; i++)
        if (g_param_defs[i].cc == (int8_t)cc) synth_set_param_cc(i, val);
}

static void process_events(const float *p)
{
    midi_ev_t e;
    while (q_recv(&e)) {
        switch (e.st & 0xF0) {
        case 0x90: if (e.d2) note_on(e.d1, e.d2, p); else note_off(e.d1); break;
        case 0x80: note_off(e.d1); break;
        case 0xB0: handle_cc(e.d1, e.d2); break;
        case 0xE0: s_bend = (float)(((int)e.d2 << 7 | e.d1) - 8192) / 8192.f; break;
        default: break;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* Init                                                                      */
/* ------------------------------------------------------------------------ */
void synth_init(void)
{
    for (int i = 0; i <= SINE_N; i++) s_sine[i] = sinf(2.f * PI_F * (float)i / SINE_N);
    for (int i = 0; i < NUM_PARAMS; i++) s_params[i] = g_param_defs[i].def;
    s_dirty[0] = s_dirty[1] = 0;
    memset(s_v, 0, sizeof(s_v));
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
    s_dsmooth = g_param_defs[P_DLY_TIME].def * SR;
    memset(s_ch, 0, sizeof(s_ch));
    reverb_init();
    SYNTH_LOGI("Synth bereit: %d Stimmen, Delay-Puffer %.2f s, Hall %s", SYNTH_MAX_VOICES, s_dlen / SR,
               s_rev_ok ? "aktiv" : "nicht verfügbar (kein PSRAM)");
}

int synth_active_voices(void)
{
    int n = 0;
    for (int i = 0; i < SYNTH_MAX_VOICES; i++) n += s_v[i].active;
    return n;
}

/* ------------------------------------------------------------------------ */
/* Render                                                                    */
/* ------------------------------------------------------------------------ */
void synth_render(int16_t *out, int frames)
{
    float p[NUM_PARAMS];
    for (int i = 0; i < NUM_PARAMS; i++) p[i] = s_params[i];
    process_events(p);
    for (int i = 0; i < NUM_PARAMS; i++) p[i] = s_params[i];   /* CCs aus den Events übernehmen */

    const int   w1 = (int)p[P_OSC1_WAVE], w2 = (int)p[P_OSC2_WAVE], ft = (int)p[P_FLT_TYPE];
    /* Zeiten = tatsächliche Dauer: Attack bis Spitze, Decay/Release bis ca. -43 dB */
    const float ca = env_coef(p[P_AENV_A] * (1.f / 1.8f)), cd = env_coef(p[P_AENV_D] * 0.2f), cr = env_coef(p[P_AENV_R] * 0.2f);
    const float fa = env_coef(p[P_FENV_A] * (1.f / 1.8f)), fd = env_coef(p[P_FENV_D] * 0.2f), fr = env_coef(p[P_FENV_R] * 0.2f);
    const float ratio2 = exp2f((p[P_OSC2_SEMI] + p[P_OSC2_FINE] * 0.01f) / 12.f);
    const float mix2 = p[P_OSC_MIX], mix1 = 1.f - mix2, pw = p[P_PW], noise = p[P_NOISE];
    const float k = 2.f - 1.9f * p[P_RESO];                    /* SVF-Dämpfung */
    const float lfo_pitch = p[P_LFO_PITCH] + s_mod * 0.5f;     /* Modwheel = Vibrato */
    const float fb = p[P_DLY_FB], dmix = p[P_DLY_MIX];
    const float vol = p[P_VOLUME] * p[P_VOLUME];               /* annähernd logarithmisch */
    float dtarget = p[P_DLY_TIME] * SR;

    /* Drive: Sättigung vor dem Filter, Pegel grob ausgeglichen */
    const float drive = p[P_DRIVE];
    const float drv_pre = 1.f + drive * 8.f, drv_post = 1.f / (1.f + drive * 2.5f);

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
    if (dtarget > s_dlen - 2) dtarget = (float)(s_dlen - 2);

    for (int base = 0; base < frames; base += CTRL_DIV) {
        /* --- LFO --- */
        s_lfo_ph += p[P_LFO_RATE] / CTRL_RATE;
        if (s_lfo_ph >= 1.f) s_lfo_ph -= 1.f;
        float lfo;
        switch ((int)p[P_LFO_WAVE]) {
        case 0:  lfo = sine_lu(s_lfo_ph); break;
        case 1:  lfo = 1.f - 4.f * fabsf(s_lfo_ph - 0.5f); break;
        case 2:  lfo = 2.f * s_lfo_ph - 1.f; break;
        default: lfo = s_lfo_ph < 0.5f ? 1.f : -1.f; break;
        }
        const float pitch_mod = s_bend * p[P_BEND_RANGE] + lfo * lfo_pitch;

        float mono[CTRL_DIV] = {0};

        for (int vi = 0; vi < SYNTH_MAX_VOICES; vi++) {
            voice_t *v = &s_v[vi];
            if (!v->active) continue;

            env_tick(&v->aenv, ca, cd, p[P_AENV_S], cr);
            env_tick(&v->fenv, fa, fd, p[P_FENV_S], fr);
            if (v->aenv.stage == ENV_IDLE) { v->active = false; continue; }

            /* Tonhöhe */
            float f1 = 440.f * exp2f(((float)v->note - 69.f + pitch_mod) / 12.f);
            float f2 = f1 * ratio2;
            float dt1 = fminf(f1 / SR, 0.45f), dt2 = fminf(f2 / SR, 0.45f);
            float idt1 = 1.f / dt1, idt2 = 1.f / dt2;

            /* Filter (TPT/ZDF State Variable Filter, Zavalishin/Simper) */
            float fc = p[P_CUTOFF] * exp2f(p[P_FLT_ENV] * v->fenv.level
                                           + p[P_LFO_FILTER] * lfo
                                           + p[P_KEYTRACK] * ((float)v->note - 60.f) / 12.f);
            if (fc < 20.f) fc = 20.f;
            if (fc > 0.45f * SR) fc = 0.45f * SR;
            float g  = tanf(PI_F * fc / SR);
            float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;

            float target = v->aenv.level * v->velgain;
            float astep = (target - v->amp) * (1.f / CTRL_DIV);

            float ph1 = v->ph1, ph2 = v->ph2, ic1 = v->ic1, ic2 = v->ic2, amp = v->amp;
            for (int i = 0; i < CTRL_DIV; i++) {
                float x = mix1 * osc(w1, ph1, dt1, idt1, pw) + mix2 * osc(w2, ph2, dt2, idt2, pw);
                if (noise > 0.f) x += noise * rnd();
                if (drive > 0.f) x = softclip(x * drv_pre) * drv_post;
                ph1 += dt1; if (ph1 >= 1.f) ph1 -= 1.f;
                ph2 += dt2; if (ph2 >= 1.f) ph2 -= 1.f;

                float v3 = x - ic2;
                float v1 = a1 * ic1 + a2 * v3;
                float v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = 2.f * v1 - ic1;
                ic2 = 2.f * v2 - ic2;
                float y = (ft == 0) ? v2 : (ft == 1) ? v1 * k : x - k * v1 - v2;

                amp += astep;
                mono[i] += y * amp;
            }
            v->ph1 = ph1; v->ph2 = ph2; v->ic1 = ic1; v->ic2 = ic2; v->amp = amp;
        }

        /* --- Delay (Stereo-Ping-Pong) + Ausgabe --- */
        for (int i = 0; i < CTRL_DIV; i++) {
            float in = mono[i] * 0.45f, L = in, R = in;

            /* Chorus: Mono → Stereo */
            if (ch_mode) {
                s_ch[s_chw] = in;
                s_ch_ph += ch_inc;
                if (s_ch_ph >= 1.f) s_ch_ph -= 1.f;
                float tri = 2.f * fabsf(2.f * s_ch_ph - 1.f) - 1.f;
                float wl = delay_read(s_ch, CH_LEN, s_chw, ch_center + ch_dep * tri);
                float wr = delay_read(s_ch, CH_LEN, s_chw, ch_center - ch_dep * tri);
                if (++s_chw >= CH_LEN) s_chw = 0;
                L = (in + ch_mix * wl) * ch_norm;
                R = (in + ch_mix * wr) * ch_norm;
            }

            /* Delay (Stereo-Ping-Pong) */
            if (s_dlen) {
                s_dsmooth += (dtarget - s_dsmooth) * 0.0005f;
                float dl = delay_read(s_dl, s_dlen, s_dw, s_dsmooth);
                float dr = delay_read(s_dr, s_dlen, s_dw, s_dsmooth);
                s_dl[s_dw] = 0.5f * (L + R) + dr * fb + 1e-20f;   /* Offset verhindert Denormals */
                s_dr[s_dw] = dl * fb;
                if (++s_dw >= s_dlen) s_dw = 0;
                L += dl * dmix;
                R += dr * dmix;
            }

            /* Hall */
            if (rev_mix > 0.f) {
                float rin = (L + R) * 0.015f + 1e-20f, rl = 0.f, rr = 0.f;
                for (int c = 0; c < REV_COMBS; c++) {
                    rl += rev_comb(&s_cL[c], rin, rev_fb, rev_d1, rev_d2);
                    rr += rev_comb(&s_cR[c], rin, rev_fb, rev_d1, rev_d2);
                }
                for (int c = 0; c < REV_APS; c++) {
                    rl = rev_ap(&s_aL[c], rl);
                    rr = rev_ap(&s_aR[c], rr);
                }
                L += rl * rev_mix * 3.f;
                R += rr * rev_mix * 3.f;
            }

            L = softclip(L * vol);
            R = softclip(R * vol);
            out[(base + i) * 2]     = (int16_t)(L * 32767.f);
            out[(base + i) * 2 + 1] = (int16_t)(R * 32767.f);
        }
    }
}
