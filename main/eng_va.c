/*
 * Engine 0: Poly VA - 8 Stimmen, je 2 Oszillatoren (Saw/Square/Tri/Sine,
 * bandbegrenzt via PolyBLEP) + Rauschen, Drive, resonantes State-Variable-
 * Filter (LP/BP/HP), Filter- und Amp-Hüllkurve (ADSR), globaler LFO.
 */
#include "synth_dsp.h"

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(P_OSC1_WAVE)  = {"osc1_wave", "Osc 1", "Oszillatoren", "", 0, 3, 0, 1, CURVE_ENUM, "Saw|Square|Tri|Sine", 14},
    S(P_OSC2_WAVE)  = {"osc2_wave", "Osc 2", "Oszillatoren", "", 0, 3, 0, 1, CURVE_ENUM, "Saw|Square|Tri|Sine", 15},
    S(P_OSC2_SEMI)  = {"osc2_semi", "Osc 2 Transponierung", "Oszillatoren", "st", -24, 24, 0, 1, CURVE_LIN, "", 16},
    S(P_OSC2_FINE)  = {"osc2_fine", "Osc 2 Verstimmung", "Oszillatoren", "ct", -50, 50, 7, 1, CURVE_LIN, "", 17},
    S(P_OSC_MIX)    = {"osc_mix", "Mix Osc 1 / 2", "Oszillatoren", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 18},
    S(P_PW)         = {"pw", "Pulsbreite", "Oszillatoren", "%", 0.05f, 0.95f, 0.5f, 0, CURVE_LIN, "", 19},
    S(P_NOISE)      = {"noise", "Rauschen", "Oszillatoren", "%", 0, 1, 0, 0, CURVE_LIN, "", 20},

    S(P_FLT_TYPE)   = {"flt_type", "Typ", "Filter", "", 0, 2, 0, 1, CURVE_ENUM, "Lowpass|Bandpass|Highpass", 21},
    S(P_CUTOFF)     = {"cutoff", "Cutoff", "Filter", "Hz", 30, 18000, 1800, 0, CURVE_LOG, "", 74},
    S(P_RESO)       = {"reso", "Resonanz", "Filter", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 71},
    S(P_FLT_ENV)    = {"flt_env", "Hüllkurve → Cutoff", "Filter", "oct", -5, 5, 2.5f, 0, CURVE_LIN, "", 22},
    S(P_KEYTRACK)   = {"keytrack", "Keytracking", "Filter", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 23},

    S(P_FENV_A)     = {"fenv_a", "Attack", "Filter-Hüllkurve", "s", 0.001f, 5, 0.005f, 0, CURVE_LOG, "", 24},
    S(P_FENV_D)     = {"fenv_d", "Decay", "Filter-Hüllkurve", "s", 0.001f, 5, 0.4f, 0, CURVE_LOG, "", 25},
    S(P_FENV_S)     = {"fenv_s", "Sustain", "Filter-Hüllkurve", "%", 0, 1, 0.2f, 0, CURVE_LIN, "", 26},
    S(P_FENV_R)     = {"fenv_r", "Release", "Filter-Hüllkurve", "s", 0.001f, 5, 0.4f, 0, CURVE_LOG, "", 27},

    S(P_AENV_A)     = {"aenv_a", "Attack", "Amp-Hüllkurve", "s", 0.001f, 5, 0.005f, 0, CURVE_LOG, "", 73},
    S(P_AENV_D)     = {"aenv_d", "Decay", "Amp-Hüllkurve", "s", 0.001f, 5, 0.3f, 0, CURVE_LOG, "", 75},
    S(P_AENV_S)     = {"aenv_s", "Sustain", "Amp-Hüllkurve", "%", 0, 1, 0.7f, 0, CURVE_LIN, "", 79},
    S(P_AENV_R)     = {"aenv_r", "Release", "Amp-Hüllkurve", "s", 0.001f, 5, 0.35f, 0, CURVE_LOG, "", 72},

    S(P_LFO_RATE)   = {"lfo_rate", "Rate", "LFO", "Hz", 0.05f, 20, 5, 0, CURVE_LOG, "", 76},
    S(P_LFO_WAVE)   = {"lfo_wave", "Form", "LFO", "", 0, 3, 0, 1, CURVE_ENUM, "Sine|Tri|Saw|Square", 28},
    S(P_LFO_PITCH)  = {"lfo_pitch", "LFO → Tonhöhe", "LFO", "st", 0, 2, 0, 0, CURVE_LIN, "", 77},
    S(P_LFO_FILTER) = {"lfo_filter", "LFO → Cutoff", "LFO", "oct", 0, 4, 0, 0, CURVE_LIN, "", 29},
};

