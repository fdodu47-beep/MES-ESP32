/*
 * Engine 7: Wavetable - im Stil der Wavetable-Synths der 80er.
 *
 * 4 Tabellen mit je 16 Wellen, beim Start additiv erzeugt (keine Samples),
 * je Welle 3 bandbegrenzte Fassungen gegen Aliasing. Die Position in der
 * Tabelle wird stufenlos überblendet und lässt sich von Mod-Hüllkurve und
 * LFO steuern. Dazu zweiter Oszillator (Unisono-Verstimmung), Sinus-Sub,
 * resonanter Tiefpass (State-Variable) und Amp-Hüllkurve. 8 Stimmen.
 */
#include "synth_dsp.h"

#define TABLES 4
#define FRAMES 16
#define LEVELS 3
#define WN     256

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(WT_TABLE)    = {"wt_table", "Tabelle", "Wavetable", "", 0, 3, 0, 1, CURVE_ENUM, "Analog|Formant|Glas|Digital", 102},
    S(WT_POS)      = {"wt_pos", "Position", "Wavetable", "%", 0, 1, 0.2f, 0, CURVE_LIN, "", 103},
    S(WT_ENV_POS)  = {"wt_env_pos", "Hüllkurve → Position", "Wavetable", "%", -1, 1, 0.3f, 0, CURVE_LIN, "", 104},
    S(WT_LFO_POS)  = {"wt_lfo_pos", "LFO → Position", "Wavetable", "%", 0, 1, 0, 0, CURVE_LIN, "", 105},
    S(WT_LFO_RATE) = {"wt_lfo_rate", "LFO-Rate", "Wavetable", "Hz", 0.05f, 20, 0.5f, 0, CURVE_LOG, "", 76},
    S(WT_DETUNE)   = {"wt_detune", "Unisono", "Wavetable", "ct", 0, 50, 8, 1, CURVE_LIN, "", 106},
    S(WT_SUB)      = {"wt_sub", "Sub-Sinus", "Wavetable", "%", 0, 1, 0, 0, CURVE_LIN, "", 107},

    S(WT_CUTOFF)   = {"wt_cutoff", "Cutoff", "Filter", "Hz", 40, 18000, 6000, 0, CURVE_LOG, "", 74},
    S(WT_RESO)     = {"wt_reso", "Resonanz", "Filter", "%", 0, 1, 0.15f, 0, CURVE_LIN, "", 71},
    S(WT_FLT_ENV)  = {"wt_flt_env", "Hüllkurve → Cutoff", "Filter", "oct", -5, 5, 1, 0, CURVE_LIN, "", 22},
    S(WT_KEYTRACK) = {"wt_keytrack", "Keytracking", "Filter", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 23},

    S(WT_MA)       = {"wtm_a", "Attack", "Mod-Hüllkurve", "s", 0.001f, 8, 0.01f, 0, CURVE_LOG, "", 24},
    S(WT_MD)       = {"wtm_d", "Decay", "Mod-Hüllkurve", "s", 0.005f, 10, 1.5f, 0, CURVE_LOG, "", 25},
    S(WT_MS)       = {"wtm_s", "Sustain", "Mod-Hüllkurve", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 26},
    S(WT_MR)       = {"wtm_r", "Release", "Mod-Hüllkurve", "s", 0.005f, 10, 0.5f, 0, CURVE_LOG, "", 27},
    S(WT_AA)       = {"wta_a", "Attack", "Amp-Hüllkurve", "s", 0.001f, 8, 0.005f, 0, CURVE_LOG, "", 73},
    S(WT_AD)       = {"wta_d", "Decay", "Amp-Hüllkurve", "s", 0.005f, 10, 0.5f, 0, CURVE_LOG, "", 75},
    S(WT_AS)       = {"wta_s", "Sustain", "Amp-Hüllkurve", "%", 0, 1, 0.8f, 0, CURVE_LIN, "", 79},
    S(WT_AR)       = {"wta_r", "Release", "Amp-Hüllkurve", "s", 0.005f, 10, 0.4f, 0, CURVE_LOG, "", 72},
};

static float *s_tab;   /* [TABLES][FRAMES][LEVELS][WN] */
static inline const float *tab(int t, int f, int l) { return s_tab + (((t * FRAMES + f) * LEVELS + l) * WN); }

