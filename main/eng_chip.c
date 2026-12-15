/*
 * Engine 11: Chiptune - im Stil der 8-Bit-Soundchips der Heimcomputer und
 * Spielkonsolen.
 *
 * 4 Stimmen mit Puls (PWM), 4-Bit-Dreieck, Sägezahn, Rauschen (rückgekoppeltes
 * Schieberegister, folgt der Tonhöhe) oder Puls+Dreieck, bewusst ohne
 * Bandbegrenzung. ADSR, gemeinsames Multimode-Filter, verzögertes Vibrato,
 * Arpeggio (gehaltene Töne werden schnell durchlaufen, typischer Akkord-
 * Klang aus einer Stimme), Bitcrusher und Samplerate-Reduktion.
 */
#include "synth_dsp.h"

#define VOICES 4

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(CH_WAVE)       = {"ch_wave", "Wellenform", "Oszillator", "", 0, 4, 0, 1, CURVE_ENUM, "Puls|Dreieck|Säge|Rauschen|Puls+Dreieck", 102},
    S(CH_PW)         = {"ch_pw", "Pulsbreite", "Oszillator", "%", 0.05f, 0.5f, 0.25f, 0, CURVE_LIN, "", 103},
    S(CH_PWM_RATE)   = {"ch_pwm_rate", "PWM-Rate", "Oszillator", "Hz", 0.1f, 10, 1.5f, 0, CURVE_LOG, "", 104},
    S(CH_PWM_DEPTH)  = {"ch_pwm_depth", "PWM-Tiefe", "Oszillator", "%", 0, 1, 0, 0, CURVE_LIN, "", 105},
    S(CH_A)          = {"cha_a", "Attack", "Hüllkurve", "s", 0.001f, 3, 0.002f, 0, CURVE_LOG, "", 73},
    S(CH_D)          = {"cha_d", "Decay", "Hüllkurve", "s", 0.005f, 5, 0.3f, 0, CURVE_LOG, "", 75},
    S(CH_S)          = {"cha_s", "Sustain", "Hüllkurve", "%", 0, 1, 0.7f, 0, CURVE_LIN, "", 79},
    S(CH_R)          = {"cha_r", "Release", "Hüllkurve", "s", 0.005f, 5, 0.15f, 0, CURVE_LOG, "", 72},
    S(CH_FLT)        = {"ch_flt", "Filter", "Filter", "", 0, 3, 0, 1, CURVE_ENUM, "Aus|LP|BP|HP", 106},
    S(CH_CUTOFF)     = {"ch_cutoff", "Cutoff", "Filter", "Hz", 60, 12000, 1500, 0, CURVE_LOG, "", 74},
    S(CH_RESO)       = {"ch_reso", "Resonanz", "Filter", "%", 0, 1, 0.4f, 0, CURVE_LIN, "", 71},
    S(CH_ARP)        = {"ch_arp", "Arpeggio", "Arpeggio & Vibrato", "", 0, 2, 0, 1, CURVE_ENUM, "Aus|Auf|Auf+Ab", 107},
    S(CH_ARP_RATE)   = {"ch_arp_rate", "Arp-Tempo", "Arpeggio & Vibrato", "Hz", 4, 60, 25, 0, CURVE_LOG, "", 108},
    S(CH_VIB)        = {"ch_vib", "Vibrato", "Arpeggio & Vibrato", "%", 0, 1, 0, 0, CURVE_LIN, "", 77},
    S(CH_VIB_DELAY)  = {"ch_vib_delay", "Vibrato-Verzögerung", "Arpeggio & Vibrato", "s", 0, 2, 0.3f, 0, CURVE_LIN, "", 109},
    S(CH_BITS)       = {"ch_bits", "Bits", "Lo-Fi", "", 2, 16, 8, 1, CURVE_LIN, "", 110},
    S(CH_DOWNSAMPLE) = {"ch_downsample", "Samplerate-Teiler", "Lo-Fi", "", 1, 16, 1, 1, CURVE_LIN, "", 111},
};

typedef struct {
    bool     active, held;
    uint8_t  note;
    uint32_t age;
    float    velgain, ph, nacc, nval, amp, vib_t;
    uint32_t lfsr;
    env_t    env;
} voice_t;

static voice_t     s_v[VOICES];
static notestack_t s_ns;
static uint32_t    s_age;
static float       s_pwm_ph, s_vib_ph, s_arp_t, s_ic1, s_ic2, s_hold;
static int         s_arp_i, s_arp_dir = 1, s_ds_n;

