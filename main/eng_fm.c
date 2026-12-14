/*
 * Engine 4: FM 4-OP - im Stil der 4-Operator-FM-Synths der 80er.
 *
 * 8 Stimmen, 4 Operatoren mit je Ratio (+ Fein), Pegel, Wellenform
 * (Sine/Half/Abs/Quarter) und eigener ADSR-Hüllkurve. 8 Algorithmen,
 * Feedback auf Operator 4, Velocity auf die Modulatoren (Helligkeit),
 * LFO für Vibrato und Tremolo. Bei Modulatoren bestimmt der Pegel den
 * Modulationsindex, bei Trägern die Lautstärke.
 *
 * Algorithmen (Pfeil = moduliert, unten = Träger):
 *   1: 4→3→2→1       2: (3+4)→2→1     3: 3→2→1, 4→1     4: 4→3→1, 2→1
 *   5: 2→1, 4→3      6: 4→(1,2,3)     7: 4→3, 1, 2       8: 1, 2, 3, 4
 */
#include "synth_dsp.h"

#define S(x) [(x) - P_ENGINE_BASE]
#define WAVES "Sine|Half|Abs|Quarter"
#define OPDEFS(op, N, G, lvl, cc_ratio, cc_lvl)                                                                  \
    S(FM_OP(op, OP_RATIO)) = {"fm" N "_ratio", "Ratio", G, "", 0.5f, 16, 1, 0.5f, CURVE_LIN, "", cc_ratio},      \
    S(FM_OP(op, OP_FINE))  = {"fm" N "_fine", "Fein", G, "", 0, 0.99f, 0, 0.01f, CURVE_LIN, "", -1},              \
    S(FM_OP(op, OP_LVL))   = {"fm" N "_lvl", "Pegel", G, "%", 0, 1, lvl, 0, CURVE_LIN, "", cc_lvl},             \
    S(FM_OP(op, OP_WAVE))  = {"fm" N "_wave", "Welle", G, "", 0, 3, 0, 1, CURVE_ENUM, WAVES, -1},               \
    S(FM_OP(op, OP_A))     = {"fm" N "_a", "Attack", G, "s", 0.001f, 5, 0.002f, 0, CURVE_LOG, "", -1},           \
    S(FM_OP(op, OP_D))     = {"fm" N "_d", "Decay", G, "s", 0.005f, 10, 1.2f, 0, CURVE_LOG, "", -1},             \
    S(FM_OP(op, OP_S))     = {"fm" N "_s", "Sustain", G, "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},               \
    S(FM_OP(op, OP_R))     = {"fm" N "_r", "Release", G, "s", 0.005f, 10, 0.3f, 0, CURVE_LOG, "", -1}

static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(FM_ALG)       = {"fm_alg", "Algorithmus", "Algorithmus & LFO", "", 0, 7, 4, 1, CURVE_ENUM, "1|2|3|4|5|6|7|8", 102},
    S(FM_FB)        = {"fm_fb", "Feedback Op 4", "Algorithmus & LFO", "%", 0, 1, 0, 0, CURVE_LIN, "", 103},
    S(FM_VELMOD)    = {"fm_velmod", "Velocity → Modulatoren", "Algorithmus & LFO", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 104},
    S(FM_LFO_RATE)  = {"fm_lfo_rate", "LFO-Rate", "Algorithmus & LFO", "Hz", 0.1f, 20, 5.5f, 0, CURVE_LOG, "", 76},
    S(FM_LFO_PITCH) = {"fm_lfo_pitch", "LFO → Tonhöhe", "Algorithmus & LFO", "%", 0, 1, 0, 0, CURVE_LIN, "", 77},
    S(FM_LFO_AMP)   = {"fm_lfo_amp", "LFO → Lautstärke", "Algorithmus & LFO", "%", 0, 1, 0, 0, CURVE_LIN, "", 105},
    OPDEFS(0, "1", "Operator 1", 0.8f, 112, 108),
    OPDEFS(1, "2", "Operator 2", 0.35f, 113, 109),
    OPDEFS(2, "3", "Operator 3", 0.f, 114, 110),
    OPDEFS(3, "4", "Operator 4", 0.f, 115, 111),
};

/* Träger je Algorithmus (Bit 0 = Operator 1) */
static const uint8_t s_carriers[8] = {0x1, 0x1, 0x1, 0x1, 0x5, 0x7, 0x7, 0xF};

typedef struct {
    bool     active, held;
    uint8_t  note;
    uint32_t age;
    float    velgain, modvel;
    float    ph[4], amp[4];
    float    fb1, fb2;
    env_t    env[4];
} voice_t;

static voice_t  s_v[SYNTH_MAX_VOICES];
static uint32_t s_age;
static float    s_lfo_ph, s_dc_x, s_dc_y;

