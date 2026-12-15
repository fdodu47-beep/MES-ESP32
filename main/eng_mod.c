/*
 * Engine 13: Modular – ein kleines Modularsystem.
 *
 * 8 Modulplätze. Jeder Platz hat einen Modultyp, zwei Eingänge (A, B) und drei Regler (0..1).
 * Eingänge sind Kabel von einem anderen Modul (M1..M8) oder von Note (Tonhöhe, 1.0 = 1 Oktave
 * ab C4), Gate, Velocity, Modwheel, Zufall (je Anschlag) und Takt (Sechzehntel im Tempo).
 * Ein Patch besteht nur aus Parametern und ist damit ein ganz normales Preset.
 *
 * Verarbeitung je Stimme blockweise (16 Samples): Plätze in der Reihenfolge 1..8; ein Kabel von
 * einem späteren Platz liefert den Wert des vorigen Blocks (Rückkopplung ist erlaubt).
 * Audio-Module (VCO, Rauschen, Filter, VCA, Mixer, Folder, Comb, Ringmod) rechnen jedes Sample,
 * Steuer-Module (ADSR, LFO, S&H, Slew, Quantizer, Clock-Teiler, Abschwächer) einmal je Block
 * und gleiten innerhalb des Blocks linear zum neuen Wert.
 * Ausgang: gewählter Platz × Ausgangs-Hüllkurve (Release) × Pegel.
 */
#include "synth_dsp.h"

#define VOICES   6
#define COMB_LEN 2048