/* Amplitude der Harmonischen k (1..) in Welle f der Tabelle t */
static float harm_amp(int t, int f, int k)
{
    float x = (float)f / (FRAMES - 1), kf = (float)k;
    switch (t) {
    case 0: {   /* Analog: Säge → Rechteck → schmaler Puls */
        if (x < 0.5f) {
            float sq = (k & 1) ? 1.f / kf : 0.f;
            return (1.f - 2.f * x) / kf + 2.f * x * sq;
        }
        float w = 0.5f - (x - 0.5f) * 0.85f;
        return sinf(PI_F * kf * w) / kf;
    }
    case 1: {   /* Formant: wandernde Vokal-Resonanzen */
        float c1 = 2.f + x * 14.f, c2 = c1 * 2.3f + 3.f;
        float g1 = (kf - c1) / 2.2f, g2 = (kf - c2) / 3.5f;
        return 0.25f / kf + expf(-g1 * g1) + 0.6f * expf(-g2 * g2);
    }
    case 2: {   /* Glas: dünne, glockige Teiltöne, nach hinten heller */
        float tilt = powf(kf, -(1.5f - 1.2f * x));
        return ((k % 3) == 1 || k == 2) ? tilt : 0.12f * tilt;
    }
    default: {  /* Digital: pseudozufällige Spektren, hart und metallisch */
        uint32_t h1 = (uint32_t)k * 2654435761u, h2 = (uint32_t)(k + 97) * 2246822519u;
        float r1 = (float)((h1 >> 8) & 0xFFFF) / 32768.f - 1.f, r2 = (float)((h2 >> 8) & 0xFFFF) / 32768.f - 1.f;
        return (r1 * (1.f - x) + r2 * x) * powf(kf, -0.6f);
    }
    }
}

static void wt_init(void)
{
    static const int nh[LEVELS] = {64, 16, 4};
    s_tab = synth_alloc(sizeof(float) * TABLES * FRAMES * LEVELS * WN);
    if (!s_tab) return;
    float amp[64];
    for (int t = 0; t < TABLES; t++)
        for (int f = 0; f < FRAMES; f++) {
            for (int k = 1; k <= 64; k++) amp[k - 1] = harm_amp(t, f, k);
            for (int l = 0; l < LEVELS; l++) {
                float *w = (float *)tab(t, f, l), peak = 1e-6f;
                for (int n = 0; n < WN; n++) {
                    float s = 0.f;
                    for (int k = 1; k <= nh[l]; k++) s += amp[k - 1] * g_sine[(k * n * (SINE_N / WN)) & (SINE_N - 1)];
                    w[n] = s;
                    if (fabsf(s) > peak) peak = fabsf(s);
                }
                for (int n = 0; n < WN; n++) w[n] /= peak;
            }
        }
}

typedef struct {
    bool     active, held;
    uint8_t  note;
    uint32_t age;
    float    velgain, ph1, ph2, ph3, ic1, ic2, amp;
    env_t    aenv, menv;
    fcache_t c_hz;                          /* Merker: nur bei Änderung neu rechnen */
    float    c_fc, c_k, c_a1, c_a2, c_a3;   /* c_a1 == 0: ungültig */
} voice_t;

static voice_t  s_v[SYNTH_MAX_VOICES];
static uint32_t s_age;
static float    s_lfo_ph;

static struct {
    const float *p;
    int   t;
    float ca, cd, cr, as, ma, md, mr, ms, k, det, sub, bend;
} K;

static void wt_note_on(uint8_t note, uint8_t vel, const float *p)
{
    const int NV = vlim(SYNTH_MAX_VOICES);
    int idx = -1;
    for (int i = 0; i < NV && idx < 0; i++) if (s_v[i].active && s_v[i].note == note) idx = i;
    for (int i = 0; i < NV && idx < 0; i++) if (!s_v[i].active) idx = i;
    if (idx < 0) {
        float best = 2.f;
        for (int i = 0; i < NV; i++)
            if (s_v[i].aenv.stage == ENV_RELEASE && s_v[i].aenv.level < best) { best = s_v[i].aenv.level; idx = i; }
    }
    if (idx < 0) {
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < NV; i++) if (s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }
    voice_t *v = &s_v[idx];
    if (!v->active) { memset(v, 0, sizeof(*v)); v->ph2 = 0.37f; }
    v->active = v->held = true;
    v->note = note;
    v->age = ++s_age;
    float vs = p[P_VEL_SENS];
    v->velgain = (1.f - vs) + vs * ((float)vel / 127.f);
    v->aenv.stage = v->menv.stage = ENV_ATTACK;
}

static void wt_note_off(uint8_t note, const float *p)
{
    (void)p;
    for (int i = 0; i < SYNTH_MAX_VOICES; i++)
        if (s_v[i].active && s_v[i].held && s_v[i].note == note) {
            s_v[i].held = false;
            s_v[i].aenv.stage = s_v[i].menv.stage = ENV_RELEASE;
        }
}

static void wt_release_all(void)
{
    for (int i = 0; i < SYNTH_MAX_VOICES; i++)
        if (s_v[i].active) { s_v[i].held = false; s_v[i].aenv.stage = s_v[i].menv.stage = ENV_RELEASE; }
}

static void wt_kill(void) { memset(s_v, 0, sizeof(s_v)); }
static void wt_reset(void) { wt_kill(); s_lfo_ph = 0.f; }

static int wt_active(void)
{
    int n = 0;
    for (int i = 0; i < SYNTH_MAX_VOICES; i++) n += s_v[i].active;
    return n;
}