typedef struct {
    bool     active, held;
    uint8_t  note;
    float    velgain;
    uint32_t age;
    float    ph1, ph2;
    float    ic1, ic2;
    float    amp;
    env_t    aenv, fenv;
    fcache_t c_hz;                 /* Tonhöhe → Frequenz */
    float    c_fc, c_osr, c_k;     /* Filterkoeffizienten, nur bei Änderung neu */
    float    c_a1, c_a2, c_a3;     /* c_a1 == 0: ungültig */
} voice_t;

static voice_t  s_v[SYNTH_MAX_VOICES];
static uint32_t s_age;
static float    s_lfo_ph;
static float    s_os[2 * CTRL_DIV];   /* Qualitätsstufe: doppelte Rate */
static hb2_t    s_hb;
static bool     s_hq_on;

/* pro Render-Aufruf vorberechnet */
static struct {
    const float *p;
    int   w1, w2, ft;
    float ca, cd, cr, fa, fd, fr, as, fs;
    float ratio2, mix1, mix2, pw, noise, k;
    float lfo_pitch, bend;
    float drive, drv_pre, drv_post;
} K;

static inline float osc(int w, float t, float dt, float idt, float pw)
{
    switch (w) {
    case 0:  return blep_saw(t, dt, idt);
    case 1:  return blep_pulse(t, dt, idt, pw);
    case 2:  return tri(t);
    default: return sine_lu(t);
    }
}

static void voice_release(voice_t *v)
{
    v->held = false;
    v->aenv.stage = ENV_RELEASE;
    v->fenv.stage = ENV_RELEASE;
}

static void va_note_on(uint8_t note, uint8_t vel, const float *p)
{
    const int NV = vlim(SYNTH_MAX_VOICES);
    int idx = -1;
    for (int i = 0; i < NV && idx < 0; i++)
        if (s_v[i].active && s_v[i].note == note) idx = i;          /* gleiche Note neu anschlagen */
    for (int i = 0; i < NV && idx < 0; i++)
        if (!s_v[i].active) idx = i;                                /* freie Stimme */
    if (idx < 0) {                                                  /* leiseste ausklingende Stimme */
        float best = 2.f;
        for (int i = 0; i < NV; i++)
            if (s_v[i].aenv.stage == ENV_RELEASE && s_v[i].aenv.level < best) { best = s_v[i].aenv.level; idx = i; }
    }
    if (idx < 0) {                                                  /* älteste Stimme */
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < NV; i++)
            if (s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }

    voice_t *v = &s_v[idx];
    if (!v->active) {
        memset(v, 0, sizeof(*v));
        v->ph2 = (float)(g_noise >> 8) * (1.f / 16777216.f);         /* zufällige Phase Osc 2 */
        rnd();
    }
    v->active = true;
    v->held = true;
    v->note = note;
    v->age = ++s_age;
    float vs = p[P_VEL_SENS];
    v->velgain = (1.f - vs) + vs * ((float)vel / 127.f);
    v->aenv.stage = ENV_ATTACK;   /* Neustart vom aktuellen Pegel: kein Knacken */
    v->fenv.stage = ENV_ATTACK;
}

static void va_note_off(uint8_t note, const float *p)
{
    (void)p;
    for (int i = 0; i < SYNTH_MAX_VOICES; i++)
        if (s_v[i].active && s_v[i].held && s_v[i].note == note) voice_release(&s_v[i]);
}

static void va_release_all(void)
{
    for (int i = 0; i < SYNTH_MAX_VOICES; i++) if (s_v[i].active) voice_release(&s_v[i]);
}

static void va_kill(void) { memset(s_v, 0, sizeof(s_v)); }

static void va_reset(void) { va_kill(); s_lfo_ph = 0.f; }

static int va_active(void)
{
    int n = 0;
    for (int i = 0; i < SYNTH_MAX_VOICES; i++) n += s_v[i].active;
    return n;
}

static void va_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    K.w1 = (int)p[P_OSC1_WAVE]; K.w2 = (int)p[P_OSC2_WAVE]; K.ft = (int)p[P_FLT_TYPE];
    K.ca = env_ca(p[P_AENV_A]); K.cd = env_cdr(p[P_AENV_D]); K.cr = env_cdr(p[P_AENV_R]);
    K.fa = env_ca(p[P_FENV_A]); K.fd = env_cdr(p[P_FENV_D]); K.fr = env_cdr(p[P_FENV_R]);
    K.as = p[P_AENV_S]; K.fs = p[P_FENV_S];
    K.ratio2 = exp2f((p[P_OSC2_SEMI] + p[P_OSC2_FINE] * 0.01f) / 12.f);
    K.mix2 = p[P_OSC_MIX]; K.mix1 = 1.f - K.mix2; K.pw = p[P_PW]; K.noise = p[P_NOISE];
    K.k = 2.f - 1.9f * p[P_RESO];                    /* SVF-Dämpfung */
    K.lfo_pitch = p[P_LFO_PITCH] + c->mod * 0.5f;    /* Modwheel = Vibrato */
    K.bend = c->bend;
    K.drive = p[P_DRIVE];                            /* Sättigung vor dem Filter */
    K.drv_pre = 1.f + K.drive * 8.f; K.drv_post = 1.f / (1.f + K.drive * 2.5f);
}