static struct {
    const float *p;
    int   alg, wave[4];
    uint8_t car;
    float ratio[4], lvl[4], ca[4], cd[4], cr[4], sus[4];
    float fb, velmod, norm, lfo_pitch, lfo_amp, bend;
} K;

static inline float wave(int w, float t)
{
    if (w == 0) return sine_lu(t);     /* häufigster Fall: sine_lu nimmt jede positive Phase */
    t -= (float)(int)t;                 /* t ist immer positiv */
    float s = sine_lu(t);
    switch (w) {
    case 0:  return s;
    case 1:  return t < 0.5f ? s : 0.f;
    case 2:  return fabsf(s);
    default: return (t < 0.25f || (t >= 0.5f && t < 0.75f)) ? fabsf(s) : 0.f;
    }
}

static void fm_note_on(uint8_t note, uint8_t vel, const float *p)
{
    const int NV = vlim(SYNTH_MAX_VOICES);
    int idx = -1;
    for (int i = 0; i < NV && idx < 0; i++) if (s_v[i].active && s_v[i].note == note) idx = i;
    for (int i = 0; i < NV && idx < 0; i++) if (!s_v[i].active) idx = i;
    if (idx < 0) {
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < NV; i++)
            if (!s_v[i].held && s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }
    if (idx < 0) {
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < NV; i++) if (s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }
    voice_t *v = &s_v[idx];
    if (!v->active) {
        memset(v, 0, sizeof(*v));
        for (int k = 0; k < 4; k++) v->ph[k] = 0.25f;   /* Sinus startet bei 1: weicher Einsatz bei hohem Index */
    }
    v->active = v->held = true;
    v->note = note;
    v->age = ++s_age;
    float vn = (float)vel / 127.f, vs = p[P_VEL_SENS], vm = p[FM_VELMOD];
    v->velgain = (1.f - vs) + vs * vn;
    v->modvel = (1.f - vm) + vm * vn;
    for (int k = 0; k < 4; k++) v->env[k].stage = ENV_ATTACK;
}

static void fm_note_off(uint8_t note, const float *p)
{
    (void)p;
    for (int i = 0; i < SYNTH_MAX_VOICES; i++)
        if (s_v[i].active && s_v[i].held && s_v[i].note == note) {
            s_v[i].held = false;
            for (int k = 0; k < 4; k++) s_v[i].env[k].stage = ENV_RELEASE;
        }
}

static void fm_release_all(void)
{
    for (int i = 0; i < SYNTH_MAX_VOICES; i++)
        if (s_v[i].active) { s_v[i].held = false; for (int k = 0; k < 4; k++) s_v[i].env[k].stage = ENV_RELEASE; }
}

static void fm_kill(void) { memset(s_v, 0, sizeof(s_v)); }
static void fm_reset(void) { fm_kill(); s_lfo_ph = s_dc_x = s_dc_y = 0.f; }

static int fm_active(void)
{
    int n = 0;
    for (int i = 0; i < SYNTH_MAX_VOICES; i++) n += s_v[i].active;
    return n;
}

static void fm_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    K.alg = (int)p[FM_ALG] & 7;
    K.car = s_carriers[K.alg];
    int ncar = 0;
    for (int k = 0; k < 4; k++) {
        K.ratio[k] = p[FM_OP(k, OP_RATIO)] + p[FM_OP(k, OP_FINE)];
        K.lvl[k] = p[FM_OP(k, OP_LVL)];
        K.wave[k] = (int)p[FM_OP(k, OP_WAVE)] & 3;
        K.ca[k] = env_ca(p[FM_OP(k, OP_A)]);
        K.cd[k] = env_cdr(p[FM_OP(k, OP_D)]);
        K.cr[k] = env_cdr(p[FM_OP(k, OP_R)]);
        K.sus[k] = p[FM_OP(k, OP_S)];
        ncar += (K.car >> k) & 1;
    }
    K.norm = 1.f / sqrtf((float)ncar);
    K.fb = p[FM_FB] * 0.32f;
    K.lfo_pitch = p[FM_LFO_PITCH] * p[FM_LFO_PITCH] * 1.5f + c->mod * 0.5f;
    K.lfo_amp = p[FM_LFO_AMP] * 0.5f;
    K.bend = c->bend;
}

static float    s_os[2 * CTRL_DIV];   /* Qualitätsstufe: doppelte Rate */
static hb2_t    s_hb;
static bool     s_hq_on;

