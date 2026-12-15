/*
 * Engine 6: String Machine - im Stil der String-Ensembles der 70er.
 *
 * 16 Stimmen, jede mit drei Fußlagen (16', 8', 4') aus einer gemeinsamen
 * Phase (Sägezahn oder Rechteck, PolyBLEP) und einfacher AR-Hüllkurve.
 * Danach für alle Stimmen gemeinsam (paraphon wie beim Vorbild): Klangfilter
 * (12 dB Tiefpass), Ensemble-Chorus mit drei um 120° versetzten Verzögerungen
 * (langsame + schnelle Modulation) und ein 4-stufiger Phaser.
 */
#include "synth_dsp.h"

#define VOICES 16
#define ENS_LEN 1024

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(ST_16)      = {"st_16", "16'", "Register", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 102},
    S(ST_8)       = {"st_8", "8'", "Register", "%", 0, 1, 0.8f, 0, CURVE_LIN, "", 103},
    S(ST_4)       = {"st_4", "4'", "Register", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 104},
    S(ST_WAVE)    = {"st_wave", "Klangfarbe", "Register", "", 0, 1, 0, 1, CURVE_ENUM, "Strings|Brass", 105},
    S(ST_TONE)    = {"st_tone", "Klang", "Klang & Hüllkurve", "Hz", 400, 12000, 3500, 0, CURVE_LOG, "", 74},
    S(ST_ATTACK)  = {"st_attack", "Attack", "Klang & Hüllkurve", "s", 0.005f, 3, 0.25f, 0, CURVE_LOG, "", 73},
    S(ST_RELEASE) = {"st_release", "Release", "Klang & Hüllkurve", "s", 0.02f, 5, 1.0f, 0, CURVE_LOG, "", 72},
    S(ST_VIBRATO) = {"st_vibrato", "Vibrato", "Klang & Hüllkurve", "%", 0, 1, 0.15f, 0, CURVE_LIN, "", 77},
    S(ST_ENSEMBLE)= {"st_ensemble", "Ensemble", "Ensemble & Phaser", "%", 0, 1, 0.8f, 0, CURVE_LIN, "", 106},
    S(ST_PHASER)  = {"st_phaser", "Phaser", "Ensemble & Phaser", "%", 0, 1, 0, 0, CURVE_LIN, "", 107},
    S(ST_PH_RATE) = {"st_ph_rate", "Phaser-Rate", "Ensemble & Phaser", "Hz", 0.05f, 2, 0.25f, 0, CURVE_LOG, "", 108},
    S(ST_PH_FB)   = {"st_ph_fb", "Phaser-Feedback", "Ensemble & Phaser", "%", 0, 0.9f, 0.5f, 0, CURVE_LIN, "", 109},
};

typedef struct {
    bool     active, held;
    uint8_t  note;
    uint32_t age;
    float    velgain, ph, env, amp;
} voice_t;

static voice_t  s_v[VOICES];
static uint32_t s_age;
static float    s_vib_ph, s_ens_slow, s_ens_fast, s_ph_lfo;
static float    s_lp1, s_lp2;
static float   *s_ens;            /* Ensemble-Verzögerung */
static float    s_ens_mem[ENS_LEN];
static int      s_ens_w;
static float    s_ap[4], s_ph_fbz;

static struct {
    const float *p;
    float l16, l8, l4, lp, ca, cr, vib, ens, ph_mix, ph_fb, bend;
    int   brass;
} K;

static void str_note_on(uint8_t note, uint8_t vel, const float *p)
{
    const int NV = vlim(VOICES);
    int idx = -1;
    for (int i = 0; i < NV && idx < 0; i++) if (s_v[i].active && s_v[i].note == note) idx = i;
    for (int i = 0; i < NV && idx < 0; i++) if (!s_v[i].active) idx = i;
    if (idx < 0) {
        float best = 2.f;
        for (int i = 0; i < NV; i++) if (!s_v[i].held && s_v[i].env < best) { best = s_v[i].env; idx = i; }
    }
    if (idx < 0) {
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < NV; i++) if (s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }
    voice_t *v = &s_v[idx];
    if (!v->active) { memset(v, 0, sizeof(*v)); v->ph = (float)(g_noise >> 8) * (1.f / 16777216.f); rnd(); }
    v->active = v->held = true;
    v->note = note;
    v->age = ++s_age;
    float vs = p[P_VEL_SENS] * 0.5f;          /* String Machines kannten kaum Anschlagdynamik */
    v->velgain = (1.f - vs) + vs * ((float)vel / 127.f);
}

static void str_note_off(uint8_t note, const float *p)
{
    (void)p;
    for (int i = 0; i < VOICES; i++)
        if (s_v[i].active && s_v[i].held && s_v[i].note == note) s_v[i].held = false;
}

static void str_release_all(void) { for (int i = 0; i < VOICES; i++) s_v[i].held = false; }
static void str_kill(void) { memset(s_v, 0, sizeof(s_v)); }

static void str_reset(void)
{
    str_kill();
    s_ens = s_ens_mem;
    memset(s_ens_mem, 0, sizeof(s_ens_mem));
    memset(s_ap, 0, sizeof(s_ap));
    s_lp1 = s_lp2 = s_ph_fbz = 0.f;
}

static int str_active(void)
{
    int n = 0;
    for (int i = 0; i < VOICES; i++) n += s_v[i].active;
    return n;
}

