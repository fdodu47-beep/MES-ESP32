/*
 * Engine 9: Saiten & Mallets - Physical Modeling.
 *
 *  Saite        Karplus-Strong: Verzögerungsleitung mit Verlustfilter, angeregt
 *               von einem Rauschimpuls; Position = Anzupfpunkt, Struktur =
 *               Steifigkeit (Allpass im Kreis, klingt metallischer).
 *  Marimba, Vibraphon, Glocke, Röhre
 *               Modal-Synthese: 6 Resonatoren mit den Teiltonverhältnissen
 *               des jeweiligen Körpers, angeregt von einem Schlägel-Impuls;
 *               Härte = Schlägel, Position = Anschlagpunkt, Struktur =
 *               Streckung der Teiltöne.
 * Dämpfung: wie schnell der Ton nach dem Loslassen verstummt. Tremolo wie
 * der Motor eines Vibraphons. 8 Stimmen.
 */
#include "synth_dsp.h"

#define VOICES 8
#define KS_LEN 2048
#define MODES  6

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(PL_MODEL)    = {"pl_model", "Modell", "Modell", "", 0, 4, 0, 1, CURVE_ENUM, "Saite|Marimba|Vibraphon|Glocke|Röhre", 102},
    S(PL_DECAY)    = {"pl_decay", "Ausklang", "Modell", "s", 0.1f, 12, 2.5f, 0, CURVE_LOG, "", 75},
    S(PL_BRIGHT)   = {"pl_bright", "Helligkeit", "Modell", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 74},
    S(PL_STRUCT)   = {"pl_struct", "Struktur", "Modell", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 103},
    S(PL_HARD)     = {"pl_hard", "Härte", "Anregung", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 104},
    S(PL_POSITION) = {"pl_position", "Position", "Anregung", "%", 0, 1, 0.25f, 0, CURVE_LIN, "", 105},
    S(PL_DAMP)     = {"pl_damp", "Dämpfung", "Anregung", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", 72},
    S(PL_TREMOLO)  = {"pl_tremolo", "Tremolo", "Anregung", "%", 0, 1, 0, 0, CURVE_LIN, "", 106},
};

/* Teiltonverhältnisse der Körper */
static const float s_ratio[4][MODES] = {
    {1.f, 3.99f, 10.65f, 20.6f, 33.2f, 48.1f},      /* Marimba (gestimmter Holzstab) */
    {1.f, 3.98f, 9.95f, 17.3f, 26.4f, 37.1f},       /* Vibraphon (Aluminiumstab)     */
    {0.56f, 0.92f, 1.19f, 1.71f, 2.0f, 2.74f},      /* Glocke                         */
    {1.f, 2.76f, 5.40f, 8.93f, 13.34f, 18.64f},     /* Röhre (frei schwingend)       */
};

typedef struct {
    bool     active, held;
    uint8_t  note;
    uint32_t age;
    float    vel;
    /* Saite */
    float   *buf;
    int      w;
    float    period, lp, ap_z, gain;
    /* Modal */
    float    b1[MODES], b2[MODES], amp[MODES], y1[MODES], y2[MODES];
    int      exc_n, exc_len;
    float    level;            /* grobe Pegelverfolgung zum Beenden */
} voice_t;

static voice_t s_v[VOICES];
static float  *s_mem;
static uint32_t s_age;
static float   s_trem_ph;

static struct {
    const float *p;
    int   model;
    float trem, bend;
} K;

static void pl_init(void)
{
    s_mem = synth_alloc(sizeof(float) * KS_LEN * VOICES);
}

static void pl_kill(void)
{
    for (int i = 0; i < VOICES; i++) { float *b = s_v[i].buf; memset(&s_v[i], 0, sizeof(s_v[i])); s_v[i].buf = b; }
}

static void pl_reset(void)
{
    for (int i = 0; i < VOICES; i++) s_v[i].buf = s_mem ? s_mem + i * KS_LEN : NULL;
    pl_kill();
    /* Saitenpuffer nicht löschen: note_on füllt sie ohnehin neu (spart 8 KB je Stimme im PSRAM beim Wechsel) */
}

