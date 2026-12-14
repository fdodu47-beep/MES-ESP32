/*
 * Engine 10: Orgel - im Stil der Tonrad-Orgeln.
 *
 * 12 Stimmen, je 9 Sinus-"Tonräder" in den Fußlagen 16' 5 1/3' 8' 4' 2 2/3'
 * 2' 1 3/5' 1 1/3' 1', eingestellt mit Zugriegeln 0..8 (je Stufe ca. 3 dB).
 * Percussion auf 2. oder 3. Harmonischer (nur beim ersten Anschlag, wie beim
 * Original), Tastenklick, Drive = Übersteuerung, danach Rotor-Effekt mit
 * getrenntem Horn und Bass-Rotor (Amplituden- und Tonhöhenmodulation,
 * langsam/schnell mit Hochlaufzeit). Modulationsrad > 50 % = schnell.
 */
#include "synth_dsp.h"

#define VOICES 12
#define RT_LEN 512

#define S(x) [(x) - P_ENGINE_BASE]
#define DB(i, name, def, cc) S(OR_D1 + i) = {"or_d" #i, name, "Zugriegel", "", 0, 8, def, 1, CURVE_LIN, "", cc}
static const param_def_t s_defs[ENGINE_SLOTS] = {
    DB(0, "16'", 8, 102), DB(1, "5 1/3'", 8, 103), DB(2, "8'", 8, 104), DB(3, "4'", 0, 105), DB(4, "2 2/3'", 0, 106),
    DB(5, "2'", 0, 107), DB(6, "1 3/5'", 0, 108), DB(7, "1 1/3'", 0, 109), DB(8, "1'", 0, 110),
    S(OR_PERC)       = {"or_perc", "Percussion", "Percussion & Klick", "", 0, 2, 0, 1, CURVE_ENUM, "Aus|2nd|3rd", 111},
    S(OR_PERC_FAST)  = {"or_perc_fast", "Abklingen", "Percussion & Klick", "", 0, 1, 1, 1, CURVE_ENUM, "Langsam|Schnell", 112},
    S(OR_PERC_LVL)   = {"or_perc_lvl", "Percussion-Pegel", "Percussion & Klick", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 113},
    S(OR_CLICK)      = {"or_click", "Tastenklick", "Percussion & Klick", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 114},
    S(OR_LESLIE)     = {"or_leslie", "Rotor", "Rotor", "", 0, 2, 1, 1, CURVE_ENUM, "Aus|Langsam|Schnell", 115},
    S(OR_LESLIE_MIX) = {"or_leslie_mix", "Rotor-Intensität", "Rotor", "%", 0, 1, 0.7f, 0, CURVE_LIN, "", 116},
};

/* Harmonische relativ zu 16' */
static const int s_harm[9] = {1, 3, 2, 4, 6, 8, 10, 12, 16};

typedef struct {
    bool     active, held;
    uint8_t  note;
    uint32_t age;
    float    pc, ps;          /* Grundton als Zeiger auf dem Einheitskreis (cos, sin) */
    float    amp, perc, click;
} voice_t;

static voice_t  s_v[VOICES];
static uint32_t s_age;
static int      s_held;
static float    s_horn_ph, s_drum_ph, s_horn_f, s_drum_f, s_xo;
static float    s_rt[RT_LEN];
static int      s_rtw;

static struct {
    const float *p;
    float lvl[9], perc_dec, perc_lvl, drive_pre, drive_post, horn_target, drum_target, mix;
    int   perc_h;
    bool  drive;
    float bend;
} K;