#define TYPES "Aus|VCO|Rauschen|Tiefpass|Hochpass|Bandpass|VCA|ADSR|LFO|Mixer|Sample & Hold|Slew|Quantizer|Wavefolder|Comb|Ringmod|Clock-Teiler|Abschwächer"
#define SRCS "—|M1|M2|M3|M4|M5|M6|M7|M8|Note|Gate|Velocity|Modwheel|Zufall|Takt"

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(MOD_P(0, MOD_TYPE)) = {"m1_type", "Typ", "Modul 1", "", 0, MT_COUNT - 1, 1, 1, CURVE_ENUM, TYPES, -1},
    S(MOD_P(0, MOD_INA))  = {"m1_a", "Eingang A", "Modul 1", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(0, MOD_INB))  = {"m1_b", "Eingang B", "Modul 1", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(0, MOD_K1))   = {"m1_k1", "Regler 1", "Modul 1", "%", 0, 1, 0.66f, 0, CURVE_LIN, "", -1},
    S(MOD_P(0, MOD_K2))   = {"m1_k2", "Regler 2", "Modul 1", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(0, MOD_K3))   = {"m1_k3", "Regler 3", "Modul 1", "%", 0, 1, 0.0f, 0, CURVE_LIN, "", -1},
    S(MOD_P(1, MOD_TYPE)) = {"m2_type", "Typ", "Modul 2", "", 0, MT_COUNT - 1, 3, 1, CURVE_ENUM, TYPES, -1},
    S(MOD_P(1, MOD_INA))  = {"m2_a", "Eingang A", "Modul 2", "", 0, MS_COUNT - 1, 1, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(1, MOD_INB))  = {"m2_b", "Eingang B", "Modul 2", "", 0, MS_COUNT - 1, 4, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(1, MOD_K1))   = {"m2_k1", "Regler 1", "Modul 2", "%", 0, 1, 0.55f, 0, CURVE_LIN, "", -1},
    S(MOD_P(1, MOD_K2))   = {"m2_k2", "Regler 2", "Modul 2", "%", 0, 1, 0.25f, 0, CURVE_LIN, "", -1},
    S(MOD_P(1, MOD_K3))   = {"m2_k3", "Regler 3", "Modul 2", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(2, MOD_TYPE)) = {"m3_type", "Typ", "Modul 3", "", 0, MT_COUNT - 1, 6, 1, CURVE_ENUM, TYPES, -1},
    S(MOD_P(2, MOD_INA))  = {"m3_a", "Eingang A", "Modul 3", "", 0, MS_COUNT - 1, 2, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(2, MOD_INB))  = {"m3_b", "Eingang B", "Modul 3", "", 0, MS_COUNT - 1, 4, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(2, MOD_K1))   = {"m3_k1", "Regler 1", "Modul 3", "%", 0, 1, 0.8f, 0, CURVE_LIN, "", -1},
    S(MOD_P(2, MOD_K2))   = {"m3_k2", "Regler 2", "Modul 3", "%", 0, 1, 1.0f, 0, CURVE_LIN, "", -1},
    S(MOD_P(2, MOD_K3))   = {"m3_k3", "Regler 3", "Modul 3", "%", 0, 1, 0.0f, 0, CURVE_LIN, "", -1},
    S(MOD_P(3, MOD_TYPE)) = {"m4_type", "Typ", "Modul 4", "", 0, MT_COUNT - 1, 7, 1, CURVE_ENUM, TYPES, -1},
    S(MOD_P(3, MOD_INA))  = {"m4_a", "Eingang A", "Modul 4", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(3, MOD_INB))  = {"m4_b", "Eingang B", "Modul 4", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(3, MOD_K1))   = {"m4_k1", "Regler 1", "Modul 4", "%", 0, 1, 0.05f, 0, CURVE_LIN, "", -1},
    S(MOD_P(3, MOD_K2))   = {"m4_k2", "Regler 2", "Modul 4", "%", 0, 1, 0.4f, 0, CURVE_LIN, "", -1},
    S(MOD_P(3, MOD_K3))   = {"m4_k3", "Regler 3", "Modul 4", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", -1},
    S(MOD_P(4, MOD_TYPE)) = {"m5_type", "Typ", "Modul 5", "", 0, MT_COUNT - 1, 0, 1, CURVE_ENUM, TYPES, -1},
    S(MOD_P(4, MOD_INA))  = {"m5_a", "Eingang A", "Modul 5", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(4, MOD_INB))  = {"m5_b", "Eingang B", "Modul 5", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(4, MOD_K1))   = {"m5_k1", "Regler 1", "Modul 5", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(4, MOD_K2))   = {"m5_k2", "Regler 2", "Modul 5", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(4, MOD_K3))   = {"m5_k3", "Regler 3", "Modul 5", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(5, MOD_TYPE)) = {"m6_type", "Typ", "Modul 6", "", 0, MT_COUNT - 1, 0, 1, CURVE_ENUM, TYPES, -1},
    S(MOD_P(5, MOD_INA))  = {"m6_a", "Eingang A", "Modul 6", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(5, MOD_INB))  = {"m6_b", "Eingang B", "Modul 6", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(5, MOD_K1))   = {"m6_k1", "Regler 1", "Modul 6", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(5, MOD_K2))   = {"m6_k2", "Regler 2", "Modul 6", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(5, MOD_K3))   = {"m6_k3", "Regler 3", "Modul 6", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(6, MOD_TYPE)) = {"m7_type", "Typ", "Modul 7", "", 0, MT_COUNT - 1, 0, 1, CURVE_ENUM, TYPES, -1},
    S(MOD_P(6, MOD_INA))  = {"m7_a", "Eingang A", "Modul 7", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(6, MOD_INB))  = {"m7_b", "Eingang B", "Modul 7", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(6, MOD_K1))   = {"m7_k1", "Regler 1", "Modul 7", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(6, MOD_K2))   = {"m7_k2", "Regler 2", "Modul 7", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(6, MOD_K3))   = {"m7_k3", "Regler 3", "Modul 7", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(7, MOD_TYPE)) = {"m8_type", "Typ", "Modul 8", "", 0, MT_COUNT - 1, 0, 1, CURVE_ENUM, TYPES, -1},
    S(MOD_P(7, MOD_INA))  = {"m8_a", "Eingang A", "Modul 8", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(7, MOD_INB))  = {"m8_b", "Eingang B", "Modul 8", "", 0, MS_COUNT - 1, 0, 1, CURVE_ENUM, SRCS, -1},
    S(MOD_P(7, MOD_K1))   = {"m8_k1", "Regler 1", "Modul 8", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(7, MOD_K2))   = {"m8_k2", "Regler 2", "Modul 8", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_P(7, MOD_K3))   = {"m8_k3", "Regler 3", "Modul 8", "%", 0, 1, 0.5f, 0, CURVE_LIN, "", -1},
    S(MOD_OUT)   = {"mod_out", "Ausgang", "Ausgang", "", 1, 8, 3, 1, CURVE_ENUM, "M1|M2|M3|M4|M5|M6|M7|M8", -1},
    S(MOD_REL)   = {"mod_rel", "Release", "Ausgang", "s", 0.005f, 12, 0.3f, 0, CURVE_LOG, "", 72},
    S(MOD_LEVEL) = {"mod_level", "Pegel", "Ausgang", "%", 0, 1.5f, 0.8f, 0, CURVE_LIN, "", -1},
};