static DSP_HOT void va_block(float *mono)
{
    const float *p = K.p;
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
    const float pitch_mod = K.bend + lfo * K.lfo_pitch;

    /* Qualitätsstufe (nur bei 1–2 Stimmen): 2-fach überabgetastet */
    const bool hq = g_hq;
    if (hq != s_hq_on) { memset(&s_hb, 0, sizeof(s_hb)); s_hq_on = hq; }
    const int   N    = hq ? 2 * CTRL_DIV : CTRL_DIV;
    const float osr  = hq ? 0.5f : 1.f;
    const float ainv = hq ? 0.5f / CTRL_DIV : 1.f / CTRL_DIV;
    float *dst = mono;
    if (hq) { memset(s_os, 0, sizeof(s_os)); dst = s_os; }

    for (int vi = 0; vi < SYNTH_MAX_VOICES; vi++) {
        voice_t *v = &s_v[vi];
        if (!v->active) continue;

        env_tick(&v->aenv, K.ca, K.cd, K.as, K.cr);
        env_tick(&v->fenv, K.fa, K.fd, K.fs, K.fr);
        if (v->aenv.stage == ENV_IDLE) { v->active = false; continue; }

        /* Tonhöhe */
        float f1 = note_hz_c(&v->c_hz, (float)v->note + pitch_mod);
        float f2 = f1 * K.ratio2;
        float dt1 = fminf(f1 / SR, 0.45f) * osr, dt2 = fminf(f2 / SR, 0.45f) * osr;
        float idt1 = 1.f / dt1, idt2 = 1.f / dt2;

        /* Filter (TPT/ZDF State Variable Filter, Zavalishin/Simper) */
        float fc = p[P_CUTOFF] * exp2f(p[P_FLT_ENV] * v->fenv.level
                                       + p[P_LFO_FILTER] * lfo
                                       + p[P_KEYTRACK] * ((float)v->note - 60.f) / 12.f);
        fc = clampf(fc, 20.f, 0.45f * SR);
        const float k = K.k;
        if (fc != v->c_fc || osr != v->c_osr || k != v->c_k || v->c_a1 == 0.f) {
            float g = tanf(PI_F * fc / SR * osr);
            v->c_a1 = 1.f / (1.f + g * (g + k)); v->c_a2 = g * v->c_a1; v->c_a3 = g * v->c_a2;
            v->c_fc = fc; v->c_osr = osr; v->c_k = k;
        }
        const float a1 = v->c_a1, a2 = v->c_a2, a3 = v->c_a3;

        float target = v->aenv.level * v->velgain;
        float astep = (target - v->amp) * ainv;

        float ph1 = v->ph1, ph2 = v->ph2, ic1 = v->ic1, ic2 = v->ic2, amp = v->amp;
        for (int i = 0; i < N; i++) {
            /* nur hörbare Oszillatoren rechnen (Mischung ganz auf einer Seite) */
            float x = 0.f;
            if (K.mix1 > 0.f) x += K.mix1 * osc(K.w1, ph1, dt1, idt1, K.pw);
            if (K.mix2 > 0.f) x += K.mix2 * osc(K.w2, ph2, dt2, idt2, K.pw);
            if (K.noise > 0.f) x += K.noise * rnd();
            if (K.drive > 0.f) x = softclip(x * K.drv_pre) * K.drv_post;
            ph1 += dt1; if (ph1 >= 1.f) ph1 -= 1.f;
            ph2 += dt2; if (ph2 >= 1.f) ph2 -= 1.f;

            float v3 = x - ic2;
            float v1 = a1 * ic1 + a2 * v3;
            float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.f * v1 - ic1;
            ic2 = 2.f * v2 - ic2;
            float y = (K.ft == 0) ? v2 : (K.ft == 1) ? v1 * k : x - k * v1 - v2;

            amp += astep;
            dst[i] += y * amp;
        }
        v->ph1 = ph1; v->ph2 = ph2; v->ic1 = ic1; v->ic2 = ic2; v->amp = amp;
    }
    if (hq) hb2_decim_add(&s_hb, s_os, mono, CTRL_DIV);
}

const engine_t eng_va = {
    .name = "Poly VA", .defs = s_defs,
    .reset = va_reset, .note_on = va_note_on, .note_off = va_note_off,
    .release_all = va_release_all, .kill = va_kill,
    .prepare = va_prepare, .block = va_block, .active = va_active,
};
