/*
 * Interne DSP-Bausteine und Engine-Schnittstelle (nur für synth*.c / eng_*.c)
 */
#pragma once

#include <math.h>
#include <string.h>
#include "synth.h"

#define SR        ((float)SYNTH_SAMPLE_RATE)
#define CTRL_DIV  16
#define CTRL_RATE (SR / CTRL_DIV)
#define PI_F      3.14159265358979f
#define SINE_N    1024
#define SCLIP_N   512        /* Stützstellen der Sättigungskurve softclip() auf 0..3 */

/* Zeitkritischer Klangcode liegt im internen RAM statt im Flash: keine Cache-Fehlgriffe,
 * wenn WLAN und Webserver auf dem anderen Kern den gemeinsamen Befehls-Cache belegen. */
/* DSP_HOT: Render-Schleife und die meistgespielten Engines; DSP_HOT_MORE: die übrigen kleineren Engines;
 * DSP_HOT_LARGE: Modular und Ambient (zusammen ca. 14 KB, standardmäßig nur auf dem ESP32-P4). */
#ifdef SYNTH_HOST
#define DSP_HOT
#define DSP_HOT_MORE
#define DSP_HOT_LARGE
#else
#include "sdkconfig.h"
#include "esp_attr.h"
#ifdef CONFIG_SYNTH_DSP_IRAM
#define DSP_HOT IRAM_ATTR
#else
#define DSP_HOT
#endif
#if defined(CONFIG_SYNTH_DSP_IRAM) && defined(CONFIG_SYNTH_DSP_IRAM_MORE)
#define DSP_HOT_MORE IRAM_ATTR
#else
#define DSP_HOT_MORE
#endif
#if defined(CONFIG_SYNTH_DSP_IRAM) && defined(CONFIG_SYNTH_DSP_IRAM_LARGE)
#define DSP_HOT_LARGE IRAM_ATTR
#else
#define DSP_HOT_LARGE
#endif
#endif

extern float    g_sine[SINE_N + 1];
extern float    g_sclip[SCLIP_N + 2];
extern uint32_t g_noise;

/* Stimmenlimit (0 = alle) und Qualitätsstufe bei 1–2 Stimmen */
extern volatile int g_vlimit;
extern volatile int g_hq;
static inline int vlim(int n) { int l = g_vlimit; return (l > 0 && l < n) ? l : n; }

/* Kontext pro synth_render()-Aufruf */
typedef struct {
    float bend;    /* Pitchbend in Halbtönen */
    float mod;     /* Modulationsrad 0..1    */
    float tempo;   /* BPM (Sequencer bzw. MIDI-Clock) */
} synth_ctx_t;

typedef struct {
    const char        *name;
    const param_def_t *defs;                                   /* ENGINE_SLOTS Einträge */
    void (*init)(void);                                        /* einmal beim Start (optional) */
    void (*reset)(void);                                       /* Engine wird aktiv     */
    void (*note_on)(uint8_t note, uint8_t vel, const float *p);
    void (*note_off)(uint8_t note, const float *p);
    void (*release_all)(void);
    void (*kill)(void);                                        /* sofort stumm          */
    void (*prepare)(const float *p, const synth_ctx_t *c);     /* einmal pro Render-Aufruf */
    void (*block)(float *out);                                 /* CTRL_DIV Samples addieren */
    int  (*active)(void);
} engine_t;

extern const engine_t eng_mod;
extern const engine_t eng_va, eng_mono, eng_acid, eng_dco, eng_fm, eng_drum, eng_str,
                      eng_wt, eng_macro, eng_pluck, eng_organ, eng_chip, eng_amb;

/* Speicher für große Puffer (PSRAM bevorzugt), nur bei der Initialisierung verwenden */
#include <stddef.h>
void *synth_alloc(size_t n);

/* ------------------------------------------------------------------ */
static inline float sine_lu(float t)
{
    float x = t * SINE_N;
    int i = (int)x;
    float f = x - (float)i;
    i &= SINE_N - 1;
    return g_sine[i] + (g_sine[i + 1] - g_sine[i]) * f;
}

/* weißes Rauschen -1..1 */
static inline float rnd(void)
{
    g_noise = g_noise * 1664525u + 1013904223u;
    return (float)(int32_t)g_noise * 4.6566129e-10f;
}

/* PolyBLEP: glättet die Sprungstelle bei t=0 (bandbegrenzte Saw/Square) */
static inline float polyblep(float t, float dt, float idt)
{
    if (t < dt) { t *= idt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) * idt; return t * t + t + t + 1.f; }
    return 0.f;
}

