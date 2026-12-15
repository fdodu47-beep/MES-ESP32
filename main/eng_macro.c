/*
 * Engine 8: Macro Osc - angelehnt an moderne Makro-Oszillator-Module.
 *
 * 8 Klangmodelle, jedes mit drei Reglern Harmonics / Timbre / Morph, deren
 * Bedeutung vom Modell abhängt. Danach ein Lowpass-Gate (Hüllkurve öffnet
 * Lautstärke und, je nach "Farbe", zugleich ein Tiefpassfilter), wahlweise
 * perkussiv oder gehalten. 6 Stimmen.
 *
 *   VA         Säge + Puls, Harmonics = Verstimmung, Timbre = Pulsbreite, Morph = Mischung
 *   Wavefolder Dreieck/Sinus durch Wellenfalter, Timbre = Faltung, Harmonics = Asymmetrie
 *   FM 2-OP    Harmonics = Ratio, Timbre = Index, Morph = Feedback
 *   Formant    Vokale a-e-i-o-u (Timbre), Harmonics = Formant-Verschiebung, Morph = Schärfe
 *   Additiv    8 Harmonische, Timbre = Helligkeit, Harmonics = ungerade/gerade, Morph = Spektralspitze
 *   Akkord     4 Sägezähne, Harmonics = Akkordtyp, Timbre = Spreizung, Morph = Säge → Dreieck
 *   Schwarm    6 Sägezähne, Timbre = Verstimmung, Harmonics = Oktavanteil, Morph = Unruhe
 *   Rauschen   Rauschen durch resonantes Filter am Notenton, Timbre = Resonanz,
 *              Harmonics = LP → BP → HP, Morph = Sample-&-Hold-Anteil
 */
#include "synth_dsp.h"

#define VOICES 6

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(MC_MODEL)      = {"mc_model", "Modell", "Modell", "", 0, 7, 0, 1, CURVE_ENUM,
                        "VA|Wavefolder|FM 2-OP|Formant|Additiv|Akkord|Schwarm|Rauschen", 102},
    S(MC_HARM)       = {"mc_harm", "Harmonics", "Modell", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 103},
    S(MC_TIMBRE)     = {"mc_timbre", "Timbre", "Modell", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 104},
    S(MC_MORPH)      = {"mc_morph", "Morph", "Modell", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 105},
    S(MC_ENV_TIMBRE) = {"mc_env_timbre", "Hüllkurve → Timbre", "Modulation", "%", -1, 1, 0.3f, 0, CURVE_LIN, "", 106},
    S(MC_ENV_MORPH)  = {"mc_env_morph", "Hüllkurve → Morph", "Modulation", "%", -1, 1, 0, 0, CURVE_LIN, "", 107},
    S(MC_LFO_RATE)   = {"mc_lfo_rate", "LFO-Rate", "Modulation", "Hz", 0.05f, 20, 0.8f, 0, CURVE_LOG, "", 76},
    S(MC_LFO_TIMBRE) = {"mc_lfo_timbre", "LFO → Timbre", "Modulation", "%", 0, 1, 0, 0, CURVE_LIN, "", 108},
    S(MC_DECAY)      = {"mc_decay", "Decay", "Lowpass-Gate", "s", 0.03f, 6, 0.6f, 0, CURVE_LOG, "", 75},
    S(MC_SUSTAIN)    = {"mc_sustain", "Halten", "Lowpass-Gate", "", 0, 1, 1, 1, CURVE_ENUM, "Aus|An", 109},
    S(MC_LPG_COLOR)  = {"mc_lpg_color", "Farbe (VCA ↔ LPG)", "Lowpass-Gate", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 110},
};

typedef struct {
    bool     active, held;
    uint8_t  note;
    uint32_t age;
    float    velgain;
    float    ph[6], fb, d1, d2, f1ph, f2ph, sh, shph;
    float    env, amp, lp1, lp2, lpc;
    float    ic1, ic2;
    /* Merker: teure Steuergrößen nur bei Änderung neu rechnen */
    fcache_t c_hz;
    float    c_e, c_lpf;                 /* Lowpass-Gate: Hüllkurve → Koeffizient (c_lpf == 0: ungültig) */
    float    c_T, c_H, c_M, c_f0;        /* Additiv: Eingänge der Obertonberechnung */
    float    c_a[8], c_norm;             /* c_norm == 0: ungültig */
    int      c_nk;
} voice_t;

static voice_t  s_v[VOICES];
static uint32_t s_age;
static float    s_lfo_ph;

static struct {
    const float *p;
    int   model;
    float a, dec, rel, bend, color;
    bool  sus;
} K;