static void or_note_on(uint8_t note, uint8_t vel, const float *p)
{
    const int NV = vlim(VOICES);
    (void)vel; (void)p;
    int idx = -1;
    for (int i = 0; i < NV && idx < 0; i++) if (s_v[i].active && s_v[i].note == note) idx = i;
    for (int i = 0; i < NV && idx < 0; i++) if (!s_v[i].active) idx = i;
    if (idx < 0) {
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < NV; i++) if (s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }
    voice_t *v = &s_v[idx];
    if (!v->active) { memset(v, 0, sizeof(*v)); v->pc = 1.f; }
    v->perc = (s_held == 0) ? 1.f : 0.f;     /* Percussion nur beim ersten Anschlag (Single Trigger) */
    v->click = 1.f;
    if (!v->held) s_held++;
    v->active = v->held = true;
    v->note = note;
    v->age = ++s_age;
}

static void or_note_off(uint8_t note, const float *p)
{
    (void)p;
    for (int i = 0; i < VOICES; i++)
        if (s_v[i].active && s_v[i].held && s_v[i].note == note) { s_v[i].held = false; if (s_held) s_held--; }
}

static void or_release_all(void) { for (int i = 0; i < VOICES; i++) s_v[i].held = false; s_held = 0; }
static void or_kill(void) { memset(s_v, 0, sizeof(s_v)); s_held = 0; }
static void or_reset(void) { or_kill(); memset(s_rt, 0, sizeof(s_rt)); s_horn_f = 0.8f; s_drum_f = 0.7f; }

static int or_active(void)
{
    int n = 0;
    for (int i = 0; i < VOICES; i++) n += s_v[i].active;
    return n;
}

static void or_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    float sum = 0.f;
    for (int i = 0; i < 9; i++) {
        int d = (int)p[OR_D1 + i];
        K.lvl[i] = d ? powf(10.f, (float)(d - 8) * 3.f / 20.f) : 0.f;
        sum += K.lvl[i];
    }
    float norm = 0.38f / fmaxf(1.5f, sqrtf(sum) * 1.2f);
    for (int i = 0; i < 9; i++) K.lvl[i] *= norm;
    K.perc_h = (int)p[OR_PERC] == 1 ? 4 : 6;     /* 2nd = 4', 3rd = 2 2/3' */
    K.perc_lvl = (int)p[OR_PERC] ? p[OR_PERC_LVL] * 0.5f : 0.f;
    K.perc_dec = 1.f - env_cdr((int)p[OR_PERC_FAST] ? 0.25f : 1.0f);
    K.drive = p[P_DRIVE] > 0.f;
    K.drive_pre = 1.f + p[P_DRIVE] * 6.f; K.drive_post = 1.f / (1.f + p[P_DRIVE] * 2.f);
    int les = (int)p[OR_LESLIE];
    bool fast = les == 2 || (les == 1 && c->mod > 0.5f);
    K.horn_target = les ? (fast ? 6.7f : 0.8f) : 0.f;
    K.drum_target = les ? (fast ? 5.8f : 0.66f) : 0.f;
    K.mix = les ? p[OR_LESLIE_MIX] : 0.f;
    K.bend = c->bend;
}