static inline float blep_saw(float t, float dt, float idt) { return 2.f * t - 1.f - polyblep(t, dt, idt); }

static inline float blep_pulse(float t, float dt, float idt, float pw)
{
    float v = t < pw ? 1.f : -1.f;
    float t2 = t + 1.f - pw;
    if (t2 >= 1.f) t2 -= 1.f;
    return v + polyblep(t, dt, idt) - polyblep(t2, dt, idt);
}

static inline float tri(float t) { return 4.f * fabsf(t - 0.5f) - 1.f; }

/* weiche Sättigung, tanh-ähnlich, bei |x| >= 3 auf ±1 begrenzt: x(27 + x²) / (27 + 9x²).
 * Aus einer Tabelle (linear interpoliert, Abweichung < 1e-5), weil eine Division auf dem ESP32-S3 ein
 * Unterprogrammaufruf ist; die Funktion läuft im Ausgang und in jedem Filter je Sample.
 * Ungültige Werte (NaN) ergeben 0. */
static inline float softclip(float x)
{
    float a = fabsf(x);
    if (!(a < 3.f)) return a >= 3.f ? (x > 0.f ? 1.f : -1.f) : 0.f;
    float t = a * (SCLIP_N / 3.f);
    int i = (int)t;
    float y = g_sclip[i] + (g_sclip[i + 1] - g_sclip[i]) * (t - (float)i);
    return x < 0.f ? -y : y;
}

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

/* ------------------------------------------------------------------ */
/* Hüllkurve (Steuerrate)                                              */
/* ------------------------------------------------------------------ */
enum { ENV_IDLE = 0, ENV_ATTACK, ENV_DECAY, ENV_RELEASE };
typedef struct { uint8_t stage; float level; } env_t;

static inline float env_coef(float seconds)
{
    if (seconds < 0.0005f) seconds = 0.0005f;
    return 1.f - expf(-1.f / (seconds * CTRL_RATE));
}

/* Koeffizienten so, dass die eingestellten Zeiten der hörbaren Dauer entsprechen:
 * Attack bis zur Spitze, Decay/Release bis ca. -43 dB */
static inline float env_ca(float s) { return env_coef(s * (1.f / 1.8f)); }
static inline float env_cdr(float s) { return env_coef(s * 0.2f); }

static inline void env_tick(env_t *e, float ca, float cd, float sus, float cr)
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

/* ------------------------------------------------------------------ */
/* 4-Pol-Kaskadenfilter (Transistor-Ladder-Modell nach Huovilainen)    */
/* ------------------------------------------------------------------ */
typedef struct {
    float s[4], t[4];      /* Stufen und deren gesättigte Werte */
    float d4, d5;          /* halbe Sample-Verzögerung im Rückkopplungspfad */
    float hp_z;            /* optionaler Hochpass im Rückkopplungspfad */
} ladder_t;

typedef struct { float g, k, hp_a; } ladder_coef_t;

/* fc in Hz, res 0..1 (1 = Selbstoszillation), os = Überabtastung (1 oder 2) */
static inline void ladder_coef(ladder_coef_t *c, float fc, float res, int os)
{
    fc = clampf(fc, 10.f, 0.42f * SR);
    float fn = fc / SR, f = fn / (float)os;
    float f2 = fn * fn, f3 = f2 * fn;
    float fcr = 1.8730f * f3 + 0.4955f * f2 - 0.6490f * fn + 0.9988f;
    float acr = -3.9364f * f2 + 1.8409f * fn + 0.9968f;
    c->g = 1.f - expf(-2.f * PI_F * f * fcr);
    c->k = 4.1f * res * acr;
    c->hp_a = 0.f;
}

/* wie ladder_coef(), aber nur neu gerechnet, wenn sich fc, res oder os geändert haben (bitgleich) */
typedef struct { float fc, res; int os; ladder_coef_t c; } ladder_cache_t;   /* c.g == 0: ungültig */

static inline ladder_coef_t ladder_coef_c(ladder_cache_t *lc, float fc, float res, int os)
{
    if (fc != lc->fc || res != lc->res || os != lc->os || lc->c.g == 0.f) {
        ladder_coef(&lc->c, fc, res, os);
        lc->fc = fc; lc->res = res; lc->os = os;
    }
    return lc->c;
}

