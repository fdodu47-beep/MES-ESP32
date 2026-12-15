/*
 * Engine 12: Ambient & Drone - Klangflächen, die sich von selbst bewegen,
 * dazu ein generativer Teil, der in einer Tonleiter eigene Noten spielt.
 *
 * Drone: 4 Stimmen, je bis zu 6 leicht verstimmte Oszillatoren, deren
 *   Wellenform stufenlos von Sinus über Dreieck und Säge zu Rauschband
 *   überblendet. Die Oszillatoren lassen sich in Oktaven, Quinten oder
 *   Akkorden schichten. Langsame Zufallsbewegungen ("Drift", "Bewegung")
 *   verändern Tonhöhe, Lautstärke der Teiltöne und das Filter.
 *   Danach gemeinsam: Rauschtextur, resonanter Tiefpass, ein auf den
 *   tiefsten Ton gestimmter Kammfilter und ein "Shimmer" (eine Oktave
 *   höher verschobene Rückkopplungsschleife).
 * Hold: Töne klingen weiter, bis Hold ausgeschaltet oder Panic gedrückt wird.
 * Generativ: Solange eine Taste gehalten wird (oder Hold an ist), spielt die
 *   Engine zufällige Noten der gewählten Tonleiter um den gehaltenen Ton
 *   (glockenartige Sinus-Töne mit langem Ausklang, bis zu 6 gleichzeitig).
 */
#include "synth_dsp.h"

#define VOICES   4
#define OSCS     6
#define GVOICES  6
#define COMB_LEN 2048
#define SH_LEN   16384           /* Shimmer-Puffer (PSRAM) */
#define SH_WIN   4096            /* Fensterlänge der Tonhöhenverschiebung */

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(AM_WAVE)      = {"am_wave", "Klangfarbe", "Drone", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 70},
    S(AM_DENSITY)   = {"am_density", "Dichte", "Drone", "", 1, 6, 3, 1, CURVE_LIN, "", 102},
    S(AM_DETUNE)    = {"am_detune", "Verstimmung", "Drone", "ct", 0, 40, 9, 0, CURVE_LIN, "", 94},
    S(AM_STACK)     = {"am_stack", "Schichtung", "Drone", "", 0, 6, 1, 1, CURVE_ENUM,
                       "Unisono|Oktave|Quinte|5+8|Dur|Moll|Sus", 103},
    S(AM_DRIFT)     = {"am_drift", "Drift", "Bewegung", "%", 0, 1, 0.35f, 0, CURVE_LIN, "", 104},
    S(AM_MOTION)    = {"am_motion", "Tempo", "Bewegung", "Hz", 0.01f, 2, 0.08f, 0, CURVE_LOG, "", 105},
    S(AM_FLT_MOD)   = {"am_flt_mod", "Filter-Bewegung", "Bewegung", "%", 0, 1, 0.4f, 0, CURVE_LIN, "", 106},
    S(AM_CUTOFF)    = {"am_cutoff", "Cutoff", "Filter & Textur", "Hz", 60, 12000, 1800, 0, CURVE_LOG, "", 74},
    S(AM_RESO)      = {"am_reso", "Resonanz", "Filter & Textur", "%", 0, 0.95f, 0.2f, 0, CURVE_LIN, "", 71},
    S(AM_NOISE)     = {"am_noise", "Textur", "Filter & Textur", "%", 0, 1, 0, 0, CURVE_LIN, "", 107},
    S(AM_COMB)      = {"am_comb", "Kammfilter", "Filter & Textur", "%", 0, 1, 0, 0, CURVE_LIN, "", 108},
    S(AM_ATTACK)    = {"am_attack", "Attack", "Raum", "s", 0.01f, 30, 3, 0, CURVE_LOG, "", 73},
    S(AM_RELEASE)   = {"am_release", "Release", "Raum", "s", 0.05f, 30, 6, 0, CURVE_LOG, "", 72},
    S(AM_HOLD)      = {"am_hold", "Hold", "Raum", "", 0, 1, 0, 1, CURVE_ENUM, "Aus|An", 117},
    S(AM_SHIMMER)   = {"am_shimmer", "Shimmer", "Raum", "%", 0, 1, 0.25f, 0, CURVE_LIN, "", 109},
    S(AM_DRONE_LVL) = {"am_drone_lvl", "Drone-Pegel", "Raum", "%", 0, 1, 1, 0, CURVE_LIN, "", 110},
    S(AM_GEN)       = {"am_gen", "Generativ", "Generativ", "", 0, 3, 0, 1, CURVE_ENUM, "Aus|Selten|Mittel|Dicht", 111},
    S(AM_SCALE)     = {"am_scale", "Tonleiter", "Generativ", "", 0, 6, 2, 1, CURVE_ENUM,
                       "Dur|Moll|Penta|Dorisch|Lydisch|Ganzton|Quinten", 112},
    S(AM_GEN_RANGE) = {"am_gen_range", "Umfang", "Generativ", "Okt", 1, 4, 2, 1, CURVE_LIN, "", 113},
    S(AM_GEN_LEN)   = {"am_gen_len", "Ausklang", "Generativ", "s", 0.3f, 15, 4, 0, CURVE_LOG, "", 114},
    S(AM_GEN_BRIGHT)= {"am_gen_bright", "Helligkeit", "Generativ", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 115},
    S(AM_GEN_LVL)   = {"am_gen_lvl", "Gen-Pegel", "Generativ", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 116},
};