static DSP_HOT void or_block(float *mono)
{
    float buf[CTRL_DIV] = {0};
    const float att = env_coef(0.004f), rel = env_cdr(0.03f);

    for (int vi = 0; vi < VOICES; vi++) {
        voice_t *v = &s_v[vi];
        if (!v->active) continue;
        float target = v->held ? 1.f : 0.f;
        float na = v->held ? v->amp + (target - v->amp) * att : v->amp - v->amp * rel;
        if (!v->held && na < 0.0005f) { v->active = false; continue; }
        float step = (na - v->amp) * (1.f / CTRL_DIV), amp = v->amp;
        float f16 = note_hz((float)v->note - 12.f + K.bend), dt = f16 / SR;
        /* Gewicht je Teilton (Index = Vielfaches des 16'-Grundtons), Percussion dazu */
        float w[17] = {0};
        int hmax = 1;
        for (int k = 0; k < 9; k++)
            if ((float)s_harm[k] * f16 < 0.45f * SR && K.lvl[k] > 0.f) {
                w[s_harm[k]] += K.lvl[k];
                if (s_harm[k] > hmax) hmax = s_harm[k];
            }
        float pl = K.perc_lvl * v->perc;
        if (pl > 0.f && (float)K.perc_h * f16 < 0.45f * SR) { w[K.perc_h] += pl; if (K.perc_h > hmax) hmax = K.perc_h; }
        /* Grundton als Drehung des Zeigers (pc, ps) je Sample; die Teiltöne folgen aus der Rekursion
         * sin(h·x) = 2·cos(x)·sin((h-1)·x) - sin((h-2)·x): zwei Multiplikationen je Teilton statt einer
         * Tabellen-Abfrage. Betrag je Block auf 1 nachführen. */
        float rc = sine_lu(dt + 0.25f), rs = sine_lu(dt);
        { float r = 1.5f - 0.5f * (rc * rc + rs * rs); rc *= r; rs *= r; }
        float pc = v->pc, ps = v->ps;
        {
            float m = pc * pc + ps * ps, r = 1.5f - 0.5f * m;
            pc *= r; ps *= r;
        }
        for (int i = 0; i < CTRL_DIV; i++) {
            float c2 = 2.f * pc, sm2 = 0.f, sm1 = ps, s = w[1] * ps;
            for (int h = 2; h <= hmax; h++) {
                float sh = c2 * sm1 - sm2;
                s += w[h] * sh;
                sm2 = sm1; sm1 = sh;
            }
            if (v->click > 0.001f) { s += v->click * K.p[OR_CLICK] * 0.25f * rnd(); v->click *= 0.992f; }
            float npc = pc * rc - ps * rs;
            ps = ps * rc + pc * rs; pc = npc;
            amp += step;
            buf[i] += s * amp;
        }
        v->pc = pc; v->ps = ps; v->amp = na;
        v->perc *= K.perc_dec;
    }

    /* Rotor: Drehzahlen laufen hoch/runter (Horn schneller als Bass-Rotor) */
    s_horn_f += (K.horn_target - s_horn_f) * 0.0012f;
    s_drum_f += (K.drum_target - s_drum_f) * 0.0004f;
    for (int i = 0; i < CTRL_DIV; i++) {
        float x = buf[i];
        if (K.drive) x = softclip(x * K.drive_pre) * K.drive_post;
        if (K.mix > 0.f) {
            s_horn_ph += s_horn_f / SR; if (s_horn_ph >= 1.f) s_horn_ph -= 1.f;
            s_drum_ph += s_drum_f / SR; if (s_drum_ph >= 1.f) s_drum_ph -= 1.f;
            s_xo += 0.1f * (x - s_xo);                       /* Weiche bei ca. 800 Hz */
            float low = s_xo, high = x - s_xo;
            s_rt[s_rtw] = high;
            float hs = sine_lu(s_horn_ph), d = 24.f + 20.f * K.mix * hs;   /* Doppler ±0,4 ms */
            float rp = (float)s_rtw - d; if (rp < 0.f) rp += RT_LEN;
            int ii = (int)rp, i0 = ii & (RT_LEN - 1), i1 = (i0 + 1) & (RT_LEN - 1);
            float hd = s_rt[i0] + (s_rt[i1] - s_rt[i0]) * (rp - (float)ii);
            s_rtw = (s_rtw + 1) & (RT_LEN - 1);
            float horn = hd * (1.f + 0.35f * K.mix * sine_lu(s_horn_ph + 0.25f));
            float drum = low * (1.f + 0.25f * K.mix * sine_lu(s_drum_ph));
            x = horn + drum;
        }
        mono[i] += x;
    }
}

const engine_t eng_organ = {
    .name = "Orgel", .defs = s_defs,
    .reset = or_reset, .note_on = or_note_on, .note_off = or_note_off,
    .release_all = or_release_all, .kill = or_kill,
    .prepare = or_prepare, .block = or_block, .active = or_active,
};