static struct {
    const float *p;
    int   wave, flt, arp, ds;
    float ca, cd, cr, sus, a1, a2, a3, k, q, bend, vib;
} K;

static void ch_trigger(voice_t *v, uint8_t note, uint8_t vel, const float *p)
{
    if (!v->active) { memset(v, 0, sizeof(*v)); v->lfsr = 0x7FFF; }
    v->active = v->held = true;
    v->note = note;
    v->age = ++s_age;
    float vs = p[P_VEL_SENS];
    v->velgain = (1.f - vs) + vs * ((float)vel / 127.f);
    v->env.stage = ENV_ATTACK;
    v->vib_t = 0.f;
}

static void ch_note_on(uint8_t note, uint8_t vel, const float *p)
{
    const int NV = vlim(VOICES);
    bool any = s_ns.cnt > 0;
    ns_push(&s_ns, note, vel);
    if ((int)p[CH_ARP]) {
        /* Arpeggio: eine Stimme läuft durch alle gehaltenen Töne */
        if (!any) { s_arp_i = 0; s_arp_t = 0.f; s_arp_dir = 1; ch_trigger(&s_v[0], note, vel, p); }
        return;
    }
    int idx = -1;
    for (int i = 0; i < NV && idx < 0; i++) if (s_v[i].active && s_v[i].note == note) idx = i;
    for (int i = 0; i < NV && idx < 0; i++) if (!s_v[i].active) idx = i;
    if (idx < 0) {
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < NV; i++) if (s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }
    ch_trigger(&s_v[idx], note, vel, p);
}

static void ch_note_off(uint8_t note, const float *p)
{
    ns_remove(&s_ns, note);
    if ((int)p[CH_ARP]) {
        if (s_ns.cnt == 0 && s_v[0].held) { s_v[0].held = false; s_v[0].env.stage = ENV_RELEASE; }
        return;
    }
    for (int i = 0; i < VOICES; i++)
        if (s_v[i].active && s_v[i].held && s_v[i].note == note) { s_v[i].held = false; s_v[i].env.stage = ENV_RELEASE; }
}

static void ch_release_all(void)
{
    s_ns.cnt = 0;
    for (int i = 0; i < VOICES; i++) if (s_v[i].active) { s_v[i].held = false; s_v[i].env.stage = ENV_RELEASE; }
}

static void ch_kill(void) { memset(s_v, 0, sizeof(s_v)); s_ns.cnt = 0; }
static void ch_reset(void) { ch_kill(); s_ic1 = s_ic2 = s_hold = 0.f; }

static int ch_active(void)
{
    int n = 0;
    for (int i = 0; i < VOICES; i++) n += s_v[i].active;
    return n;
}

static void ch_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    K.wave = (int)p[CH_WAVE];
    K.flt = (int)p[CH_FLT];
    K.arp = (int)p[CH_ARP];
    K.ds = (int)p[CH_DOWNSAMPLE];
    K.ca = env_ca(p[CH_A]); K.cd = env_cdr(p[CH_D]); K.cr = env_cdr(p[CH_R]); K.sus = p[CH_S];
    float g = tanf(PI_F * clampf(p[CH_CUTOFF], 20.f, 0.45f * SR) / SR);
    K.k = 2.f - 1.9f * p[CH_RESO];
    K.a1 = 1.f / (1.f + g * (g + K.k)); K.a2 = g * K.a1; K.a3 = g * K.a2;
    K.q = (float)(1 << ((int)p[CH_BITS] - 1));
    K.bend = c->bend;
    K.vib = p[CH_VIB] * 0.6f + c->mod * 0.5f;
}