/* Schichtungen in Halbtönen je Oszillator (zyklisch) */
static const int8_t s_stack[7][OSCS] = {
    {0, 0, 0, 0, 0, 0}, {0, 12, 0, -12, 12, 0}, {0, 7, 0, 7, 12, -5},
    {0, 7, 12, 19, 0, -12}, {0, 4, 7, 12, 16, 0}, {0, 3, 7, 12, 15, 0}, {0, 5, 7, 12, 14, 0},
};
static const int8_t s_scales[7][8] = {   /* Stufen in Halbtönen, -1 = Ende */
    {0, 2, 4, 5, 7, 9, 11, -1}, {0, 2, 3, 5, 7, 8, 10, -1}, {0, 2, 4, 7, 9, -1}, {0, 2, 3, 5, 7, 9, 10, -1},
    {0, 2, 4, 6, 7, 9, 11, -1}, {0, 2, 4, 6, 8, 10, -1}, {0, 7, -1},
};
static const float s_gen_rate[4] = {0.f, 0.35f, 0.9f, 2.2f};   /* Noten pro Sekunde im Mittel */

typedef struct {
    bool    active, held, key;
    uint8_t note;
    uint32_t age;
    float   env, amp, velgain;
    float   ph[OSCS], drift[OSCS], dtgt[OSCS], gain[OSCS], gtgt[OSCS];
} voice_t;

typedef struct {
    bool  active;
    float ph, dt, env, dec, atk, rise, amp;
} gvoice_t;

static voice_t  s_v[VOICES];
static gvoice_t s_g[GVOICES];
static uint32_t s_age;
static float    s_svf_lp, s_svf_bp, s_fmod, s_fmod_tgt, s_ctrl_t;
static float    s_comb[COMB_LEN];
static int      s_comb_w;
static float    s_nlp, s_crk;
static float   *s_sh;
static int      s_sh_w, s_sh_fill;   /* fill: seit dem Start geschriebene Samples, ältere gelten als 0 */
static float    s_sh_ph, s_sh_lp;
static float    s_gen_t;
static int      s_gen_root = 48, s_gen_idx;
static bool     s_hold_prev;

static struct {
    const float *p;
    float wave, det, drift, motion, cut, res, fmod, noise, comb, ca, cr, shimmer, dlvl;
    float gen_rate, gen_dec, bright, glvl, bend;
    int   dens, stack, hold, scale, range;
} K;

static void amb_note_on(uint8_t note, uint8_t vel, const float *p)
{
    const int NV = vlim(VOICES);
    int idx = -1;
    for (int i = 0; i < NV && idx < 0; i++) if (s_v[i].active && s_v[i].note == note) idx = i;
    for (int i = 0; i < NV && idx < 0; i++) if (!s_v[i].active) idx = i;
    if (idx < 0) {   /* älteste Stimme übernehmen */
        uint32_t oldest = UINT32_MAX;
        for (int i = 0; i < NV; i++) if (s_v[i].age < oldest) { oldest = s_v[i].age; idx = i; }
    }
    voice_t *v = &s_v[idx];
    if (!v->active) {
        memset(v, 0, sizeof(*v));
        for (int k = 0; k < OSCS; k++) {
            v->ph[k] = (float)(g_noise >> 8) * (1.f / 16777216.f); rnd();
            v->gain[k] = v->gtgt[k] = 0.7f;
        }
    }
    v->active = v->held = v->key = true;
    v->note = note;
    v->age = ++s_age;
    float vs = p[P_VEL_SENS] * 0.6f;
    v->velgain = (1.f - vs) + vs * ((float)vel / 127.f);
    s_gen_root = note;
    if (s_gen_t > 0.3f) s_gen_t = 0.3f;     /* erste generative Note bald nach dem Anschlag */
}