static void str_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    K.l16 = p[ST_16]; K.l8 = p[ST_8]; K.l4 = p[ST_4];
    K.brass = (int)p[ST_WAVE];
    K.lp = 1.f - expf(-2.f * PI_F * p[ST_TONE] / SR);
    K.ca = env_coef(p[ST_ATTACK] * 0.4f);
    K.cr = env_cdr(p[ST_RELEASE]);
    K.vib = p[ST_VIBRATO] * 0.35f + c->mod * 0.5f;
    K.ens = p[ST_ENSEMBLE];
    K.ph_mix = p[ST_PHASER];
    K.ph_fb = p[ST_PH_FB];
    K.bend = c->bend;
}

static inline float ens_read(float d)
{
    float rp = (float)s_ens_w - d;
    if (rp < 0.f) rp += (float)ENS_LEN;
    int ii = (int)rp, i0 = ii & (ENS_LEN - 1), i1 = (i0 + 1) & (ENS_LEN - 1);   /* & fängt die Rundung rp == ENS_LEN ab */
    float f = rp - (float)ii;
    return s_ens[i0] + (s_ens[i1] - s_ens[i0]) * f;
}

static DSP_HOT_MORE void str_block(float *mono)
{
    float buf[CTRL_DIV] = {0};
    const float *p = K.p;

    s_vib_ph += 5.6f / CTRL_RATE;
    if (s_vib_ph >= 1.f) s_vib_ph -= 1.f;
    float pitch = K.bend + K.vib * sine_lu(s_vib_ph);
    bool any = false;

    for (int vi = 0; vi < VOICES; vi++) {
        voice_t *v = &s_v[vi];
        if (!v->active) continue;
        any = true;
        if (v->held) v->env += (1.02f - v->env) * K.ca;
        else v->env -= v->env * K.cr;
        if (v->env > 1.f) v->env = 1.f;
        if (!v->held && v->env < 0.0003f) { v->active = false; continue; }

        float dt = clampf(note_hz((float)v->note - 12.f + pitch) / SR, 1e-6f, 0.12f);   /* Phase in 16'-Lage */
        float d8 = 2.f * dt, d4 = 4.f * dt, i16 = 1.f / dt, i8 = 1.f / d8, i4 = 1.f / d4;
        float target = v->env * v->velgain * 0.3f;
        float astep = (target - v->amp) * (1.f / CTRL_DIV), amp = v->amp, ph = v->ph;
        for (int i = 0; i < CTRL_DIV; i++) {
            float t8 = 2.f * ph, t4 = 4.f * ph;
            t8 -= (float)(int)t8; t4 -= (float)(int)t4;
            float x;
            if (K.brass)
                x = K.l16 * blep_pulse(ph, dt, i16, 0.5f) + K.l8 * blep_pulse(t8, d8, i8, 0.5f) + K.l4 * blep_pulse(t4, d4, i4, 0.5f);
            else
                x = K.l16 * blep_saw(ph, dt, i16) + K.l8 * blep_saw(t8, d8, i8) + K.l4 * blep_saw(t4, d4, i4);
            ph += dt; if (ph >= 1.f) ph -= 1.f;
            amp += astep;
            buf[i] += x * amp;
        }
        v->ph = ph; v->amp = amp;
    }
    (void)any;

    /* Phaser: Allpass-Koeffizient im Steuertakt aus dem LFO */
    s_ph_lfo += p[ST_PH_RATE] / CTRL_RATE;
    if (s_ph_lfo >= 1.f) s_ph_lfo -= 1.f;
    float sweep = 1.f - 2.f * fabsf(s_ph_lfo - 0.5f) * 2.f;            /* Dreieck -1..1 */
    float fc = 250.f * exp2f(2.7f * (sweep + 1.f) * 0.5f);              /* 250 Hz .. 1,6 kHz */
    float w = tanf(PI_F * fc / SR), ac = (w - 1.f) / (w + 1.f);

    const float base = 0.0055f * SR, d_slow = 0.0022f * SR, d_fast = 0.00035f * SR;
    for (int i = 0; i < CTRL_DIV; i++) {
        /* Klangfilter 12 dB */
        s_lp1 += K.lp * (buf[i] - s_lp1);
        s_lp2 += K.lp * (s_lp1 - s_lp2);
        float x = s_lp2;

        /* Ensemble: drei modulierte Verzögerungen, 120° versetzt */
        if (K.ens > 0.f) {
            s_ens[s_ens_w] = x;
            s_ens_slow += 0.63f / SR; if (s_ens_slow >= 1.f) s_ens_slow -= 1.f;
            s_ens_fast += 6.3f / SR;  if (s_ens_fast >= 1.f) s_ens_fast -= 1.f;
            float wet = 0.f;
            for (int k = 0; k < 3; k++) {
                float o = (float)k * (1.f / 3.f);
                float d = base + d_slow * sine_lu(s_ens_slow + o) + d_fast * sine_lu(s_ens_fast + o);
                wet += ens_read(d);
            }
            s_ens_w = (s_ens_w + 1) & (ENS_LEN - 1);
            x = x * (1.f - 0.55f * K.ens) + wet * (0.42f * K.ens);
        }

        /* Phaser: 4 Allpässe erster Ordnung mit Rückkopplung */
        if (K.ph_mix > 0.f) {
            float y = x + K.ph_fb * s_ph_fbz + 1e-20f;
            for (int k = 0; k < 4; k++) {
                float o = ac * y + s_ap[k];
                s_ap[k] = y - ac * o;
                y = o;
            }
            s_ph_fbz = y;
            x = x + K.ph_mix * (y - x) * 0.5f;
        }
        mono[i] += x;
    }
}

const engine_t eng_str = {
    .name = "String Machine", .defs = s_defs,
    .reset = str_reset, .note_on = str_note_on, .note_off = str_note_off,
    .release_all = str_release_all, .kill = str_kill,
    .prepare = str_prepare, .block = str_block, .active = str_active,
};