static DSP_HOT_MORE void ch_block(float *mono)
{
    const float *p = K.p;
    s_pwm_ph += p[CH_PWM_RATE] / CTRL_RATE; if (s_pwm_ph >= 1.f) s_pwm_ph -= 1.f;
    s_vib_ph += 6.f / CTRL_RATE;            if (s_vib_ph >= 1.f) s_vib_ph -= 1.f;
    float pw = clampf(p[CH_PW] + p[CH_PWM_DEPTH] * 0.22f * sine_lu(s_pwm_ph), 0.03f, 0.5f);
    float vib = sine_lu(s_vib_ph);

    /* Arpeggio-Schritt */
    if (K.arp && s_ns.cnt > 1 && s_v[0].active && s_v[0].held) {
        s_arp_t += p[CH_ARP_RATE] / CTRL_RATE;
        if (s_arp_t >= 1.f) {
            s_arp_t -= 1.f;
            uint8_t sorted[NS_MAX];
            int n = s_ns.cnt;
            memcpy(sorted, s_ns.n, n);
            for (int a = 1; a < n; a++) for (int b = a; b > 0 && sorted[b] < sorted[b - 1]; b--) { uint8_t t = sorted[b]; sorted[b] = sorted[b - 1]; sorted[b - 1] = t; }
            if (K.arp == 1) s_arp_i = (s_arp_i + 1) % n;
            else {
                s_arp_i += s_arp_dir;
                if (s_arp_i >= n - 1) { s_arp_i = n - 1; s_arp_dir = -1; }
                if (s_arp_i <= 0) { s_arp_i = 0; s_arp_dir = 1; }
            }
            if (s_arp_i >= n) s_arp_i = 0;
            s_v[0].note = sorted[s_arp_i];
        }
    }

    float buf[CTRL_DIV] = {0};
    for (int vi = 0; vi < VOICES; vi++) {
        voice_t *v = &s_v[vi];
        if (!v->active) continue;
        env_tick(&v->env, K.ca, K.cd, K.sus, K.cr);
        if (v->env.stage == ENV_IDLE) { v->active = false; continue; }
        v->vib_t += 1.f / CTRL_RATE;
        float vd = v->vib_t > p[CH_VIB_DELAY] ? K.vib : 0.f;
        float f = note_hz((float)v->note + K.bend + vd * vib), dt = fminf(f / SR, 0.45f);
        float target = v->env.level * v->velgain * 1.0f;
        float astep = (target - v->amp) * (1.f / CTRL_DIV), amp = v->amp, ph = v->ph;
        for (int i = 0; i < CTRL_DIV; i++) {
            float x;
            switch (K.wave) {
            case 0:  x = ph < pw ? 1.f : -1.f; break;
            case 1:  x = floorf((1.f - 4.f * fabsf(ph - 0.5f)) * 7.5f) / 7.5f; break;   /* 4-Bit-Dreieck */
            case 2:  x = 2.f * ph - 1.f; break;
            case 3:
                v->nacc += dt * 16.f;
                while (v->nacc >= 1.f) {
                    v->nacc -= 1.f;
                    uint32_t bit = (v->lfsr ^ (v->lfsr >> 1)) & 1u;
                    v->lfsr = (v->lfsr >> 1) | (bit << 14);
                    v->nval = (v->lfsr & 1u) ? 1.f : -1.f;
                }
                x = v->nval; break;
            default: x = 0.6f * (ph < pw ? 1.f : -1.f) + 0.6f * (floorf((1.f - 4.f * fabsf(ph - 0.5f)) * 7.5f) / 7.5f); break;
            }
            ph += dt; if (ph >= 1.f) ph -= 1.f;
            amp += astep;
            buf[i] += x * amp;
        }
        v->ph = ph; v->amp = amp;
    }

    for (int i = 0; i < CTRL_DIV; i++) {
        float x = buf[i];
        if (K.flt) {
            float v3 = x - s_ic2, v1 = K.a1 * s_ic1 + K.a2 * v3, v2 = s_ic2 + K.a2 * s_ic1 + K.a3 * v3;
            s_ic1 = 2.f * v1 - s_ic1; s_ic2 = 2.f * v2 - s_ic2;
            x = K.flt == 1 ? v2 : K.flt == 2 ? v1 * K.k : x - K.k * v1 - v2;
        }
        /* Samplerate-Reduktion und Bitcrusher */
        if (++s_ds_n >= K.ds) { s_ds_n = 0; s_hold = x; }
        x = K.ds > 1 ? s_hold : x;
        if (K.q < 32768.f) x = floorf(clampf(x, -1.f, 1.f) * K.q + 0.5f) / K.q;
        mono[i] += x;
    }
}

const engine_t eng_chip = {
    .name = "Chiptune", .defs = s_defs,
    .reset = ch_reset, .note_on = ch_note_on, .note_off = ch_note_off,
    .release_all = ch_release_all, .kill = ch_kill,
    .prepare = ch_prepare, .block = ch_block, .active = ch_active,
};