static void setup_modes(voice_t *v, const float *p, int model, float f0)
{
    float stretch = 1.f + (p[PL_STRUCT] - 0.3f) * 0.25f, bright = p[PL_BRIGHT], pos = 0.05f + 0.45f * p[PL_POSITION];
    for (int k = 0; k < MODES; k++) {
        float r = powf(s_ratio[model][k], stretch), f = f0 * r;
        float tau = p[PL_DECAY] * 0.22f / (1.f + (float)k * (1.3f - bright));
        float rr = expf(-1.f / (tau * SR));
        float w = 2.f * PI_F * f / SR;
        v->b1[k] = 2.f * rr * cosf(w);
        v->b2[k] = -rr * rr;
        /* Impulsantwort eines 2-Pol-Resonators ~ 1/sin(w): mit sin(w) normieren */
        float a = fabsf(sinf(PI_F * (float)(k + 1) * pos)) * powf((float)(k + 1), -1.2f + bright) * sinf(w);
        v->amp[k] = (f < 0.45f * SR) ? a : 0.f;
        v->y1[k] = v->y2[k] = 0.f;
    }
}

static void pl_note_on(uint8_t note, uint8_t vel, const float *p)
{
    const int NV = vlim(VOICES);
    int idx = -1;
    for (int i = 0; i < NV && idx < 0; i++) if (s_v[i].active && s_v[i].note == note) idx = i;
    for (int i = 0; i < NV && idx < 0; i++) if (!s_v[i].active) idx = i;
    if (idx < 0) {
        float best = 1e9f;
        for (int i = 0; i < NV; i++) if (s_v[i].level < best) { best = s_v[i].level; idx = i; }
    }
    voice_t *v = &s_v[idx];
    float *buf = v->buf;
    memset(v, 0, sizeof(*v));
    v->buf = buf;
    v->active = v->held = true;
    v->note = note;
    v->age = ++s_age;
    float vs = p[P_VEL_SENS];
    v->vel = (1.f - vs) + vs * ((float)vel / 127.f);
    v->level = 1.f;
    int model = (int)p[PL_MODEL];
    float f0 = note_hz((float)note);

    if (model == 0) {
        if (!v->buf) { v->active = false; return; }
        /* Saite: Verzögerungsleitung mit gefiltertem Rauschen füllen, Kammfilter = Anzupfpunkt */
        float ap = -p[PL_STRUCT] * 0.7f;
        float apdelay = (1.f - ap) / (1.f + ap);
        v->period = clampf(SR / f0 - 0.5f - apdelay, 2.f, KS_LEN - 2);
        int n = (int)v->period + 1;
        float hard = 0.15f + 0.85f * p[PL_HARD], z = 0.f;
        /* kein Löschen des ganzen Puffers nötig (8 KB im PSRAM, kostete bei Akkorden über 1 ms): gelesen wird nur
         * der gerade beschriebene Bereich der letzten period Samples */
        for (int i = 0; i < n; i++) { z += hard * (rnd() - z); v->buf[i] = z; }
        int pp = (int)(p[PL_POSITION] * 0.5f * (float)n);
        for (int i = n - 1; i >= pp && pp > 0; i--) v->buf[i] -= v->buf[i - pp];
        v->w = n;
        v->gain = powf(0.001f, v->period / (p[PL_DECAY] * SR));
    } else {
        setup_modes(v, p, model - 1, f0);
        v->exc_len = (int)((0.0002f + (1.f - p[PL_HARD]) * 0.004f) * SR) + 1;
        v->exc_n = 0;
        for (int k = 0; k < MODES; k++) v->amp[k] *= 1.6f / (float)v->exc_len;   /* Energie des Schlägel-Impulses ausgleichen */
    }
}