static void amb_note_off(uint8_t note, const float *p)
{
    for (int i = 0; i < VOICES; i++)
        if (s_v[i].active && s_v[i].note == note) {
            s_v[i].key = false;
            if (p[AM_HOLD] < 0.5f) s_v[i].held = false;
        }
}

static void amb_release_all(void)
{
    for (int i = 0; i < VOICES; i++) s_v[i].held = s_v[i].key = false;
}

static void amb_kill(void)
{
    memset(s_v, 0, sizeof(s_v));
    memset(s_g, 0, sizeof(s_g));
}

static void amb_init(void)
{
    s_sh = synth_alloc(sizeof(float) * SH_LEN);
}

static void amb_reset(void)
{
    amb_kill();
    s_svf_lp = s_svf_bp = s_fmod = s_fmod_tgt = s_nlp = s_crk = s_sh_lp = 0.f;
    memset(s_comb, 0, sizeof(s_comb));
    s_sh_fill = 0;   /* statt 64 KB im PSRAM zu löschen (kostete beim Engine-Wechsel mehrere ms) */
    s_gen_t = 0.5f;
}

static int amb_active(void)
{
    int n = 0;
    for (int i = 0; i < VOICES; i++) n += s_v[i].active;
    for (int i = 0; i < GVOICES; i++) n += s_g[i].active;
    return n;
}

static void amb_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    K.wave = p[AM_WAVE];
    K.dens = (int)clampf(p[AM_DENSITY] + 0.5f, 1, OSCS);
    K.det = p[AM_DETUNE] * 0.01f;
    K.stack = (int)p[AM_STACK] % 7;
    K.drift = p[AM_DRIFT];
    K.motion = p[AM_MOTION];
    K.cut = p[AM_CUTOFF];
    K.res = p[AM_RESO];
    K.fmod = p[AM_FLT_MOD] + c->mod * 0.5f;
    K.noise = p[AM_NOISE];
    K.comb = p[AM_COMB];
    K.ca = env_ca(p[AM_ATTACK]);
    K.cr = env_cdr(p[AM_RELEASE]);
    K.shimmer = s_sh ? p[AM_SHIMMER] : 0.f;
    K.dlvl = p[AM_DRONE_LVL];
    K.gen_rate = s_gen_rate[(int)p[AM_GEN] & 3];
    K.gen_dec = env_cdr(p[AM_GEN_LEN]);
    K.bright = p[AM_GEN_BRIGHT];
    K.glvl = p[AM_GEN_LVL];
    K.scale = (int)p[AM_SCALE] % 7;
    K.range = (int)clampf(p[AM_GEN_RANGE] + 0.5f, 1, 4);
    K.bend = c->bend;
    /* Hold ausgeschaltet: Töne ohne gedrückte Taste freigeben */
    int hold = p[AM_HOLD] >= 0.5f;
    if (s_hold_prev && !hold)
        for (int i = 0; i < VOICES; i++) if (!s_v[i].key) s_v[i].held = false;
    s_hold_prev = hold;
    K.hold = hold;
}

/* Generative Note: Zufallsschritt auf der Tonleiter um den Grundton */
static void gen_trigger(void)
{
    const int8_t *sc = s_scales[K.scale];
    int n = 0;
    while (n < 8 && sc[n] >= 0) n++;
    int span = n * K.range;
    int step = (int)(rnd() * 2.6f);                 /* meist kleine Schritte */
    if (rnd() > 0.85f) step *= 3;
    s_gen_idx += step;
    if (s_gen_idx < 0) s_gen_idx = -s_gen_idx;
    if (s_gen_idx >= span) s_gen_idx = 2 * (span - 1) - s_gen_idx;
    if (s_gen_idx < 0 || s_gen_idx >= span) s_gen_idx = span / 2;
    int note = s_gen_root + 12 * (s_gen_idx / n) + sc[s_gen_idx % n];
    while (note > 100) note -= 12;
    int idx = 0;
    float best = 2.f;
    for (int i = 0; i < GVOICES; i++) {
        if (!s_g[i].active) { idx = i; break; }
        if (s_g[i].env < best) { best = s_g[i].env; idx = i; }
    }
    gvoice_t *g = &s_g[idx];
    g->active = true;
    g->ph = 0.f;
    g->dt = clampf(note_hz((float)note) / SR, 1e-6f, 0.45f);
    g->env = 0.f;
    g->rise = 1.f;
    g->atk = env_coef(0.004f + 0.25f * (1.f - K.bright) * fabsf(rnd()));
    g->dec = K.gen_dec;
    g->amp = 0.55f + 0.45f * fabsf(rnd());
}