/* ---- Hilfen ------------------------------------------------------------- */
static inline float fexp2(float x)          /* 2^x, schnell (rel. Fehler < 2e-4) */
{
    if (x < -30.f) x = -30.f;
    if (x > 30.f) x = 30.f;
    float fl = floorf(x), f = x - fl;
    float p = 1.f + f * (0.6951786f + f * (0.2261383f + f * 0.0781081f));
    union { float f; int32_t i; } u = { p };
    u.i += (int32_t)fl << 23;
    return u.f;
}
static inline float tan_g(float fc)          /* tan(pi*fc/SR) für fc bis 0.24*SR */
{
    float x = PI_F * fc * (1.f / SR);
    if (x > 0.75f) x = 0.75f;
    float x2 = x * x;
    return x * (15.f - x2) / (15.f - 6.f * x2);
}
/* Ungefähre Rechenkosten je Modultyp und Stimme (VCO = 3). Die Stimmenzahl passt sich an,
 * damit große Patches das Gerät nicht überlasten; die Weboberfläche nutzt dieselbe Tabelle. */
static const uint8_t s_cost[MT_COUNT] = {0, 3, 1, 3, 3, 3, 1, 0, 0, 1, 0, 0, 0, 2, 3, 2, 0, 0};
#define COST_BUDGET 48      /* entspricht 6 Stimmen mit VCO + Filter + VCA + Kleinkram */

static inline bool is_ctrl(int t)
{
    return t == MT_ADSR || t == MT_LFO || t == MT_SH || t == MT_SLEW || t == MT_QUANT || t == MT_CLKDIV || t == MT_ATTEN;
}

/* ---- Zustand ----------------------------------------------------------- */
typedef struct {
    float ph, s1, s2, last, ramp;   /* allgemeine Zustände je Modul */
    float a, b;                      /* weitere Zustände (z. B. Hüllkurve, S&H-Wert) */
    uint8_t stage, prev_trig, cnt;
    int   w;                         /* Schreibposition Comb */
    int   fill;                      /* Comb: so viele Samples sind seit dem Anschlag geschrieben, ältere gelten als 0 */
} mstate_t;

typedef struct {
    bool     active, held;
    uint8_t  note, vel;
    uint32_t age;
    float    rnd, gate_env, quiet;
    uint8_t  gate_stage;             /* 0 aus, 1 an, 2 Release */
    float    out[MOD_SLOTS][CTRL_DIV];
    mstate_t m[MOD_SLOTS];
    float   *comb[MOD_SLOTS];
} voice_t;

static voice_t  s_v[VOICES];
static uint32_t s_age;
static float   *s_comb_mem;
static float    s_clk_ph;                 /* Takt: Sechzehntel, gemeinsam für alle Stimmen */

static struct {
    const float *p;
    int   type[MOD_SLOTS], ina[MOD_SLOTS], inb[MOD_SLOTS], out;
    float k[MOD_SLOTS][3];
    float bend, mod, clk_inc, rel_c, level;
    int   maxv;          /* Stimmen für diesen Patch */
} K = { .maxv = VOICES };

/* ---- Lebenszyklus ------------------------------------------------------ */
static void md_init(void)
{
    s_comb_mem = synth_alloc((size_t)VOICES * MOD_SLOTS * COMB_LEN * sizeof(float));
    for (int v = 0; v < VOICES; v++)
        for (int m = 0; m < MOD_SLOTS; m++)
            s_v[v].comb[m] = s_comb_mem ? s_comb_mem + ((size_t)v * MOD_SLOTS + m) * COMB_LEN : NULL;
}

static void voice_clear(voice_t *v)
{
    float *c[MOD_SLOTS];
    memcpy(c, v->comb, sizeof(c));
    memset(v, 0, sizeof(*v));
    memcpy(v->comb, c, sizeof(c));
}

/* Comb-Puffer werden nicht gelöscht (6 x 8 x 8 KB im PSRAM, das kostete beim Anschlag mehrere ms):
 * voice_clear setzt fill auf 0, und der Comb liest alles, was älter ist, als Stille. */
static void md_kill(void)
{
    for (int i = 0; i < VOICES; i++) voice_clear(&s_v[i]);
}
static void md_reset(void) { md_kill(); }

