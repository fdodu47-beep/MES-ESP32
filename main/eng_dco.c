/*
 * Engine 3: Poly DCO - im Stil der polyphonen Synths der frühen 80er.
 *
 * 6 Stimmen. Pro Stimme ein Oszillator, dessen Sägezahn, Puls (mit PWM aus
 * LFO, Hüllkurve oder manuell) und Sub-Oszillator (Rechteck, 1 Oktave tiefer)
 * gleichzeitig klingen können, dazu Rauschen. Fester Hochpass (4 Stufen),
 * 24-dB-Filter, eine ADSR-Hüllkurve für Filter und VCA (VCA wahlweise Gate),
 * globaler Dreieck-LFO mit Einschwing-Verzögerung. Der Chorus der Effekt-
 * Kette ist diesem Vorbild nachgebaut.
 */
#include "synth_dsp.h"

#define VOICES 6

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(J_RANGE)     = {"j_range", "Lage", "DCO", "", 0, 2, 1, 1, CURVE_ENUM, "16'|8'|4'", 102},
    S(J_SAW)       = {"j_saw", "Sägezahn", "DCO", "", 0, 1, 1, 1, CURVE_ENUM, "Aus|An", 103},
    S(J_PULSE)     = {"j_pulse", "Puls", "DCO", "", 0, 1, 0, 1, CURVE_ENUM, "Aus|An", 104},
    S(J_PW)        = {"j_pw", "Pulsbreite / PWM", "DCO", "%", 0, 1, 0.4f, 0, CURVE_LIN, "", 105},
    S(J_PWM_SRC)   = {"j_pwm_src", "PWM-Quelle", "DCO", "", 0, 2, 1, 1, CURVE_ENUM, "Manuell|LFO|Hüllkurve", 106},
    S(J_SUB)       = {"j_sub", "Sub-Oszillator", "DCO", "%", 0, 1, 0, 0, CURVE_LIN, "", 107},
    S(J_NOISE)     = {"j_noise", "Rauschen", "DCO", "%", 0, 1, 0, 0, CURVE_LIN, "", 108},

    S(J_HPF)       = {"j_hpf", "Hochpass", "Filter", "", 0, 3, 0, 1, CURVE_ENUM, "0|1|2|3", 109},
    S(J_CUTOFF)    = {"j_cutoff", "Cutoff", "Filter", "Hz", 30, 18000, 2200, 0, CURVE_LOG, "", 74},
    S(J_RESO)      = {"j_reso", "Resonanz", "Filter", "%", 0, 1, 0.15f, 0, CURVE_LIN, "", 71},
    S(J_ENV)       = {"j_env", "Hüllkurve", "Filter", "%", 0, 1, 0.35f, 0, CURVE_LIN, "", 22},
    S(J_ENV_POL)   = {"j_env_pol", "Polarität", "Filter", "", 0, 1, 0, 1, CURVE_ENUM, "Normal|Invers", 110},
    S(J_LFO_FLT)   = {"j_lfo_flt", "LFO", "Filter", "%", 0, 1, 0, 0, CURVE_LIN, "", 29},
    S(J_KEYTRACK)  = {"j_keytrack", "Keytracking", "Filter", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 23},

    S(J_VCA)       = {"j_vca", "VCA", "Hüllkurve", "", 0, 1, 0, 1, CURVE_ENUM, "Hüllkurve|Gate", 111},
    S(J_A)         = {"jenv_a", "Attack", "Hüllkurve", "s", 0.001f, 3, 0.003f, 0, CURVE_LOG, "", 73},
    S(J_D)         = {"jenv_d", "Decay", "Hüllkurve", "s", 0.002f, 10, 0.6f, 0, CURVE_LOG, "", 75},
    S(J_S)         = {"jenv_s", "Sustain", "Hüllkurve", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 79},
    S(J_R)         = {"jenv_r", "Release", "Hüllkurve", "s", 0.002f, 10, 0.4f, 0, CURVE_LOG, "", 72},

    S(J_LFO_RATE)  = {"j_lfo_rate", "Rate", "LFO", "Hz", 0.1f, 20, 3, 0, CURVE_LOG, "", 76},
    S(J_LFO_DELAY) = {"j_lfo_delay", "Delay", "LFO", "s", 0, 3, 0, 0, CURVE_LIN, "", 112},
    S(J_LFO_PITCH) = {"j_lfo_pitch", "LFO → DCO", "LFO", "%", 0, 1, 0, 0, CURVE_LIN, "", 77},
};

