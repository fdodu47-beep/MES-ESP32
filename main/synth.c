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
#define SYNTH_NOW_US() 0u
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
#include "esp_timer.h"
#define SYNTH_NOW_US() ((uint32_t)esp_timer_get_time())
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
uint32_t g_noise = 0x12345678u;

/* ------------------------------------------------------------------------ */
/* Gemeinsame Parameter                                                      */
/* name, label, group, unit, min, max, def, step, curve, options, cc        */
/* ------------------------------------------------------------------------ */
static const param_def_t s_shared[P_ENGINE_BASE] = {
    [P_ENGINE]      = {"engine", "Engine", "Klangerzeugung", "", 0, NUM_ENGINES - 1, 0, 1, CURVE_ENUM,
                       "Poly VA|Mono 3-OSC|Acid Bass|Poly DCO|FM 4-OP|Drums|String Machine|Wavetable|Macro Osc|Saiten & Mallets|Orgel|Chiptune|Ambient", 3},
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
                                                        &eng_wt, &eng_macro, &eng_pluck, &eng_organ, &eng_chip, &eng_amb };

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
/* MIDI-Eingang                                                              */
/* ------------------------------------------------------------------------ */
void synth_midi(uint8_t status, uint8_t d1, uint8_t d2)
{
    midi_ev_t e = { status, (uint8_t)(d1 & 0x7F), (uint8_t)(d2 & 0x7F) };
    q_send(&e);
}

void synth_panic(void) { synth_midi(0xB0, 120, 0); }

static void handle_cc(const engine_t *eng, uint8_t cc, uint8_t val, const float *p)
{
    switch (cc) {
    case 1:   s_mod = val / 127.f; return;
    case 64:
        s_sustain = val >= 64;
        if (!s_sustain) {
            for (int n = 0; n < 128; n++)
                if (s_sus[n >> 5] & (1u << (n & 31))) eng->note_off((uint8_t)n, p);
            memset(s_sus, 0, sizeof(s_sus));
        }
        return;
    case 120: /* All Sound Off: sofort stumm */
        eng->kill();
        s_sustain = false;
        memset(s_sus, 0, sizeof(s_sus));
        return;
    case 123: /* All Notes Off */
        eng->release_all();
        s_sustain = false;
        memset(s_sus, 0, sizeof(s_sus));
        return;
    default:
        break;
    }
    int e = cur_engine();
    for (int i = 0; i < NUM_PARAMS; i++)
        if (synth_param_def_for(e, i)->cc == (int8_t)cc) synth_set_param_cc(i, val);
}