static void md_note_on(uint8_t note, uint8_t vel, const float *p)
{
    (void)p;
    int idx = -1;
    int nv = vlim(K.maxv);
    for (int i = 0; i < nv && idx < 0; i++) if (s_v[i].active && s_v[i].note == note) idx = i;
    for (int i = 0; i < nv && idx < 0; i++) if (!s_v[i].active) idx = i;
    if (idx < 0) {
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < nv; i++) if (s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }
    voice_t *v = &s_v[idx];
    if (!v->active) {
        voice_clear(v);
        for (int m = 0; m < MOD_SLOTS; m++) {
            v->m[m].ph = (rnd() + 1.f) * 0.5f;          /* LFOs frei laufend */
        }
    }
    v->active = v->held = true;
    v->note = note; v->vel = vel;
    v->age = ++s_age;
    v->rnd = rnd();
    v->gate_stage = 1;
    v->quiet = 0.f;
    for (int m = 0; m < MOD_SLOTS; m++) { v->m[m].stage = 1; v->m[m].cnt = 1; }   /* Hüllkurven neu starten, Comb anregen */
}

static void md_note_off(uint8_t note, const float *p)
{
    (void)p;
    for (int i = 0; i < VOICES; i++)
        if (s_v[i].active && s_v[i].held && s_v[i].note == note) { s_v[i].held = false; s_v[i].gate_stage = 2; }
}

static void md_release_all(void)
{
    for (int i = 0; i < VOICES; i++) if (s_v[i].active) { s_v[i].held = false; s_v[i].gate_stage = 2; }
}

static int md_active(void)
{
    int n = 0;
    for (int i = 0; i < VOICES; i++) n += s_v[i].active;
    return n;
}

static void md_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    for (int m = 0; m < MOD_SLOTS; m++) {
        K.type[m] = (int)p[MOD_P(m, MOD_TYPE)];
        K.ina[m] = (int)p[MOD_P(m, MOD_INA)];
        K.inb[m] = (int)p[MOD_P(m, MOD_INB)];
        for (int k = 0; k < 3; k++) K.k[m][k] = clampf(p[MOD_P(m, MOD_K1 + k)], 0.f, 1.f);
    }
    int cost = 0;
    for (int m = 0; m < MOD_SLOTS; m++) cost += (K.type[m] >= 0 && K.type[m] < MT_COUNT) ? s_cost[K.type[m]] : 0;
    cost += 1;                                  /* Grundlast je Stimme */
    int mv = COST_BUDGET / cost;
    K.maxv = mv < 1 ? 1 : mv > VOICES ? VOICES : mv;
    K.out = (int)p[MOD_OUT] - 1;
    if (K.out < 0 || K.out >= MOD_SLOTS) K.out = 0;
    K.bend = c->bend;
    K.mod = c->mod;
    K.clk_inc = (c->tempo > 1.f ? c->tempo : 120.f) * 4.f / 60.f / CTRL_RATE;   /* Sechzehntel */
    K.rel_c = env_cdr(p[MOD_REL]);
    K.level = p[MOD_LEVEL];
}

/* Quelle lesen: ganzer Block (Audio) */
static inline const float *src_buf(voice_t *v, int src, float *tmp, float clk_gate)
{
    if (src >= MS_M1 && src <= MS_M8) return v->out[src - MS_M1];
    float x = 0.f;
    switch (src) {
    case MS_NOTE:  x = ((float)v->note - 60.f + K.bend) * (1.f / 12.f); break;
    case MS_GATE:  x = v->held ? 1.f : 0.f; break;
    case MS_VEL:   x = v->vel * (1.f / 127.f); break;
    case MS_MODW:  x = K.mod; break;
    case MS_RAND:  x = v->rnd; break;
    case MS_CLOCK: x = clk_gate; break;
    default: break;
    }
    for (int i = 0; i < CTRL_DIV; i++) tmp[i] = x;
    return tmp;
}
/* Quelle lesen: ein Wert (Steuer-Module nehmen den letzten Wert des Blocks) */
static inline float src_val(voice_t *v, int src, float clk_gate)
{
    if (src >= MS_M1 && src <= MS_M8) return v->out[src - MS_M1][CTRL_DIV - 1];
    switch (src) {
    case MS_NOTE:  return ((float)v->note - 60.f + K.bend) * (1.f / 12.f);
    case MS_GATE:  return v->held ? 1.f : 0.f;
    case MS_VEL:   return v->vel * (1.f / 127.f);
    case MS_MODW:  return K.mod;
    case MS_RAND:  return v->rnd;
    case MS_CLOCK: return clk_gate;
    default:       return 0.f;
    }
}