typedef struct {
    bool     active, held;
    uint8_t  note;
    uint32_t age;
    float    velgain;
    float    ph, phs;            /* Haupt- und Sub-Phase */
    float    hpz, amp, gate;
    env_t    env;
    ladder_t lad;
    fcache_t c_hz;               /* Merker: nur bei Änderung neu rechnen */
    ladder_cache_t c_lad;
} voice_t;

static voice_t  s_v[VOICES];
static uint32_t s_age;
static float    s_lfo_ph, s_lfo_amp;   /* LFO und Einschwing-Hüllkurve */
static int      s_held;                 /* gehaltene Tasten */

static struct {
    const float *p;
    float oct, saw, pulse, pw, sub, noise, pre;
    int   pwm_src, vca_gate;
    float hp_a;
    float ca, cd, cr, sus;
    float env_amt, lfo_flt, kt, reso, lfo_pitch, bend, lfo_dly_inc, outgain;
} K;

static void voice_release(voice_t *v) { v->held = false; v->env.stage = ENV_RELEASE; }

static void dco_note_on(uint8_t note, uint8_t vel, const float *p)
{
    const int NV = vlim(VOICES);
    int idx = -1;
    for (int i = 0; i < NV && idx < 0; i++) if (s_v[i].active && s_v[i].note == note) idx = i;
    for (int i = 0; i < NV && idx < 0; i++) if (!s_v[i].active) idx = i;
    if (idx < 0) {
        float best = 2.f;
        for (int i = 0; i < NV; i++)
            if (s_v[i].env.stage == ENV_RELEASE && s_v[i].env.level < best) { best = s_v[i].env.level; idx = i; }
    }
    if (idx < 0) {
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < NV; i++) if (s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }
    if (s_held == 0) s_lfo_amp = 0.f;        /* LFO-Delay startet mit der ersten Taste */
    voice_t *v = &s_v[idx];
    if (!v->active) memset(v, 0, sizeof(*v));
    if (!v->held) s_held++;
    v->active = v->held = true;
    v->note = note;
    v->age = ++s_age;
    float vs = p[P_VEL_SENS];
    v->velgain = (1.f - vs) + vs * ((float)vel / 127.f);
    v->env.stage = ENV_ATTACK;
}

static void dco_note_off(uint8_t note, const float *p)
{
    (void)p;
    for (int i = 0; i < VOICES; i++)
        if (s_v[i].active && s_v[i].held && s_v[i].note == note) { voice_release(&s_v[i]); if (s_held) s_held--; }
}

static void dco_release_all(void)
{
    for (int i = 0; i < VOICES; i++) if (s_v[i].active) voice_release(&s_v[i]);
    s_held = 0;
}

static void dco_kill(void) { memset(s_v, 0, sizeof(s_v)); s_held = 0; }
static void dco_reset(void) { dco_kill(); s_lfo_ph = 0.f; s_lfo_amp = 0.f; }

static int dco_active(void)
{
    int n = 0;
    for (int i = 0; i < VOICES; i++) n += s_v[i].active;
    return n;
}

static void dco_prepare(const float *p, const synth_ctx_t *c)
{
    static const float hp_hz[4] = {0.f, 160.f, 420.f, 1000.f};
    K.p = p;
    K.oct = 12.f * ((int)p[J_RANGE] - 1);
    K.saw = (int)p[J_SAW] ? 1.f : 0.f;
    K.pulse = (int)p[J_PULSE] ? 1.f : 0.f;
    K.pw = p[J_PW]; K.pwm_src = (int)p[J_PWM_SRC];
    K.sub = p[J_SUB]; K.noise = p[J_NOISE];
    K.pre = 0.38f * (1.f + 3.f * p[P_DRIVE]);
    int hp = (int)p[J_HPF] & 3;
    K.hp_a = hp ? 1.f - expf(-2.f * PI_F * hp_hz[hp] / SR) : 0.f;
    K.ca = env_ca(p[J_A]); K.cd = env_cdr(p[J_D]); K.cr = env_cdr(p[J_R]); K.sus = p[J_S];
    K.vca_gate = (int)p[J_VCA];
    K.env_amt = p[J_ENV] * 7.f * ((int)p[J_ENV_POL] ? -1.f : 1.f);
    K.lfo_flt = p[J_LFO_FLT] * 3.f;
    K.kt = p[J_KEYTRACK];
    K.reso = p[J_RESO];
    K.lfo_pitch = p[J_LFO_PITCH] * p[J_LFO_PITCH] * 3.f + c->mod * 0.5f;
    K.bend = c->bend;
    K.lfo_dly_inc = p[J_LFO_DELAY] > 0.01f ? 1.f / (p[J_LFO_DELAY] * CTRL_RATE) : 1.f;
    K.outgain = 2.4f * (1.f + 0.9f * K.reso);
}

