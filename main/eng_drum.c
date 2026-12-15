/*
 * Engine 5: Drums - synthetisches Drumkit im Stil der Drumcomputer der 80er.
 *
 * Alle Instrumente werden synthetisch erzeugt (keine Samples). Belegung wie
 * bei General MIDI:
 *   35/36 Bassdrum   37 Rimshot   38/40 Snare   39 Clap
 *   41/43 Tom tief   45/47 Tom mitte   48/50 Tom hoch
 *   42/44 Hi-Hat zu  46 Hi-Hat offen (wird von der geschlossenen abgewürgt)
 *   49/51/52/55/57/59 Becken   56 Cowbell
 * Note-Off wird ignoriert (One-Shots). Velocity bestimmt die Lautstärke,
 * im Sequencer wirkt Accent damit wie bei den Vorbildern.
 */
#include "synth_dsp.h"

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(D_KICK_TUNE)  = {"d_kick_tune", "Tune", "Bassdrum", "Hz", 30, 120, 52, 0, CURVE_LOG, "", 102},
    S(D_KICK_DECAY) = {"d_kick_decay", "Decay", "Bassdrum", "s", 0.08f, 1.5f, 0.45f, 0, CURVE_LOG, "", 103},
    S(D_KICK_PUNCH) = {"d_kick_punch", "Punch", "Bassdrum", "%", 0, 1, 0.55f, 0, CURVE_LIN, "", 104},
    S(D_KICK_CLICK) = {"d_kick_click", "Klick", "Bassdrum", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 105},
    S(D_KICK_LVL)   = {"d_kick_lvl", "Pegel", "Bassdrum", "%", 0, 1, 0.9f, 0, CURVE_LIN, "", 106},

    S(D_SN_TUNE)    = {"d_sn_tune", "Tune", "Snare & Clap", "st", -12, 12, 0, 0, CURVE_LIN, "", 107},
    S(D_SN_DECAY)   = {"d_sn_decay", "Ton-Decay", "Snare & Clap", "s", 0.05f, 1, 0.15f, 0, CURVE_LOG, "", 108},
    S(D_SN_SNAPPY)  = {"d_sn_snappy", "Snappy", "Snare & Clap", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 109},
    S(D_SN_NDECAY)  = {"d_sn_ndecay", "Rausch-Decay", "Snare & Clap", "s", 0.05f, 0.8f, 0.22f, 0, CURVE_LOG, "", 110},
    S(D_SN_LVL)     = {"d_sn_lvl", "Snare-Pegel", "Snare & Clap", "%", 0, 1, 0.8f, 0, CURVE_LIN, "", 111},
    S(D_CP_TONE)    = {"d_cp_tone", "Clap-Klang", "Snare & Clap", "Hz", 600, 3000, 1200, 0, CURVE_LOG, "", 112},
    S(D_CP_DECAY)   = {"d_cp_decay", "Clap-Decay", "Snare & Clap", "s", 0.08f, 1, 0.3f, 0, CURVE_LOG, "", 113},
    S(D_CP_LVL)     = {"d_cp_lvl", "Clap-Pegel", "Snare & Clap", "%", 0, 1, 0.75f, 0, CURVE_LIN, "", 114},

    S(D_TOM_TUNE)   = {"d_tom_tune", "Tune", "Toms", "st", -12, 12, 0, 0, CURVE_LIN, "", 115},
    S(D_TOM_DECAY)  = {"d_tom_decay", "Decay", "Toms", "s", 0.08f, 1.2f, 0.4f, 0, CURVE_LOG, "", 116},
    S(D_TOM_LVL)    = {"d_tom_lvl", "Pegel", "Toms", "%", 0, 1, 0.7f, 0, CURVE_LIN, "", 117},

    S(D_HH_TUNE)    = {"d_hh_tune", "Tune", "Hi-Hats & Becken", "st", -12, 12, 0, 0, CURVE_LIN, "", 118},
    S(D_HH_TONE)    = {"d_hh_tone", "Klang", "Hi-Hats & Becken", "Hz", 3000, 12000, 7000, 0, CURVE_LOG, "", 119},
    S(D_CH_DECAY)   = {"d_ch_decay", "Decay zu", "Hi-Hats & Becken", "s", 0.015f, 0.3f, 0.05f, 0, CURVE_LOG, "", 24},
    S(D_OH_DECAY)   = {"d_oh_decay", "Decay offen", "Hi-Hats & Becken", "s", 0.1f, 2, 0.45f, 0, CURVE_LOG, "", 25},
    S(D_HH_LVL)     = {"d_hh_lvl", "Hi-Hat-Pegel", "Hi-Hats & Becken", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 26},
    S(D_CY_DECAY)   = {"d_cy_decay", "Becken-Decay", "Hi-Hats & Becken", "s", 0.4f, 5, 1.6f, 0, CURVE_LOG, "", 27},
    S(D_CY_LVL)     = {"d_cy_lvl", "Becken-Pegel", "Hi-Hats & Becken", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 28},

    S(D_RIM_LVL)    = {"d_rim_lvl", "Rimshot", "Percussion", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 29},
    S(D_CB_TUNE)    = {"d_cb_tune", "Cowbell-Tune", "Percussion", "st", -12, 12, 0, 0, CURVE_LIN, "", 20},
    S(D_CB_LVL)     = {"d_cb_lvl", "Cowbell", "Percussion", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 21},
};