static const uint16_t s_scales[8] = {   /* Bitmaske der erlaubten Halbtöne */
    0xFFF,                                  /* chromatisch */
    (1<<0)|(1<<2)|(1<<4)|(1<<5)|(1<<7)|(1<<9)|(1<<11),   /* Dur */
    (1<<0)|(1<<2)|(1<<3)|(1<<5)|(1<<7)|(1<<8)|(1<<10),   /* Moll */
    (1<<0)|(1<<2)|(1<<4)|(1<<7)|(1<<9),                  /* Dur-Pentatonik */
    (1<<0)|(1<<3)|(1<<5)|(1<<7)|(1<<10),                 /* Moll-Pentatonik */
    (1<<0)|(1<<2)|(1<<3)|(1<<5)|(1<<7)|(1<<9)|(1<<10),   /* Dorisch */
    (1<<0)|(1<<2)|(1<<4)|(1<<6)|(1<<8)|(1<<10),          /* Ganzton */
    (1<<0),                                              /* Oktaven */
};

/* ---- Steuer-Modul: ein Wert je Block ------------------------------------ */
static float ctrl_tick(voice_t *v, int m, float clk_gate)
{
    mstate_t *s = &v->m[m];
    const float *k = K.k[m];
    int ia = K.ina[m], ib = K.inb[m];
    float A = ia ? src_val(v, ia, clk_gate) : 0.f, B = ib ? src_val(v, ib, clk_gate) : 0.f;
    switch (K.type[m]) {
    case MT_ADSR: {
        /* Gate: Eingang A (steigende Flanke startet neu), sonst die Taste */
        bool gate = ia ? A > 0.5f : v->held;
        bool trig = ia ? (gate && !s->prev_trig) : false;
        s->prev_trig = gate;
        if (trig) s->stage = 1;
        float att = 0.001f * fexp2(k[0] * 12.3f), dec = 0.005f * fexp2(k[1] * 10.f), sus = k[2];
        if (!gate && s->stage && s->stage < 3) s->stage = 3;
        switch (s->stage) {
        case 1: s->a += (1.2f - s->a) * env_ca(att); if (s->a >= 1.f) { s->a = 1.f; s->stage = 2; } break;
        case 2: s->a += (sus - s->a) * env_cdr(dec); break;
        case 3: s->a -= s->a * env_cdr(dec); if (s->a < 0.0003f) { s->a = 0.f; s->stage = 0; } break;
        default: break;
        }
        return s->a * (ib ? B : 1.f);
    }
    case MT_LFO: {
        float rate = 0.02f * fexp2(k[0] * 11.f) * (ia ? fexp2(A * 3.f) : 1.f);
        bool rs = ib && B > 0.5f;
        if (rs && !s->prev_trig) s->ph = 0.f;
        s->prev_trig = rs;
        float ph0 = s->ph;
        s->ph += rate / CTRL_RATE;
        if (s->ph >= 1.f) s->ph -= floorf(s->ph);
        int shape = (int)(k[1] * 5.99f);
        float x;
        switch (shape) {
        case 0:  x = sine_lu(s->ph); break;
        case 1:  x = -tri(s->ph); break;
        case 2:  x = 2.f * s->ph - 1.f; break;
        case 3:  x = s->ph < 0.5f ? 1.f : -1.f; break;
        case 4:  if (s->ph < ph0) s->b = rnd(); x = s->b; break;                       /* S&H */
        default: if (s->ph < ph0) { s->a = s->b; s->b = rnd(); } x = s->a + (s->b - s->a) * s->ph; break;   /* weich */
        }
        return x * k[2];
    }
    case MT_SH: {
        bool clk;
        if (ib) clk = B > 0.5f;
        else { s->ph += 0.1f * fexp2(k[0] * 9.f) / CTRL_RATE; clk = s->ph >= 1.f; if (clk) s->ph -= floorf(s->ph); }
        if (clk && !s->prev_trig) s->b = ia ? A : rnd();
        s->prev_trig = ib ? clk : 0;
        float sl = k[1] < 0.01f ? 1.f : env_coef(0.001f * fexp2(k[1] * 11.f));
        s->a += (s->b - s->a) * sl;
        return s->a;
    }
    case MT_SLEW: {
        float up = env_coef(0.001f * fexp2(k[0] * 11.f)), dn = env_coef(0.001f * fexp2(k[1] * 11.f));
        s->a += (A - s->a) * (A > s->a ? up : dn);
        return s->a;
    }
    case MT_QUANT: {
        float semi = A * 12.f + roundf(k[1] * 24.f - 12.f);
        int sc = (int)(k[0] * 7.99f);
        int n = (int)floorf(semi + 0.5f), best = n;
        for (int d = 0; d < 12; d++) {
            int c1 = n - d, c2 = n + d;
            if (s_scales[sc] & (1u << (((c1 % 12) + 12) % 12))) { best = c1; break; }
            if (s_scales[sc] & (1u << (((c2 % 12) + 12) % 12))) { best = c2; break; }
        }
        return (float)best * (1.f / 12.f);
    }
    case MT_CLKDIV: {
        bool clk = ia ? A > 0.5f : clk_gate > 0.5f;
        int div = 1 + (int)(k[0] * 15.99f);
        if (clk && !s->prev_trig) {
            /* erster Takt nach dem Anschlag löst sofort aus, danach jeder div-te */
            s->b += 1.f;
            if (s->cnt || s->b >= (float)div) { s->b = 0.f; s->ph = 0.f; s->a = 1.f; }
            s->cnt = 0;
        }
        s->prev_trig = clk;
        /* Gate-Länge als Anteil der Teilung (ungefähr über die Taktrate) */
        s->ph += K.clk_inc / (float)div;
        if (s->ph > 0.05f + 0.9f * k[1]) s->a = 0.f;
        return s->a;
    }
    case MT_ATTEN:
        return A * (k[0] * 2.f - 1.f) * (1.f + 3.f * k[2]) + (k[1] * 2.f - 1.f) + (ib ? B : 0.f);
    default:
        return 0.f;
    }
}