static DSP_HOT void dco_block(float *mono)
{
    const float *p = K.p;
    s_lfo_ph += p[J_LFO_RATE] / CTRL_RATE;
    if (s_lfo_ph >= 1.f) s_lfo_ph -= 1.f;
    s_lfo_amp = fminf(1.f, s_lfo_amp + K.lfo_dly_inc);
    float lfo = (1.f - 4.f * fabsf(s_lfo_ph - 0.5f)) * s_lfo_amp;
    const float gate_c = env_coef(0.002f);

    for (int vi = 0; vi < VOICES; vi++) {
        voice_t *v = &s_v[vi];
        if (!v->active) continue;
        env_tick(&v->env, K.ca, K.cd, K.sus, K.cr);
        v->gate += ((v->held ? 1.f : 0.f) - v->gate) * gate_c;
        if (K.vca_gate ? (!v->held && v->gate < 0.0005f) : (v->env.stage == ENV_IDLE)) { v->active = false; continue; }

        float note = (float)v->note + K.oct + K.bend + lfo * K.lfo_pitch;
        float dt = clampf(note_hz_c(&v->c_hz, note) / SR, 1e-6f, 0.45f), idt = 1.f / dt;
        float dts = dt * 0.5f, idts = 1.f / dts;

        float pwm = K.pwm_src == 0 ? 1.f : K.pwm_src == 1 ? (0.5f + 0.5f * lfo) : v->env.level;
        float pw = 0.5f - 0.45f * K.pw * pwm;

        float fc = p[J_CUTOFF] * exp2f(K.env_amt * v->env.level + K.lfo_flt * lfo
                                       + K.kt * ((float)v->note - 60.f) / 12.f);
        const bool hq = g_hq;              /* Qualitätsstufe: Ladder voll nichtlinear, 2-fach */
        const ladder_coef_t lc = ladder_coef_c(&v->c_lad, fc, K.reso, hq ? 2 : 1);

        float level = K.vca_gate ? v->gate : v->env.level;
        float target = level * v->velgain * K.outgain;
        float astep = (target - v->amp) * (1.f / CTRL_DIV);

        for (int i = 0; i < CTRL_DIV; i++) {
            float x = 0.f;
            if (K.saw > 0.f)   x += blep_saw(v->ph, dt, idt);
            if (K.pulse > 0.f) x += blep_pulse(v->ph, dt, idt, pw);
            if (K.sub > 0.f)   x += K.sub * blep_pulse(v->phs, dts, idts, 0.5f);
            if (K.noise > 0.f) x += K.noise * rnd();
            v->ph += dt;   if (v->ph >= 1.f) v->ph -= 1.f;
            v->phs += dts; if (v->phs >= 1.f) v->phs -= 1.f;
            if (K.hp_a > 0.f) { v->hpz += K.hp_a * (x - v->hpz); x -= v->hpz; }
            float y = hq ? ladder_nl2(&v->lad, &lc, x * K.pre) : ladder_lin(&v->lad, &lc, x * K.pre);
            v->amp += astep;
            mono[i] += y * v->amp;
        }
    }
}

const engine_t eng_dco = {
    .name = "Poly DCO", .defs = s_defs,
    .reset = dco_reset, .note_on = dco_note_on, .note_off = dco_note_off,
    .release_all = dco_release_all, .kill = dco_kill,
    .prepare = dco_prepare, .block = dco_block, .active = dco_active,
};