static DSP_HOT void fm_block(float *mono)
{
    s_lfo_ph += K.p[FM_LFO_RATE] / CTRL_RATE;
    if (s_lfo_ph >= 1.f) s_lfo_ph -= 1.f;
    float lfo = sine_lu(s_lfo_ph);
    float trem = 1.f - K.lfo_amp * (1.f + lfo);
    float pitch = K.bend + lfo * K.lfo_pitch;

    /* Qualitätsstufe (nur bei 1–2 Stimmen): 2-fach überabgetastet, weniger Aliasing bei hohem Index */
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

        bool alive = false;
        float dt[4], step[4];
        float f0 = note_hz((float)v->note + pitch);
        for (int k = 0; k < 4; k++) {
            env_tick(&v->env[k], K.ca[k], K.cd[k], K.sus[k], K.cr[k]);
            bool car = (K.car >> k) & 1;
            if (car && v->env[k].stage != ENV_IDLE) alive = true;
            /* Träger: Lautstärke; Modulator: Index in Perioden (bis ca. 2,2) */
            float target = car ? v->env[k].level * K.lvl[k] * v->velgain * K.norm * trem
                               : v->env[k].level * K.lvl[k] * K.lvl[k] * 2.2f * v->modvel;
            step[k] = (target - v->amp[k]) * ainv;
            dt[k] = fminf(f0 * K.ratio[k] / SR, 0.49f) * osr;
        }
        if (!alive) { v->active = false; continue; }

        float p1 = v->ph[0], p2 = v->ph[1], p3 = v->ph[2], p4 = v->ph[3];
        float a1 = v->amp[0], a2 = v->amp[1], a3 = v->amp[2], a4 = v->amp[3];
        float fb1 = v->fb1, fb2 = v->fb2, e4 = v->env[3].level;
        const int *w = K.wave;
        for (int i = 0; i < N; i++) {
            a1 += step[0]; a2 += step[1]; a3 += step[2]; a4 += step[3];
            float r4 = wave(w[3], p4 + 8.f + K.fb * (fb1 + fb2));
            fb2 = fb1; fb1 = r4 * e4;
            float o4 = r4 * a4, o3, o2, o1, out;
            switch (K.alg) {
            case 0:  o3 = wave(w[2], p3 + 8.f + o4) * a3; o2 = wave(w[1], p2 + 8.f + o3) * a2;
                     out = wave(w[0], p1 + 8.f + o2) * a1; break;
            case 1:  o3 = wave(w[2], p3 + 8.f) * a3; o2 = wave(w[1], p2 + 8.f + o3 + o4) * a2;
                     out = wave(w[0], p1 + 8.f + o2) * a1; break;
            case 2:  o3 = wave(w[2], p3 + 8.f) * a3; o2 = wave(w[1], p2 + 8.f + o3) * a2;
                     out = wave(w[0], p1 + 8.f + o2 + o4) * a1; break;
            case 3:  o3 = wave(w[2], p3 + 8.f + o4) * a3; o2 = wave(w[1], p2 + 8.f) * a2;
                     out = wave(w[0], p1 + 8.f + o2 + o3) * a1; break;
            case 4:  o2 = wave(w[1], p2 + 8.f) * a2; o1 = wave(w[0], p1 + 8.f + o2) * a1;
                     out = o1 + wave(w[2], p3 + 8.f + o4) * a3; break;
            case 5:  out = wave(w[0], p1 + 8.f + o4) * a1 + wave(w[1], p2 + 8.f + o4) * a2
                         + wave(w[2], p3 + 8.f + o4) * a3; break;
            case 6:  out = wave(w[0], p1 + 8.f) * a1 + wave(w[1], p2 + 8.f) * a2
                         + wave(w[2], p3 + 8.f + o4) * a3; break;
            default: out = wave(w[0], p1 + 8.f) * a1 + wave(w[1], p2 + 8.f) * a2
                         + wave(w[2], p3 + 8.f) * a3 + o4; break;
            }
            p1 += dt[0]; if (p1 >= 1.f) p1 -= 1.f;
            p2 += dt[1]; if (p2 >= 1.f) p2 -= 1.f;
            p3 += dt[2]; if (p3 >= 1.f) p3 -= 1.f;
            p4 += dt[3]; if (p4 >= 1.f) p4 -= 1.f;
            dst[i] += out;
        }
        v->ph[0] = p1; v->ph[1] = p2; v->ph[2] = p3; v->ph[3] = p4;
        v->amp[0] = a1; v->amp[1] = a2; v->amp[2] = a3; v->amp[3] = a4;
        v->fb1 = fb1; v->fb2 = fb2;
    }

    if (hq) hb2_decim_add(&s_hb, s_os, mono, CTRL_DIV);

    /* Gleichanteil der Abs/Quarter-Wellen entfernen */
    for (int i = 0; i < CTRL_DIV; i++) {
        float x = mono[i];
        s_dc_y = x - s_dc_x + 0.9985f * s_dc_y;
        s_dc_x = x;
        mono[i] = s_dc_y;
    }
}

const engine_t eng_fm = {
    .name = "FM 4-OP", .defs = s_defs,
    .reset = fm_reset, .note_on = fm_note_on, .note_off = fm_note_off,
    .release_all = fm_release_all, .kill = fm_kill,
    .prepare = fm_prepare, .block = fm_block, .active = fm_active,
};