/* ---- Audio-Modul: 16 Samples -------------------------------------------- */
static void audio_block(voice_t *v, int m, float clk_gate)
{
    mstate_t *s = &v->m[m];
    const float *k = K.k[m];
    float *o = v->out[m];
    int ia = K.ina[m], ib = K.inb[m];
    float ta[CTRL_DIV], tb[CTRL_DIV];
    const float *A = ia ? src_buf(v, ia, ta, clk_gate) : NULL;
    const float *B = ib ? src_buf(v, ib, tb, clk_gate) : NULL;
    switch (K.type[m]) {
    case MT_VCO: {
        float base = ((float)v->note - 69.f + K.bend + roundf((k[1] * 48.f - 24.f) * 4.f) * 0.25f) * (1.f / 12.f);
        float fm = k[2] * 2.f, shape0 = k[0] * 3.f;
        /* Wellenform rastet bei Sinus/Dreieck/Säge/Rechteck ein (dann nur eine Welle rechnen) */
        float rs = roundf(shape0);
        if (fabsf(shape0 - rs) < 0.09f) shape0 = rs;
        float ph = s->ph;
        float dt = clampf(440.f * fexp2(base) * (1.f / SR), 0.f, 0.45f), idt = dt > 1e-6f ? 1.f / dt : 0.f;
        if (!A && !B && shape0 == rs) {                        /* schneller Weg: feste Tonhöhe, reine Welle */
            int w = (int)rs;
            for (int i = 0; i < CTRL_DIV; i++) {
                o[i] = w == 0 ? sine_lu(ph) : w == 1 ? -tri(ph) : w == 2 ? blep_saw(ph, dt, idt) : blep_pulse(ph, dt, idt, 0.5f);
                ph += dt; if (ph >= 1.f) ph -= 1.f;
            }
            s->ph = ph;
            break;
        }
        for (int i = 0; i < CTRL_DIV; i++) {
            if (A) { dt = clampf(440.f * fexp2(base + A[i] * fm) * (1.f / SR), 0.f, 0.45f); idt = dt > 1e-6f ? 1.f / dt : 0.f; }
            float sh = clampf(shape0 + (B ? B[i] * 1.5f : 0.f), 0.f, 3.f);
            int a = (int)sh; if (a > 2) a = 2;
            float fr = sh - (float)a, x0, x1;
            #define WAVE(n) ((n) == 0 ? sine_lu(ph) : (n) == 1 ? -tri(ph) : (n) == 2 ? blep_saw(ph, dt, idt) : blep_pulse(ph, dt, idt, 0.5f))
            x0 = WAVE(a); x1 = fr > 0.001f ? WAVE(a + 1) : x0;
            #undef WAVE
            o[i] = x0 + (x1 - x0) * fr;
            ph += dt; if (ph >= 1.f) ph -= 1.f;
        }
        s->ph = ph;
        break;
    }
    case MT_NOISE: {
        float c = 0.02f + 0.98f * k[0] * k[0], g = k[1] * 1.5f;
        for (int i = 0; i < CTRL_DIV; i++) { s->s1 += (rnd() - s->s1) * c; o[i] = s->s1 * g * (1.f + (1.f - c)); }
        break;
    }
    case MT_LPF: case MT_HPF: case MT_BPF: {
        float lc = 4.3219f + k[0] * 9.8f;                 /* log2(20 Hz) .. ca. 18 kHz */
        float res = 2.f - 1.95f * k[1], amt = (k[2] * 2.f - 1.f) * 5.f;
        float g = tan_g(fexp2(lc)), ic1 = s->s1, ic2 = s->s2;
        int t = K.type[m];
        float a1 = 1.f / (1.f + g * (g + res)), a2 = g * a1, a3 = g * a2;
        for (int i = 0; i < CTRL_DIV; i++) {
            if (B && (i & 3) == 0) {                          /* Modulation alle 4 Samples (12 kHz) */
                g = tan_g(fexp2(clampf(lc + B[i] * amt, 4.3f, 14.2f)));
                a1 = 1.f / (1.f + g * (g + res)); a2 = g * a1; a3 = g * a2;
            }
            float x = A ? A[i] : 0.f;
            float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2;
            o[i] = t == MT_LPF ? v2 : t == MT_BPF ? v1 * res : x - res * v1 - v2;
        }
        if (!(ic1 == ic1) || !(ic2 == ic2) || fabsf(ic1) > 1e4f) ic1 = ic2 = 0.f;
        s->s1 = ic1; s->s2 = ic2;
        break;
    }
    case MT_VCA: {
        float lvl = k[0] * 1.5f, dep = k[1];
        for (int i = 0; i < CTRL_DIV; i++) {
            float g = B ? (1.f - dep) + dep * fmaxf(B[i], 0.f) : 1.f;
            o[i] = (A ? A[i] : 0.f) * g * lvl;
        }
        break;
    }
    case MT_MIX: {
        float ga = k[0] * 2.f, gb = k[1] * 2.f, off = k[2] * 2.f - 1.f;
        for (int i = 0; i < CTRL_DIV; i++) o[i] = (A ? A[i] * ga : 0.f) + (B ? B[i] * gb : 0.f) + off;
        break;
    }
    case MT_FOLD: {
        float drive = 1.f + 9.f * k[0], bias = (k[1] * 2.f - 1.f) * 0.5f, mix = k[2];
        for (int i = 0; i < CTRL_DIV; i++) {
            float x = A ? A[i] : 0.f;
            float d = drive * (B ? fmaxf(0.1f, 1.f + B[i]) : 1.f);
            float t = (x * d + bias) * 0.25f + 1.f;                  /* sin(pi/2 * (x*d+bias)) */
            t -= floorf(t);
            float y = sine_lu(t);
            o[i] = x + (y - x) * mix;
        }
        break;
    }
    case MT_COMB: {
        float *buf = v->comb[m];
        if (!buf) { memset(o, 0, sizeof(float) * CTRL_DIV); break; }
        float f = note_hz((float)v->note + K.bend + roundf(k[0] * 48.f - 24.f));
        float d = clampf(SR / f, 2.f, (float)(COMB_LEN - 2));
        float fb = 0.995f * k[1], damp = 0.05f + 0.9f * (1.f - k[2]);
        int w = s->w, fill = s->fill;
        for (int i = 0; i < CTRL_DIV; i++) {
            float x = A ? A[i] : 0.f;
            if (!A && s->cnt) {                                      /* ohne Eingang: Anzupfen bei Anschlag (eine Periode Rauschen) */
                if (s->b < d) { x = rnd(); s->b += 1.f; }
                else { s->cnt = 0; s->b = 0.f; }
            }
            float rp = (float)w - d;
            if (rp < 0.f) rp += COMB_LEN;
            int i0 = (int)rp; float fr = rp - (float)i0;
            if (i0 >= COMB_LEN) i0 -= COMB_LEN;
            int i1 = i0 + 1; if (i1 >= COMB_LEN) i1 = 0;
            float b0, b1;
            if (fill >= COMB_LEN) { b0 = buf[i0]; b1 = buf[i1]; }
            else {                                                   /* noch nicht geschriebene Stellen = Stille */
                int age = w - i0;
                if (age <= 0) age += COMB_LEN;
                b0 = age <= fill ? buf[i0] : 0.f;
                b1 = age - 1 <= fill ? buf[i1] : 0.f;
            }
            float y = b0 + (b1 - b0) * fr;
            s->s1 += (y - s->s1) * damp;
            buf[w] = x + s->s1 * fb + 1e-20f;
            if (++w >= COMB_LEN) w = 0;
            if (fill < COMB_LEN) fill++;
            o[i] = y;
        }
        s->w = w; s->fill = fill;
        break;
    }
    case MT_RING: {
        float ratio = 0.25f * fexp2(k[0] * 5.f), mix = k[1], ph = s->ph;
        float dt = clampf(note_hz((float)v->note + K.bend) * ratio / SR, 0.f, 0.45f);
        for (int i = 0; i < CTRL_DIV; i++) {
            float x = A ? A[i] : 0.f, c;
            if (B) c = B[i];
            else { c = sine_lu(ph); ph += dt; if (ph >= 1.f) ph -= 1.f; }
            o[i] = x + (x * c - x) * mix;
        }
        s->ph = ph;
        break;
    }
    default:
        memset(o, 0, sizeof(float) * CTRL_DIV);
        break;
    }
}