static void process_events(const engine_t *eng, const float *p)
{
    midi_ev_t e;
    while (q_recv(&e)) {
        uint8_t n = e.d1;
        switch (e.st & 0xF0) {
        case 0x90:
            if (e.d2) {
                s_sus[n >> 5] &= ~(1u << (n & 31));
                eng->note_on(n, e.d2, p);
                break;
            }
            /* Note-On mit Velocity 0 = Note-Off */
            __attribute__((fallthrough));
        case 0x80:
            if (s_sustain) s_sus[n >> 5] |= 1u << (n & 31);
            else eng->note_off(n, p);
            break;
        case 0xB0: handle_cc(eng, e.d1, e.d2, p); break;
        case 0xE0: s_bend = (float)(((int)e.d2 << 7 | e.d1) - 8192) / 8192.f; break;
        default: break;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* Effekte                                                                   */
/* ------------------------------------------------------------------------ */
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
        s_cL[i] = (rcomb_t){ mem, (int)(comb_len[i] * scale), 0, 0 };                mem += s_cL[i].len;
        s_cR[i] = (rcomb_t){ mem, (int)((comb_len[i] + REV_SPREAD) * scale), 0, 0 }; mem += s_cR[i].len;
    }
    for (int i = 0; i < REV_APS; i++) {
        s_aL[i] = (rap_t){ mem, (int)(ap_len[i] * scale), 0 };                mem += s_aL[i].len;
        s_aR[i] = (rap_t){ mem, (int)((ap_len[i] + REV_SPREAD) * scale), 0 }; mem += s_aR[i].len;
    }
    s_rev_ok = true;
}

/* ------------------------------------------------------------------------ */
/* Init                                                                      */
/* ------------------------------------------------------------------------ */
void synth_init(void)
{
    for (int i = 0; i <= SINE_N; i++) g_sine[i] = sinf(2.f * PI_F * (float)i / SINE_N);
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
    s_cur = 0;
    s_engines[0]->reset();
    SYNTH_LOGI("Synth bereit: %d Engines, Delay-Puffer %.2f s, Hall %s", NUM_ENGINES, s_dlen / SR,
               s_rev_ok ? "aktiv" : "nicht verfügbar (kein PSRAM)");
}

int synth_active_voices(void)
{
    return (s_cur >= 0) ? s_engines[s_cur]->active() : 0;
}

/* ------------------------------------------------------------------------ */
/* Render                                                                    */
/* ------------------------------------------------------------------------ */
#ifdef SYNTH_HOST
/* PC-Test: zählt ungültige Werte (NaN/unendlich) im Ausgang */
static unsigned s_host_bad;
unsigned synth_host_bad(void) { unsigned n = s_host_bad; s_host_bad = 0; return n; }
#endif

/* Rechenzeit der Engine (ohne Effekte), für die Lastanzeige */
static uint32_t s_eng_us;
uint32_t synth_take_engine_us(void) { uint32_t t = s_eng_us; s_eng_us = 0; return t; }

void synth_render(int16_t *out, int frames)
{
    /* Engine gewechselt? Alte sofort stumm, neue frisch starten */
    int e = cur_engine();
    if (e != s_cur) {
        s_engines[s_cur]->kill();
        s_cur = e;
        s_engines[e]->reset();
        s_sustain = false;
        memset(s_sus, 0, sizeof(s_sus));
    }
    const engine_t *eng = s_engines[s_cur];

    float p[NUM_PARAMS];
    for (int i = 0; i < NUM_PARAMS; i++) p[i] = s_params[i];
    process_events(eng, p);
    for (int i = 0; i < NUM_PARAMS; i++) p[i] = s_params[i];   /* CCs aus den Events übernehmen */
    if ((int)p[P_ENGINE] != s_cur) p[P_ENGINE] = (float)s_cur; /* Wechsel erst im nächsten Block */

    synth_ctx_t ctx = { .bend = s_bend * p[P_BEND_RANGE], .mod = s_mod };
    eng->prepare(p, &ctx);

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

    for (int base = 0; base < frames; base += CTRL_DIV) {
        float mono[CTRL_DIV] = {0};
        uint32_t t0 = SYNTH_NOW_US();
        eng->block(mono);
        s_eng_us += SYNTH_NOW_US() - t0;

        for (int i = 0; i < CTRL_DIV; i++) {
            float in = mono[i] * 0.45f, L = in, R = in;

            /* Chorus: Mono → Stereo */
            if (ch_mode) {
                s_ch[s_chw] = in;
                s_ch_ph += ch_inc;
                if (s_ch_ph >= 1.f) s_ch_ph -= 1.f;
                float tr = 2.f * fabsf(2.f * s_ch_ph - 1.f) - 1.f;
                float wl = delay_read(s_ch, CH_LEN, s_chw, ch_center + ch_dep * tr);
                float wr = delay_read(s_ch, CH_LEN, s_chw, ch_center - ch_dep * tr);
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

#ifdef SYNTH_HOST
            if (!(L == L) || !(R == R) || fabsf(L) > 1e6f) s_host_bad++;
#endif
            L = softclip(L * vol);
            R = softclip(R * vol);
            out[(base + i) * 2]     = (int16_t)(L * 32767.f);
            out[(base + i) * 2 + 1] = (int16_t)(R * 32767.f);
        }
    }
}