static DSP_HOT_LARGE void amb_block(float *mono)
{
    float buf[CTRL_DIV] = {0};

    /* --- langsame Zufallsbewegungen im Steuertakt --- */
    float mstep = K.motion / CTRL_RATE;
    s_ctrl_t += mstep;
    bool newtgt = false;
    if (s_ctrl_t >= 1.f) { s_ctrl_t -= 1.f; newtgt = true; s_fmod_tgt = rnd(); }
    float slew = clampf(K.motion * 2.f / CTRL_RATE, 1e-6f, 0.05f);
    s_fmod += (s_fmod_tgt - s_fmod) * slew;

    /* --- Drone-Stimmen --- */
    bool any_key = false;
    for (int vi = 0; vi < VOICES; vi++) {
        voice_t *v = &s_v[vi];
        if (!v->active) continue;
        if (v->held) any_key = true;
        if (v->held) v->env += (1.02f - v->env) * K.ca;
        else v->env -= v->env * K.cr;
        if (v->env > 1.f) v->env = 1.f;
        if (!v->held && v->env < 0.0003f) { v->active = false; continue; }

        float target = v->env * v->velgain * K.dlvl * (0.6f / sqrtf((float)K.dens));
        float astep = (target - v->amp) * (1.f / CTRL_DIV), amp0 = v->amp;
        v->amp = target;
        if (target < 1e-6f && amp0 < 1e-6f) continue;

        /* Wellenform-Überblendung: 0 Sinus, 1/3 Dreieck, 2/3 Säge, 1 Rauschband */
        float w = K.wave * 3.f;
        int   wi = (int)w; if (wi > 2) wi = 2;
        float wf = w - (float)wi;
        for (int k = 0; k < K.dens; k++) {
            if (newtgt) {
                v->dtgt[k] = rnd() * K.drift * 0.25f;                    /* bis ±0,25 Halbtöne */
                v->gtgt[k] = 0.7f + 0.3f * rnd() * (0.3f + K.drift);
            }
            v->drift[k] += (v->dtgt[k] - v->drift[k]) * slew;
            v->gain[k]  += (v->gtgt[k] - v->gain[k]) * slew;
            float spread = K.dens > 1 ? ((float)k / (float)(K.dens - 1) - 0.5f) * 2.f : 0.f;
            float nt = (float)v->note + (float)s_stack[K.stack][k] + spread * K.det + v->drift[k] + K.bend;
            float dt = clampf(note_hz(nt) / SR, 1e-6f, 0.45f), idt = 1.f / dt;
            float ph = v->ph[k], a = amp0, g = v->gain[k];
            for (int i = 0; i < CTRL_DIV; i++) {
                float x;
                switch (wi) {
                case 0:  x = sine_lu(ph) + (tri(ph) - sine_lu(ph)) * wf; break;
                case 1:  x = tri(ph) + (blep_saw(ph, dt, idt) - tri(ph)) * wf; break;
                default: { float s = blep_saw(ph, dt, idt); x = s + (s * rnd() - s) * wf; break; }
                }
                ph += dt; if (ph >= 1.f) ph -= 1.f;
                a += astep;
                buf[i] += x * a * g;
            }
            v->ph[k] = ph;
        }
    }

    /* --- generative Noten --- */
    if (K.gen_rate > 0.f && any_key) {
        s_gen_t -= 1.f / CTRL_RATE;
        if (s_gen_t <= 0.f) {
            gen_trigger();
            /* exponentiell verteilte Abstände, mindestens 80 ms */
            float u = 0.5f + 0.5f * rnd();
            if (u < 1e-3f) u = 1e-3f;
            s_gen_t = 0.08f - logf(u) / K.gen_rate;
        }
    }
    for (int gi = 0; gi < GVOICES; gi++) {
        gvoice_t *g = &s_g[gi];
        if (!g->active) continue;
        if (g->rise > 0.f) { g->env += (1.02f - g->env) * g->atk; if (g->env >= 1.f) { g->env = 1.f; g->rise = 0.f; } }
        else g->env -= g->env * g->dec;
        if (g->rise <= 0.f && g->env < 0.0005f) { g->active = false; continue; }
        float a = g->env * g->amp * K.glvl * 0.22f, b = K.bright, ph = g->ph, dt = g->dt;
        for (int i = 0; i < CTRL_DIV; i++) {
            float x = sine_lu(ph) + b * 0.45f * sine_lu(2.f * ph) + b * b * 0.25f * sine_lu(3.f * ph);
            ph += dt; if (ph >= 1.f) ph -= 1.f;
            buf[i] += x * a;
        }
        g->ph = ph;
    }

    /* --- Textur, Filter, Kamm, Shimmer --- */
    float fc = K.cut * exp2f(K.fmod * 2.5f * s_fmod);
    fc = clampf(fc, 40.f, 0.4f * SR);
    float f = 2.f * sinf(PI_F * fc / SR * 0.5f);
    float q = 1.f - K.res;
    int   low = 127;
    for (int vi = 0; vi < VOICES; vi++) if (s_v[vi].active && s_v[vi].note < low) low = s_v[vi].note;
    float cdel = low < 127 ? clampf(SR / note_hz((float)low + K.bend), 8.f, COMB_LEN - 2) : 400.f;
    float cfb = 0.55f + 0.42f * K.comb;
    float sh_rate = 1.f / (float)SH_WIN;
    for (int i = 0; i < CTRL_DIV; i++) {
        float x = buf[i];
        if (K.noise > 0.f) {
            float n = rnd();
            s_nlp += 0.08f * (n - s_nlp);                              /* weiches Rauschen */
            float crk = 0.f;
            if (rnd() > 0.9993f) s_crk = rnd();                        /* vereinzeltes Knistern */
            crk = s_crk; s_crk *= 0.6f;
            x += K.noise * (s_nlp * 0.35f + crk * 0.5f);
        }
        /* Chamberlin-SVF, zweifach durchlaufen für Stabilität bei hohen Frequenzen */
        for (int r = 0; r < 2; r++) {
            s_svf_lp += f * s_svf_bp;
            float hp = x - s_svf_lp - q * s_svf_bp;
            s_svf_bp += f * hp;
        }
        x = s_svf_lp;
        if (s_svf_lp != s_svf_lp || fabsf(s_svf_lp) > 50.f) s_svf_lp = s_svf_bp = 0.f;   /* Notbremse */
        /* Kammfilter auf den tiefsten Ton */
        if (K.comb > 0.f) {
            float rp = (float)s_comb_w - cdel;
            if (rp < 0.f) rp += (float)COMB_LEN;
            int ii = (int)rp, i0 = ii & (COMB_LEN - 1), i1 = (i0 + 1) & (COMB_LEN - 1);
            float fr = rp - (float)ii, d = s_comb[i0] + (s_comb[i1] - s_comb[i0]) * fr;
            s_comb[s_comb_w] = softclip(x + d * cfb) + 1e-20f;
            s_comb_w = (s_comb_w + 1) & (COMB_LEN - 1);
            x = x * (1.f - 0.6f * K.comb) + d * 0.6f * K.comb;
        }
        /* Shimmer: Puffer mit doppelter Geschwindigkeit lesen (Oktave höher), zwei Leseköpfe mit Überblendung */
        if (K.shimmer > 0.f) {
            s_sh_ph += sh_rate;
            if (s_sh_ph >= 1.f) s_sh_ph -= 1.f;
            float y = 0.f;
            for (int h = 0; h < 2; h++) {
                float t = s_sh_ph + 0.5f * (float)h;
                if (t >= 1.f) t -= 1.f;
                float rp = (float)s_sh_w - (float)SH_WIN * (1.f - t) - 2400.f;   /* rückt doppelt so schnell vor */
                while (rp < 0.f) rp += (float)SH_LEN;
                int i0 = (int)rp % SH_LEN;
                float win = 1.f - fabsf(2.f * t - 1.f);
                int age = s_sh_w - i0;
                if (age <= 0) age += SH_LEN;
                if (age <= s_sh_fill) y += s_sh[i0] * win;
            }
            s_sh_lp += 0.25f * (y - s_sh_lp);
            s_sh[s_sh_w] = x + softclip(s_sh_lp * 0.6f * K.shimmer) + 1e-20f;
            s_sh_w = (s_sh_w + 1) & (SH_LEN - 1);
            if (s_sh_fill < SH_LEN) s_sh_fill++;
            x += s_sh_lp * 0.5f * K.shimmer;
        }
        mono[i] += x;
    }
}

const engine_t eng_amb = {
    .name = "Ambient", .defs = s_defs, .init = amb_init,
    .reset = amb_reset, .note_on = amb_note_on, .note_off = amb_note_off,
    .release_all = amb_release_all, .kill = amb_kill,
    .prepare = amb_prepare, .block = amb_block, .active = amb_active,
};