static DSP_HOT_LARGE void md_block(float *mono)
{
    float clk_gate = s_clk_ph < 0.5f ? 1.f : 0.f;
    s_clk_ph += K.clk_inc;
    if (s_clk_ph >= 1.f) s_clk_ph -= floorf(s_clk_ph);

    for (int vi = 0; vi < VOICES; vi++) {
        voice_t *v = &s_v[vi];
        if (!v->active) continue;
        if (vi >= K.maxv && v->held) { v->held = false; v->gate_stage = 2; }   /* Patch größer geworden */
        for (int m = 0; m < MOD_SLOTS; m++) {
            int t = K.type[m];
            if (t == MT_OFF) { memset(v->out[m], 0, sizeof(v->out[m])); continue; }
            if (is_ctrl(t)) {
                float x = ctrl_tick(v, m, clk_gate);
                if (!(x == x)) x = 0.f;
                x = clampf(x, -8.f, 8.f);
                float a = v->m[m].ramp, st = (x - a) * (1.f / CTRL_DIV);
                for (int i = 0; i < CTRL_DIV; i++) { a += st; v->out[m][i] = a; }
                v->m[m].ramp = x;
            } else {
                audio_block(v, m, clk_gate);
            }
        }
        /* Ausgangs-Hüllkurve: kurzes Einblenden, Ausklingen mit "Release" */
        if (v->gate_stage == 1) v->gate_env += (1.f - v->gate_env) * 0.25f;
        else v->gate_env -= v->gate_env * K.rel_c;
        const float *o = v->out[K.out];
        float g0 = v->m[K.out].last, g1 = v->gate_env * K.level, gs = (g1 - g0) * (1.f / CTRL_DIV), peak = 0.f;
        for (int i = 0; i < CTRL_DIV; i++) {
            g0 += gs;
            float x = clampf(o[i], -4.f, 4.f) * g0;
            if (!(x == x)) x = 0.f;
            mono[i] += x;
            float ax = fabsf(x);
            if (ax > peak) peak = ax;
        }
        v->m[K.out].last = g1;
        /* Stimme frei, wenn losgelassen und still (oder Ausklang vorbei) */
        if (!v->held) {
            if (peak < 1e-4f) v->quiet += 1.f; else v->quiet = 0.f;
            if (v->quiet > 60.f || v->gate_env < 0.0003f) v->active = false;
        }
    }
    /* Ausgang über die Stimmen hinweg begrenzen, gegen Sprünge */
}

const engine_t eng_mod = {
    .name = "Modular", .defs = s_defs, .init = md_init,
    .reset = md_reset, .note_on = md_note_on, .note_off = md_note_off,
    .release_all = md_release_all, .kill = md_kill,
    .prepare = md_prepare, .block = md_block, .active = md_active,
};