static void pl_note_off(uint8_t note, const float *p)
{
    float damp = p[PL_DAMP];
    for (int i = 0; i < VOICES; i++) {
        voice_t *v = &s_v[i];
        if (!v->active || !v->held || v->note != note) continue;
        v->held = false;
        if (damp <= 0.01f) continue;
        /* Dämpfen: Verlust je Periode bzw. Resonatorgüte verringern */
        v->gain *= 1.f - damp * 0.25f;
        for (int k = 0; k < MODES; k++) {
            float rr = sqrtf(-v->b2[k]), nr = rr * (1.f - damp * 0.0025f);
            if (rr > 0.f) { v->b1[k] *= nr / rr; v->b2[k] = -nr * nr; }
        }
    }
}

static void pl_release_all(void) { for (int i = 0; i < VOICES; i++) s_v[i].held = false; }

static int pl_active(void)
{
    int n = 0;
    for (int i = 0; i < VOICES; i++) n += s_v[i].active;
    return n;
}

static void pl_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    K.model = (int)p[PL_MODEL];
    K.trem = p[PL_TREMOLO] + c->mod * 0.5f;
    K.bend = c->bend;
}

static DSP_HOT_MORE void pl_block(float *mono)
{
    const float *p = K.p;
    s_trem_ph += 5.2f / CTRL_RATE;
    if (s_trem_ph >= 1.f) s_trem_ph -= 1.f;
    float trem = 1.f - 0.5f * K.trem * (1.f + sine_lu(s_trem_ph));
    float lpk = 0.15f + 0.85f * p[PL_BRIGHT];
    float apc = -p[PL_STRUCT] * 0.7f;

    for (int vi = 0; vi < VOICES; vi++) {
        voice_t *v = &s_v[vi];
        if (!v->active) continue;
        float peak = 0.f, g = v->vel * trem;
        if (v->buf && K.model == 0 && v->period > 0.f) {
            /* Karplus-Strong */
            float d = v->period;
            for (int i = 0; i < CTRL_DIV; i++) {
                float rp = (float)v->w - d;
                if (rp < 0.f) rp += KS_LEN;
                int ii = (int)rp, i0 = ii & (KS_LEN - 1), i1 = (i0 + 1) & (KS_LEN - 1);
                float fr = rp - (float)ii, x = v->buf[i0] + (v->buf[i1] - v->buf[i0]) * fr;
                v->lp += lpk * (x - v->lp);
                float y = apc * v->lp + v->ap_z;          /* Allpass für Steifigkeit */
                v->ap_z = v->lp - apc * y;
                v->buf[v->w] = y * v->gain + 1e-20f;
                v->w = (v->w + 1) & (KS_LEN - 1);
                mono[i] += x * g * 1.1f;
                if (fabsf(x) > peak) peak = fabsf(x);
            }
        } else if (K.model > 0) {
            /* Modal */
            for (int i = 0; i < CTRL_DIV; i++) {
                float e = 0.f;
                if (v->exc_n < v->exc_len) { e = sine_lu(0.5f * (float)v->exc_n / (float)v->exc_len); v->exc_n++; }
                float s = 0.f;
                for (int k = 0; k < MODES; k++) {
                    float y = v->b1[k] * v->y1[k] + v->b2[k] * v->y2[k] + e * v->amp[k];
                    v->y2[k] = v->y1[k]; v->y1[k] = y;
                    s += y;
                }
                mono[i] += s * g * 1.0f;
                if (fabsf(s) > peak) peak = fabsf(s);
            }
        } else {
            v->active = false;
            continue;
        }
        v->level = 0.9f * v->level + 0.1f * peak;
        if (v->level < 0.0004f && (v->exc_n >= v->exc_len || K.model == 0)) v->active = false;
    }
}

const engine_t eng_pluck = {
    .name = "Saiten & Mallets", .defs = s_defs, .init = pl_init,
    .reset = pl_reset, .note_on = pl_note_on, .note_off = pl_note_off,
    .release_all = pl_release_all, .kill = pl_kill,
    .prepare = pl_prepare, .block = pl_block, .active = pl_active,
};