enum { I_KICK, I_SNARE, I_CLAP, I_TOM_L, I_TOM_M, I_TOM_H, I_HAT, I_CYM, I_RIM, I_COW, I_N };

typedef struct { float ic1, ic2; } svf_t;
typedef struct { float a1, a2, a3, k; } svfc_t;

typedef struct {
    bool  active;
    float vel;
    int   t;                    /* Samples seit dem Anschlag */
    float e1, e2, e3;           /* Hüllkurven */
    float ph1, ph2;
    float z;                    /* Filterzustand */
    svf_t f;
    bool  open;                 /* Hi-Hat: offen */
} drum_t;

static drum_t s_d[I_N];
static float  s_mph[6];          /* Phasen der "Metall"-Oszillatoren (Hats/Becken) */

static struct {
    const float *p;
    float vs;
    float k_kamp, k_kpitch, k_click, kick_f, punch;
    float k_sn_t, k_sn_n, sn_r, snappy;
    float k_cp_tail;
    svfc_t cp_bp, hh_bp, cy_bp, cb_bp;
    float k_tom, tom_r;
    float k_ch, k_oh, k_cy, hh_hp, hh_r;
    float cb_r;
    float lvl[I_N];
} K;

static inline float decay_k(float seconds) { return expf(-1.f / (fmaxf(seconds, 0.0005f) * SR)); }
#define DONE 0.002f      /* ab ca. -54 dB gilt ein Instrument als verklungen */

static void svf_coef(svfc_t *c, float fc, float q)
{
    float g = tanf(PI_F * clampf(fc, 20.f, 0.45f * SR) / SR);
    c->k = 1.f / q;
    c->a1 = 1.f / (1.f + g * (g + c->k));
    c->a2 = g * c->a1;
    c->a3 = g * c->a2;
}

static inline float svf_bp(svf_t *s, const svfc_t *c, float x)
{
    float v3 = x - s->ic2;
    float v1 = c->a1 * s->ic1 + c->a2 * v3;
    float v2 = s->ic2 + c->a2 * s->ic1 + c->a3 * v3;
    s->ic1 = 2.f * v1 - s->ic1;
    s->ic2 = 2.f * v2 - s->ic2;
    return v1;
}

static int map_note(uint8_t n, bool *open)
{
    *open = false;
    switch (n) {
    case 35: case 36: return I_KICK;
    case 37: return I_RIM;
    case 38: case 40: return I_SNARE;
    case 39: return I_CLAP;
    case 41: case 43: return I_TOM_L;
    case 45: case 47: return I_TOM_M;
    case 48: case 50: return I_TOM_H;
    case 42: case 44: return I_HAT;
    case 46: *open = true; return I_HAT;
    case 49: case 51: case 52: case 55: case 57: case 59: return I_CYM;
    case 56: return I_COW;
    default: return -1;
    }
}

static void drum_note_on(uint8_t note, uint8_t vel, const float *p)
{
    bool open;
    int i = map_note(note, &open);
    if (i < 0) return;
    drum_t *d = &s_d[i];
    float vs = p[P_VEL_SENS];
    bool was = d->active;
    d->active = true;
    d->vel = (1.f - vs) + vs * ((float)vel / 127.f);
    d->t = 0;
    d->e1 = d->e2 = d->e3 = 1.f;
    d->open = open;
    if (!was) { d->ph1 = d->ph2 = 0.f; d->z = 0.f; d->f.ic1 = d->f.ic2 = 0.f; }
    if (i == I_KICK) d->ph1 = 0.f;     /* Bassdrum startet immer mit gleicher Phase: druckvoller */
}

static void drum_note_off(uint8_t note, const float *p) { (void)note; (void)p; }
static void drum_release_all(void) {}
static void drum_kill(void) { memset(s_d, 0, sizeof(s_d)); }
static void drum_reset(void) { drum_kill(); memset(s_mph, 0, sizeof(s_mph)); }

static int drum_active(void)
{
    int n = 0;
    for (int i = 0; i < I_N; i++) n += s_d[i].active;
    return n;
}