static void wt_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    K.t = (int)p[WT_TABLE] & 3;
    K.ca = env_ca(p[WT_AA]); K.cd = env_cdr(p[WT_AD]); K.cr = env_cdr(p[WT_AR]); K.as = p[WT_AS];
    K.ma = env_ca(p[WT_MA]); K.md = env_cdr(p[WT_MD]); K.mr = env_cdr(p[WT_MR]); K.ms = p[WT_MS];
    K.k = 2.f - 1.9f * p[WT_RESO];
    K.det = exp2f(p[WT_DETUNE] / 1200.f);
    K.sub = p[WT_SUB];
    K.bend = c->bend + 0.f;
    (void)c;
}

static inline float wt_read(const float *a, const float *b, float ff, float ph)
{
    float x = ph * WN;
    int i0 = (int)x;
    float fr = x - (float)i0;
    i0 &= WN - 1;
    int i1 = (i0 + 1) & (WN - 1);
    float va = a[i0] + (a[i1] - a[i0]) * fr;
    float vb = b[i0] + (b[i1] - b[i0]) * fr;
    return va + (vb - va) * ff;
}

static DSP_HOT_MORE void wt_block(float *mono)
{
    if (!s_tab) return;
    const float *p = K.p;
    s_lfo_ph += p[WT_LFO_RATE] / CTRL_RATE;
    if (s_lfo_ph >= 1.f) s_lfo_ph -= 1.f;
    float lfo = sine_lu(s_lfo_ph);
    const bool uni = p[WT_DETUNE] > 0.5f;

    for (int vi = 0; vi < SYNTH_MAX_VOICES; vi++) {
        voice_t *v = &s_v[vi];
        if (!v->active) continue;
        env_tick(&v->aenv, K.ca, K.cd, K.as, K.cr);
        env_tick(&v->menv, K.ma, K.md, K.ms, K.mr);
        if (v->aenv.stage == ENV_IDLE) { v->active = false; continue; }

        float f0 = note_hz_c(&v->c_hz, (float)v->note + K.bend);
        float dt1 = fminf(f0 / SR, 0.45f), dt2 = fminf(f0 * K.det / SR, 0.45f), dt3 = dt1 * 0.5f;
        int lvl = f0 < 330.f ? 0 : f0 < 1300.f ? 1 : 2;

        float pos = clampf(p[WT_POS] + p[WT_ENV_POS] * v->menv.level + p[WT_LFO_POS] * 0.5f * lfo, 0.f, 1.f) * (FRAMES - 1);
        int f0i = (int)pos;
        if (f0i > FRAMES - 2) f0i = FRAMES - 2;
        float ff = pos - (float)f0i;
        const float *ta = tab(K.t, f0i, lvl), *tb = tab(K.t, f0i + 1, lvl);

        float fc = clampf(p[WT_CUTOFF] * exp2f(p[WT_FLT_ENV] * v->menv.level + p[WT_KEYTRACK] * ((float)v->note - 60.f) / 12.f),
                          20.f, 0.45f * SR);
        const float k = K.k;
        if (fc != v->c_fc || k != v->c_k || v->c_a1 == 0.f) {
            float g = tanf(PI_F * fc / SR);
            v->c_a1 = 1.f / (1.f + g * (g + k)); v->c_a2 = g * v->c_a1; v->c_a3 = g * v->c_a2;
            v->c_fc = fc; v->c_k = k;
        }
        const float a1 = v->c_a1, a2 = v->c_a2, a3 = v->c_a3;

        float target = v->aenv.level * v->velgain * (uni ? 0.95f : 1.35f);
        float astep = (target - v->amp) * (1.f / CTRL_DIV);
        float ph1 = v->ph1, ph2 = v->ph2, ph3 = v->ph3, ic1 = v->ic1, ic2 = v->ic2, amp = v->amp;
        for (int i = 0; i < CTRL_DIV; i++) {
            float x = wt_read(ta, tb, ff, ph1);
            if (uni) x += wt_read(ta, tb, ff, ph2);
            if (K.sub > 0.f) x += K.sub * sine_lu(ph3);
            ph1 += dt1; if (ph1 >= 1.f) ph1 -= 1.f;
            ph2 += dt2; if (ph2 >= 1.f) ph2 -= 1.f;
            ph3 += dt3; if (ph3 >= 1.f) ph3 -= 1.f;
            float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2;
            amp += astep;
            mono[i] += v2 * amp;
        }
        v->ph1 = ph1; v->ph2 = ph2; v->ph3 = ph3; v->ic1 = ic1; v->ic2 = ic2; v->amp = amp;
    }
}

const engine_t eng_wt = {
    .name = "Wavetable", .defs = s_defs, .init = wt_init,
    .reset = wt_reset, .note_on = wt_note_on, .note_off = wt_note_off,
    .release_all = wt_release_all, .kill = wt_kill,
    .prepare = wt_prepare, .block = wt_block, .active = wt_active,
};