static void mc_note_on(uint8_t note, uint8_t vel, const float *p)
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
    if (!v->active) {
        memset(v, 0, sizeof(*v));
        for (int k = 0; k < 6; k++) { v->ph[k] = (float)(g_noise >> 8) * (1.f / 16777216.f); rnd(); }
    }
    v->active = v->held = true;
    v->note = note;
    v->age = ++s_age;
    float vs = p[P_VEL_SENS];
    v->velgain = (1.f - vs) + vs * ((float)vel / 127.f);
    v->amp = v->amp;   /* Anschlag: Hüllkurve steigt ab aktuellem Pegel */
    v->env = fmaxf(v->env, 0.f);
    v->lpc = 1.f;      /* Attack-Phase */
}

static void mc_note_off(uint8_t note, const float *p)
{
    (void)p;
    for (int i = 0; i < VOICES; i++) if (s_v[i].active && s_v[i].held && s_v[i].note == note) s_v[i].held = false;
}

static void mc_release_all(void) { for (int i = 0; i < VOICES; i++) s_v[i].held = false; }
static void mc_kill(void) { memset(s_v, 0, sizeof(s_v)); }
static void mc_reset(void) { mc_kill(); s_lfo_ph = 0.f; }

static int mc_active(void)
{
    int n = 0;
    for (int i = 0; i < VOICES; i++) n += s_v[i].active;
    return n;
}

static void mc_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    K.model = (int)p[MC_MODEL] & 7;
    K.a = env_coef(0.002f);
    K.dec = env_cdr(p[MC_DECAY]);
    K.rel = env_cdr(fminf(p[MC_DECAY], 0.6f));
    K.sus = (int)p[MC_SUSTAIN] != 0;
    K.color = p[MC_LPG_COLOR];
    K.bend = c->bend + c->mod * 0.f;
}

/* Dreieck-Faltung: hält den Pegel bei starker Verstärkung in -1..1 */
static inline float fold(float x)
{
    float t = x * 0.25f + 0.25f;
    t -= floorf(t);
    return 4.f * fabsf(t - 0.5f) - 1.f;
}

static const float s_vowel[5][2] = { {730, 1090}, {530, 1840}, {270, 2290}, {570, 840}, {300, 870} };   /* a e i o u */
static const int8_t s_chords[8][4] = { {0, 12, 24, 36}, {0, 7, 12, 19}, {0, 4, 7, 12}, {0, 3, 7, 12},
                                       {0, 4, 7, 11}, {0, 3, 7, 10}, {0, 5, 7, 12}, {0, 4, 7, 14} };