/* nichtlinear, 2-fach überabgetastet (für Mono-Engines) */
static inline float ladder_nl2(ladder_t *l, const ladder_coef_t *c, float x)
{
    for (int j = 0; j < 2; j++) {
        float fb = l->d5;
        if (c->hp_a > 0.f) { l->hp_z += c->hp_a * (fb - l->hp_z); fb -= l->hp_z; }
        float in = softclip(x - c->k * fb + 1e-20f);
        l->s[0] += c->g * (in - l->t[0]);     l->t[0] = softclip(l->s[0]);
        l->s[1] += c->g * (l->t[0] - l->t[1]); l->t[1] = softclip(l->s[1]);
        l->s[2] += c->g * (l->t[1] - l->t[2]); l->t[2] = softclip(l->s[2]);
        l->s[3] += c->g * (l->t[2] - l->t[3]); l->t[3] = softclip(l->s[3]);
        l->d5 = 0.5f * (l->s[3] + l->d4);
        l->d4 = l->s[3];
    }
    return l->d5;
}

/* sparsam: nur der Eingang gesättigt, keine Überabtastung (für Poly-Engines) */
static inline float ladder_lin(ladder_t *l, const ladder_coef_t *c, float x)
{
    float in = softclip(x - c->k * l->d5 + 1e-20f);
    l->s[0] += c->g * (in - l->s[0]);
    l->s[1] += c->g * (l->s[0] - l->s[1]);
    l->s[2] += c->g * (l->s[1] - l->s[2]);
    l->s[3] += c->g * (l->s[2] - l->s[3]);
    l->d5 = 0.5f * (l->s[3] + l->d4);
    l->d4 = l->s[3];
    return l->d5;
}

/* ------------------------------------------------------------------ */
/* 2:1-Dezimierer für die Qualitätsstufe (Halbband-FIR, 31 Taps,       */
/* Kaiser β=8: −0,1 dB bei 18 kHz, −38 dB ab 30 kHz)                   */
/* ------------------------------------------------------------------ */
#define HB_K    8
#define HB_HIST (4 * HB_K - 2)
typedef struct { float z[HB_HIST]; } hb2_t;

/* in: 2·n Werte mit doppelter Rate, addiert n Werte auf out (n ≤ CTRL_DIV) */
static inline void hb2_decim_add(hb2_t *h, const float *in, float *out, int n)
{
    static const float k[HB_K] = { 0.313045527f, -0.0912248081f, 0.0415367047f, -0.0192276379f,
                                   0.00802032401f, -0.00273444142f, 0.000642254026f, -4.96298786e-05f };
    float b[HB_HIST + 2 * CTRL_DIV];
    memcpy(b, h->z, sizeof(h->z));
    memcpy(b + HB_HIST, in, (size_t)(2 * n) * sizeof(float));
    for (int m = 0; m < n; m++) {
        const float *c = b + HB_HIST + 2 * m + 1 - (2 * HB_K - 1);
        float y = 0.5f * c[0];
        for (int i = 0; i < HB_K; i++) y += k[i] * (c[-(2 * i + 1)] + c[2 * i + 1]);
        out[m] += y;
    }
    memcpy(h->z, b + 2 * n, sizeof(h->z));
}

/* Note → Frequenz */
static inline float note_hz(float note) { return 440.f * exp2f((note - 69.f) * (1.f / 12.f)); }

/* Merker für langsame Steuergrößen: teure Rechnungen (exp2f, tanf, Filterkoeffizienten) nur neu, wenn sich
 * der Eingang geändert hat. Gleicher Eingang ergibt dasselbe Ergebnis, der Klang bleibt bitgleich.
 * val == 0 heißt ungültig (nach memset der Stimme); note_hz() und tanf() > 0 sind nie 0. */
typedef struct { float key, val; } fcache_t;

static inline float note_hz_c(fcache_t *c, float note)
{
    if (note != c->key || c->val == 0.f) { c->key = note; c->val = note_hz(note); }
    return c->val;
}

/* ------------------------------------------------------------------ */
/* Notenstapel für monophone Engines (Priorität: letzte Note)          */
/* ------------------------------------------------------------------ */
#define NS_MAX 16
typedef struct { uint8_t n[NS_MAX]; uint8_t v[NS_MAX]; int cnt; } notestack_t;

static inline void ns_remove(notestack_t *s, uint8_t note)
{
    for (int i = 0; i < s->cnt; i++)
        if (s->n[i] == note) {
            for (int j = i + 1; j < s->cnt; j++) { s->n[j - 1] = s->n[j]; s->v[j - 1] = s->v[j]; }
            s->cnt--;
            return;
        }
}

static inline void ns_push(notestack_t *s, uint8_t note, uint8_t vel)
{
    ns_remove(s, note);
    if (s->cnt == NS_MAX) ns_remove(s, s->n[0]);
    s->n[s->cnt] = note;
    s->v[s->cnt] = vel;
    s->cnt++;
}

static inline int ns_top(const notestack_t *s) { return s->cnt ? s->n[s->cnt - 1] : -1; }