static void drum_prepare(const float *p, const synth_ctx_t *c)
{
    (void)c;
    K.p = p;
    K.kick_f = p[D_KICK_TUNE];
    K.punch = p[D_KICK_PUNCH];
    K.k_kamp = decay_k(p[D_KICK_DECAY] * 0.2f);
    K.k_kpitch = decay_k(0.012f + 0.03f * K.punch);
    K.k_click = decay_k(0.003f);
    K.sn_r = exp2f(p[D_SN_TUNE] / 12.f);
    K.k_sn_t = decay_k(p[D_SN_DECAY] * 0.2f);
    K.k_sn_n = decay_k(p[D_SN_NDECAY] * 0.2f);
    K.snappy = p[D_SN_SNAPPY];
    K.k_cp_tail = decay_k(p[D_CP_DECAY] * 0.2f);
    svf_coef(&K.cp_bp, p[D_CP_TONE], 2.5f);
    K.tom_r = exp2f(p[D_TOM_TUNE] / 12.f);
    K.k_tom = decay_k(p[D_TOM_DECAY] * 0.2f);
    K.hh_r = exp2f(p[D_HH_TUNE] / 12.f);
    K.k_ch = decay_k(p[D_CH_DECAY] * 0.2f);
    K.k_oh = decay_k(p[D_OH_DECAY] * 0.2f);
    K.k_cy = decay_k(p[D_CY_DECAY] * 0.2f);
    K.hh_hp = 1.f - expf(-2.f * PI_F * p[D_HH_TONE] / SR);
    svf_coef(&K.hh_bp, p[D_HH_TONE] * 1.3f, 1.2f);
    svf_coef(&K.cy_bp, 5500.f * K.hh_r, 0.8f);
    K.cb_r = exp2f(p[D_CB_TUNE] / 12.f);
    svf_coef(&K.cb_bp, 2640.f * K.cb_r, 2.f);
    K.lvl[I_KICK] = p[D_KICK_LVL];
    K.lvl[I_SNARE] = p[D_SN_LVL];
    K.lvl[I_CLAP] = p[D_CP_LVL];
    K.lvl[I_TOM_L] = K.lvl[I_TOM_M] = K.lvl[I_TOM_H] = p[D_TOM_LVL];
    K.lvl[I_HAT] = p[D_HH_LVL];
    K.lvl[I_CYM] = p[D_CY_LVL];
    K.lvl[I_RIM] = p[D_RIM_LVL];
    K.lvl[I_COW] = p[D_CB_LVL];
}

/* Summe sechs unharmonischer Rechtecke wie in den analogen Hi-Hats */
static inline float metal(float r)
{
    static const float f[6] = {205.3f, 304.4f, 369.6f, 522.7f, 540.f, 800.f};
    float s = 0.f;
    for (int k = 0; k < 6; k++) {
        s_mph[k] += f[k] * r * (1.f / SR);
        if (s_mph[k] >= 1.f) s_mph[k] -= 1.f;
        s += s_mph[k] < 0.5f ? 1.f : -1.f;
    }
    return s * (1.f / 6.f);
}