static DSP_HOT_MORE void mc_block(float *mono)
{
    const float *p = K.p;
    s_lfo_ph += p[MC_LFO_RATE] / CTRL_RATE;
    if (s_lfo_ph >= 1.f) s_lfo_ph -= 1.f;
    float lfo = sine_lu(s_lfo_ph);

    for (int vi = 0; vi < VOICES; vi++) {
        voice_t *v = &s_v[vi];
        if (!v->active) continue;

        /* Lowpass-Gate-Hüllkurve: schneller Anstieg, dann Decay (bzw. Halten solange gedrückt) */
        if (v->lpc > 0.f) { v->env += (1.05f - v->env) * K.a; if (v->env >= 1.f) { v->env = 1.f; v->lpc = 0.f; } }
        else if (v->held && K.sus) { /* halten */ }
        else v->env -= v->env * (v->held ? K.dec : (K.sus ? K.rel : K.dec));
        if (v->env < 0.0005f && v->lpc <= 0.f) { v->active = false; continue; }
        float e = v->env;

        float H = p[MC_HARM];
        float T = clampf(p[MC_TIMBRE] + p[MC_ENV_TIMBRE] * e + p[MC_LFO_TIMBRE] * 0.5f * lfo, 0.f, 1.f);
        float M = clampf(p[MC_MORPH] + p[MC_ENV_MORPH] * e, 0.f, 1.f);
        float note = (float)v->note + K.bend;
        float f0 = note_hz_c(&v->c_hz, note), dt = clampf(f0 / SR, 1e-6f, 0.45f), idt = 1.f / dt;

        /* Lowpass-Gate: Grenzfrequenz folgt der Hüllkurve, Farbe mischt reines VCA und LPG */
        if (e != v->c_e || v->c_lpf == 0.f) { v->c_e = e; v->c_lpf = 1.f - expf(-2.f * PI_F * (60.f * exp2f(e * 8.5f)) / SR); }
        const float lpf = v->c_lpf;
        float target = e * v->velgain * (1.f - K.color * (1.f - e) * 0.5f);
        float astep = (target - v->amp) * (1.f / CTRL_DIV), amp = v->amp;

        float buf[CTRL_DIV];
        switch (K.model) {
        case 0: {   /* VA */
            float dt2 = fminf(dt * exp2f(H * 0.5f / 12.f), 0.45f), idt2 = 1.f / dt2, pw = 0.5f - 0.45f * T;
            /* Morph ganz auf einer Seite: nur das hörbare Paar rechnen */
            const bool sw = M < 1.f, pu = M > 0.f;
            for (int i = 0; i < CTRL_DIV; i++) {
                float a = 0.f, b = 0.f;
                if (sw) a = blep_saw(v->ph[0], dt, idt) + 0.5f * blep_saw(v->ph[1], dt2, idt2);
                if (pu) b = blep_pulse(v->ph[1], dt2, idt2, pw) + 0.5f * blep_pulse(v->ph[0], dt, idt, pw);
                buf[i] = 0.7f * ((1.f - M) * a + M * b);
                v->ph[0] += dt; if (v->ph[0] >= 1.f) v->ph[0] -= 1.f;
                v->ph[1] += dt2; if (v->ph[1] >= 1.f) v->ph[1] -= 1.f;
            }
            break;
        }
        case 1: {   /* Wavefolder */
            float gain = 1.f + T * 7.f, bias = H * 0.8f;
            for (int i = 0; i < CTRL_DIV; i++) {
                float x = M <= 0.f ? tri(v->ph[0]) : M >= 1.f ? sine_lu(v->ph[0])
                        : (1.f - M) * tri(v->ph[0]) + M * sine_lu(v->ph[0]);
                buf[i] = 0.8f * fold(x * gain + bias);
                v->ph[0] += dt; if (v->ph[0] >= 1.f) v->ph[0] -= 1.f;
            }
            break;
        }
        case 2: {   /* FM 2-OP */
            static const float ratio[8] = {0.5f, 1, 1.5f, 2, 3, 4, 5, 7};
            float r = ratio[(int)(H * 7.99f)], idx = T * T * 3.f, fbk = M * 0.4f, dtm = fminf(dt * r, 0.45f);
            for (int i = 0; i < CTRL_DIV; i++) {
                float m = sine_lu(v->ph[1] + 8.f + fbk * v->fb);
                v->fb = m;
                buf[i] = 0.85f * sine_lu(v->ph[0] + 8.f + idx * m);
                v->ph[0] += dt; if (v->ph[0] >= 1.f) v->ph[0] -= 1.f;
                v->ph[1] += dtm; if (v->ph[1] >= 1.f) v->ph[1] -= 1.f;
            }
            break;
        }
        case 3: {   /* Formant: zwei Formant-Schwinger, je Grundperiode neu gestartet */
            float vp = T * 3.999f;
            int vi0 = (int)vp;
            float vf = vp - (float)vi0, shift = exp2f((H - 0.5f) * 2.f);
            float F1 = (s_vowel[vi0][0] + (s_vowel[vi0 + 1][0] - s_vowel[vi0][0]) * vf) * shift;
            float F2 = (s_vowel[vi0][1] + (s_vowel[vi0 + 1][1] - s_vowel[vi0][1]) * vf) * shift;
            float bw = 60.f + (1.f - M) * 400.f;
            float k1 = expf(-PI_F * bw / SR), k2 = expf(-PI_F * bw * 1.5f / SR);
            for (int i = 0; i < CTRL_DIV; i++) {
                v->ph[0] += dt;
                if (v->ph[0] >= 1.f) { v->ph[0] -= 1.f; v->d1 = v->d2 = 1.f; v->f1ph = v->f2ph = 0.f; }
                v->f1ph += F1 / SR; v->f2ph += F2 / SR;
                buf[i] = 0.9f * (sine_lu(v->f1ph) * v->d1 + 0.6f * sine_lu(v->f2ph) * v->d2);
                v->d1 *= k1; v->d2 *= k2;
                if (v->f1ph > 64.f) v->f1ph -= 64.f;
                if (v->f2ph > 64.f) v->f2ph -= 64.f;
            }
            break;
        }
        case 4: {   /* Additiv */
            /* Obertonstärken (8 powf + 8 expf) nur neu, wenn sich Timbre, Harmonics, Morph oder Tonhöhe ändern */
            if (T != v->c_T || H != v->c_H || M != v->c_M || f0 != v->c_f0 || v->c_norm == 0.f) {
                float norm = 0.f, pk = 1.f + M * 7.f;
                for (int k = 1; k <= 8; k++) {
                    float g = powf((float)k, -(2.f - 2.f * T)) * ((k & 1) ? 1.f : 1.f - H);
                    float d = ((float)k - pk) / 1.2f;
                    g += 0.8f * M * expf(-d * d);
                    if ((float)k * f0 > 0.45f * SR) g = 0.f;
                    v->c_a[k - 1] = g; norm += g;
                }
                v->c_norm = 0.9f / fmaxf(norm, 0.3f);
                int nk = 8; while (nk > 1 && v->c_a[nk - 1] == 0.f) nk--;
                v->c_nk = nk;
                v->c_T = T; v->c_H = H; v->c_M = M; v->c_f0 = f0;
            }
            const float *a = v->c_a, norm = v->c_norm;
            const int nk = v->c_nk;
            for (int i = 0; i < CTRL_DIV; i++) {
                /* Obertöne per Rekursion sin((k+1)x) = 2cos(x)·sin(kx) − sin((k−1)x):
                 * zwei Tabellenzugriffe statt acht */
                float ph = v->ph[0], s1 = sine_lu(ph), c2 = 2.f * sine_lu(ph + 0.25f);
                float sp = 0.f, sk = s1, s = a[0] * s1;
                for (int k = 1; k < nk; k++) { float sn = c2 * sk - sp; sp = sk; sk = sn; s += a[k] * sk; }
                buf[i] = s * norm;
                v->ph[0] += dt; if (v->ph[0] >= 1.f) v->ph[0] -= 1.f;
            }
            break;
        }
        case 5: {   /* Akkord */
            const int8_t *ch = s_chords[(int)(H * 7.99f)];
            float d[4], id[4];
            for (int k = 0; k < 4; k++) {
                float st = ch[k] + ((k == 1 || k == 3) ? 12.f * T * (float)(k >> 1 ? 1 : 0) : 0.f) - ((k == 2) ? 12.f * T : 0.f);
                d[k] = clampf(dt * exp2f(st / 12.f), 1e-6f, 0.45f); id[k] = 1.f / d[k];
            }
            for (int i = 0; i < CTRL_DIV; i++) {
                float s = 0.f;
                for (int k = 0; k < 4; k++) {
                    s += M <= 0.f ? blep_saw(v->ph[k], d[k], id[k]) : M >= 1.f ? tri(v->ph[k])
                       : (1.f - M) * blep_saw(v->ph[k], d[k], id[k]) + M * tri(v->ph[k]);
                    v->ph[k] += d[k]; if (v->ph[k] >= 1.f) v->ph[k] -= 1.f;
                }
                buf[i] = s * 0.32f;
            }
            break;
        }
        case 6: {   /* Schwarm */
            static const float spread[6] = {-1.f, -0.6f, -0.2f, 0.2f, 0.6f, 1.f};
            float d[6], id[6];
            for (int k = 0; k < 6; k++) {
                float st = spread[k] * T * 0.4f + ((k & 1) && H > 0.f ? 12.f * (H > (float)k / 6.f) : 0.f) + M * 0.15f * rnd();
                d[k] = clampf(dt * exp2f(st / 12.f), 1e-6f, 0.45f); id[k] = 1.f / d[k];
            }
            for (int i = 0; i < CTRL_DIV; i++) {
                float s = 0.f;
                for (int k = 0; k < 6; k++) {
                    s += blep_saw(v->ph[k], d[k], id[k]);
                    v->ph[k] += d[k]; if (v->ph[k] >= 1.f) v->ph[k] -= 1.f;
                }
                buf[i] = s * 0.3f;
            }
            break;
        }
        default: {  /* Rauschen durch resonantes Filter am Notenton */
            float g = tanf(PI_F * clampf(f0, 20.f, 0.45f * SR) / SR), k = 2.f - 1.98f * T;
            float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
            float shdt = fminf(dt * 4.f, 1.f);
            for (int i = 0; i < CTRL_DIV; i++) {
                v->shph += shdt;
                if (v->shph >= 1.f) { v->shph -= 1.f; v->sh = rnd(); }
                float x = (1.f - M) * rnd() + M * v->sh;
                float v3 = x - v->ic2, v1 = a1 * v->ic1 + a2 * v3, v2 = v->ic2 + a2 * v->ic1 + a3 * v3;
                v->ic1 = 2.f * v1 - v->ic1; v->ic2 = 2.f * v2 - v->ic2;
                float hp = x - k * v1 - v2;
                float y = H < 0.5f ? v2 + (v1 - v2) * H * 2.f : v1 + (hp - v1) * (H - 0.5f) * 2.f;
                buf[i] = y * 1.4f * sqrtf(k);
            }
            break;
        }
        }

        for (int i = 0; i < CTRL_DIV; i++) {
            amp += astep;
            float x = buf[i] * amp;
            v->lp1 += lpf * (x - v->lp1);
            v->lp2 += lpf * (v->lp1 - v->lp2);
            mono[i] += (x + K.color * (v->lp2 - x)) * 1.5f;
        }
        v->amp = amp;
    }
}

const engine_t eng_macro = {
    .name = "Macro Osc", .defs = s_defs,
    .reset = mc_reset, .note_on = mc_note_on, .note_off = mc_note_off,
    .release_all = mc_release_all, .kill = mc_kill,
    .prepare = mc_prepare, .block = mc_block, .active = mc_active,
};