static DSP_HOT_MORE void drum_block(float *mono)
{
    static const float tom_f[3] = {82.f, 118.f, 165.f};
    const float clap_gap = 0.009f * SR, clap_tail = 0.027f * SR, k_burst = decay_k(0.0025f);

    for (int i = 0; i < CTRL_DIV; i++) {
        float out = 0.f;
        drum_t *d;

        /* Bassdrum: Sinus mit Tonhöhen-Hüllkurve + Klick */
        d = &s_d[I_KICK];
        if (d->active) {
            float f = K.kick_f * (1.f + K.punch * 5.f * d->e2);
            d->ph1 += f / SR; if (d->ph1 >= 1.f) d->ph1 -= 1.f;
            float y = sine_lu(d->ph1) * d->e1 + d->e3 * K.p[D_KICK_CLICK] * (0.6f * rnd() + 0.8f);
            out += softclip(1.4f * y) * K.lvl[I_KICK] * d->vel;
            d->e1 *= K.k_kamp; d->e2 *= K.k_kpitch; d->e3 *= K.k_click;
            if (d->e1 < DONE) d->active = false;
        }

        /* Snare: zwei Töne + hochpassgefiltertes Rauschen */
        d = &s_d[I_SNARE];
        if (d->active) {
            d->ph1 += 185.f * K.sn_r / SR; if (d->ph1 >= 1.f) d->ph1 -= 1.f;
            d->ph2 += 330.f * K.sn_r / SR; if (d->ph2 >= 1.f) d->ph2 -= 1.f;
            float n = rnd();
            d->z += 0.18f * (n - d->z);
            float tone = (0.6f * sine_lu(d->ph1) + 0.4f * sine_lu(d->ph2)) * d->e1 * (1.f - 0.45f * K.snappy);
            float noise = (n - d->z) * d->e2 * K.snappy * 1.1f;
            out += (tone + noise) * K.lvl[I_SNARE] * d->vel;
            d->e1 *= K.k_sn_t; d->e2 *= K.k_sn_n;
            if (d->e1 < DONE && d->e2 < DONE) d->active = false;
        }

        /* Clap: gefiltertes Rauschen, drei kurze Stöße + Ausklang */
        d = &s_d[I_CLAP];
        if (d->active) {
            float env;
            if (d->t < (int)clap_tail) {
                if (d->t > 0 && d->t % (int)clap_gap == 0) d->e1 = 1.f;
                env = d->e1; d->e1 *= k_burst;
            } else {
                env = d->e2 * 0.8f; d->e2 *= K.k_cp_tail;
                if (d->e2 < DONE) d->active = false;
            }
            out += svf_bp(&d->f, &K.cp_bp, rnd()) * env * 2.2f * K.lvl[I_CLAP] * d->vel;
            d->t++;
        }

        /* Toms: Sinus mit leichtem Tonhöhenabfall */
        for (int k = 0; k < 3; k++) {
            d = &s_d[I_TOM_L + k];
            if (!d->active) continue;
            float f = tom_f[k] * K.tom_r * (1.f + 0.35f * d->e2);
            d->ph1 += f / SR; if (d->ph1 >= 1.f) d->ph1 -= 1.f;
            float y = sine_lu(d->ph1) * d->e1 + rnd() * d->e3 * 0.15f;
            out += y * K.lvl[I_TOM_L + k] * d->vel;
            d->e1 *= K.k_tom; d->e2 *= 0.99965f; d->e3 *= 0.997f;
            if (d->e1 < DONE) d->active = false;
        }

        /* Hi-Hat und Becken aus derselben Metall-Quelle */
        bool hat = s_d[I_HAT].active, cym = s_d[I_CYM].active, cow = s_d[I_COW].active;
        if (hat || cym) {
            float m = metal(K.hh_r);
            if (hat) {
                d = &s_d[I_HAT];
                float x = svf_bp(&d->f, &K.hh_bp, m + 0.25f * rnd());
                d->z += K.hh_hp * (x - d->z);
                out += (x - d->z) * d->e1 * 1.6f * K.lvl[I_HAT] * d->vel;
                d->e1 *= d->open ? K.k_oh : K.k_ch;
                if (d->e1 < DONE) d->active = false;
            }
            if (cym) {
                d = &s_d[I_CYM];
                float x = svf_bp(&d->f, &K.cy_bp, 0.6f * m + 0.5f * rnd());
                float env = d->e1 * (0.75f + 0.25f * d->e2);
                out += x * env * 1.2f * K.lvl[I_CYM] * d->vel;
                d->e1 *= K.k_cy; d->e2 *= 0.9995f;
                if (d->e1 < DONE) d->active = false;
            }
        }

        /* Rimshot: zwei hohe, sehr kurze Töne + Klick */
        d = &s_d[I_RIM];
        if (d->active) {
            d->ph1 += 1700.f / SR; if (d->ph1 >= 1.f) d->ph1 -= 1.f;
            d->ph2 += 480.f / SR; if (d->ph2 >= 1.f) d->ph2 -= 1.f;
            float y = (0.6f * sine_lu(d->ph1) + 0.5f * sine_lu(d->ph2)) * d->e1 + rnd() * d->e2 * 0.5f;
            out += y * K.lvl[I_RIM] * d->vel;
            d->e1 *= 0.9965f; d->e2 *= 0.98f;
            if (d->e1 < DONE) d->active = false;
        }

        /* Cowbell: zwei Rechtecke durch Bandpass, schneller + langsamer Abfall */
        if (cow) {
            d = &s_d[I_COW];
            d->ph1 += 540.f * K.cb_r / SR; if (d->ph1 >= 1.f) d->ph1 -= 1.f;
            d->ph2 += 800.f * K.cb_r / SR; if (d->ph2 >= 1.f) d->ph2 -= 1.f;
            float x = (d->ph1 < 0.5f ? 0.5f : -0.5f) + (d->ph2 < 0.5f ? 0.5f : -0.5f);
            float y = svf_bp(&d->f, &K.cb_bp, x) * (0.6f * d->e1 + 0.4f * d->e2);
            out += y * 1.4f * K.lvl[I_COW] * d->vel;
            d->e1 *= 0.9986f; d->e2 *= 0.99983f;
            if (d->e2 < DONE) d->active = false;
        }

        mono[i] += out * 1.4f;
    }
}

const engine_t eng_drum = {
    .name = "Drums", .defs = s_defs,
    .reset = drum_reset, .note_on = drum_note_on, .note_off = drum_note_off,
    .release_all = drum_release_all, .kill = drum_kill,
    .prepare = drum_prepare, .block = drum_block, .active = drum_active,
};
