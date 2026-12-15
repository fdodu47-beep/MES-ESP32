/*
 * Engine 1: Mono 3-OSC - im Stil der klassischen monophonen Synths der 70er.
 *
 * 3 Oszillatoren mit Fußlagen 32'..2' (Osc 3 zusätzlich "Lo" = LFO), Mixer
 * mit Rauschen (Drive = Übersteuerung des Mixers), nichtlineares 24-dB-
 * Kaskadenfilter (2-fach überabgetastet) mit Emphasis bis zur
 * Selbstoszillation, Filter- und Lautstärke-Kontur (ADS + Decay-Schalter),
 * Glide, Modulation aus Osc 3 / Rauschen auf Oszillatoren und Filter.
 * Monophon mit Priorität der letzten Note und Single Trigger (Legato ohne
 * Neustart der Konturen).
 */
#include "synth_dsp.h"

#define S(x) [(x) - P_ENGINE_BASE]
#define WAVES "Tri|Shark|Saw|Square|Wide|Narrow"
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(M_O1_RANGE) = {"m_o1_range", "Osc 1 Lage", "Oszillatoren", "", 0, 4, 2, 1, CURVE_ENUM, "32'|16'|8'|4'|2'", 102},
    S(M_O1_WAVE)  = {"m_o1_wave", "Osc 1 Form", "Oszillatoren", "", 0, 5, 2, 1, CURVE_ENUM, WAVES, 103},
    S(M_O2_RANGE) = {"m_o2_range", "Osc 2 Lage", "Oszillatoren", "", 0, 4, 2, 1, CURVE_ENUM, "32'|16'|8'|4'|2'", 104},
    S(M_O2_FREQ)  = {"m_o2_freq", "Osc 2 Frequenz", "Oszillatoren", "st", -7, 7, 0.08f, 0, CURVE_LIN, "", 105},
    S(M_O2_WAVE)  = {"m_o2_wave", "Osc 2 Form", "Oszillatoren", "", 0, 5, 2, 1, CURVE_ENUM, WAVES, 106},
    S(M_O3_RANGE) = {"m_o3_range", "Osc 3 Lage", "Oszillatoren", "", 0, 5, 3, 1, CURVE_ENUM, "Lo|32'|16'|8'|4'|2'", 107},
    S(M_O3_FREQ)  = {"m_o3_freq", "Osc 3 Frequenz", "Oszillatoren", "st", -7, 7, -0.1f, 0, CURVE_LIN, "", 108},
    S(M_O3_WAVE)  = {"m_o3_wave", "Osc 3 Form", "Oszillatoren", "", 0, 5, 2, 1, CURVE_ENUM, WAVES, 109},
    S(M_DRIFT)    = {"m_drift", "Drift", "Oszillatoren", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 110},

    S(M_MIX1)     = {"m_mix1", "Osc 1", "Mixer", "%", 0, 1, 1, 0, CURVE_LIN, "", 111},
    S(M_MIX2)     = {"m_mix2", "Osc 2", "Mixer", "%", 0, 1, 0.8f, 0, CURVE_LIN, "", 112},
    S(M_MIX3)     = {"m_mix3", "Osc 3", "Mixer", "%", 0, 1, 0, 0, CURVE_LIN, "", 113},
    S(M_NOISE)    = {"m_noise", "Rauschen", "Mixer", "%", 0, 1, 0, 0, CURVE_LIN, "", 114},

    S(M_CUTOFF)   = {"m_cutoff", "Cutoff", "Filter", "Hz", 20, 20000, 1200, 0, CURVE_LOG, "", 74},
    S(M_EMPH)     = {"m_emph", "Emphasis", "Filter", "%", 0, 1, 0.2f, 0, CURVE_LIN, "", 71},
    S(M_CONTOUR)  = {"m_contour", "Kontur-Anteil", "Filter", "oct", 0, 5, 2.5f, 0, CURVE_LIN, "", 22},
    S(M_KEYTRACK) = {"m_keytrack", "Keyboard Control", "Filter", "", 0, 3, 1, 1, CURVE_ENUM, "Aus|1/3|2/3|Voll", 23},

    S(M_FA)       = {"mfenv_a", "Attack", "Filter-Kontur", "s", 0.001f, 5, 0.005f, 0, CURVE_LOG, "", 24},
    S(M_FD)       = {"mfenv_d", "Decay", "Filter-Kontur", "s", 0.005f, 8, 0.5f, 0, CURVE_LOG, "", 25},
    S(M_FS)       = {"mfenv_s", "Sustain", "Filter-Kontur", "%", 0, 1, 0.3f, 0, CURVE_LIN, "", 26},
    S(M_AA)       = {"maenv_a", "Attack", "Lautstärke-Kontur", "s", 0.001f, 5, 0.005f, 0, CURVE_LOG, "", 73},
    S(M_AD)       = {"maenv_d", "Decay", "Lautstärke-Kontur", "s", 0.005f, 8, 0.3f, 0, CURVE_LOG, "", 75},
    S(M_AS)       = {"maenv_s", "Sustain", "Lautstärke-Kontur", "%", 0, 1, 0.8f, 0, CURVE_LIN, "", 79},
    S(M_DECAY_SW) = {"m_decay_sw", "Decay-Schalter", "Lautstärke-Kontur", "", 0, 1, 0, 1, CURVE_ENUM, "Aus|An", 72},

    S(M_GLIDE)      = {"m_glide", "Glide-Zeit", "Controller", "s", 0.005f, 3, 0.08f, 0, CURVE_LOG, "", 5},
    S(M_GLIDE_MODE) = {"m_glide_mode", "Glide", "Controller", "", 0, 2, 0, 1, CURVE_ENUM, "Aus|Immer|Legato", 65},
    S(M_MODMIX)     = {"m_modmix", "Mod-Mix Osc 3 ↔ Rauschen", "Controller", "%", 0, 1, 0, 0, CURVE_LIN, "", 115},
    S(M_MODAMT)     = {"m_modamt", "Mod-Anteil", "Controller", "%", 0, 1, 0, 0, CURVE_LIN, "", 116},
    S(M_MOD_OSC)    = {"m_mod_osc", "Osc-Modulation", "Controller", "", 0, 1, 0, 1, CURVE_ENUM, "Aus|An", 117},
    S(M_MOD_FLT)    = {"m_mod_flt", "Filter-Modulation", "Controller", "", 0, 1, 0, 1, CURVE_ENUM, "Aus|An", 118},
};

static notestack_t s_ns;
static bool     s_gate;
static float    s_pitch, s_target;     /* aktuelle / Ziel-Tonhöhe (Notennummer) */
static bool     s_gliding;
static float    s_velgain = 1.f;
static env_t    s_fenv, s_aenv;
static float    s_ph[3], s_drift[3], s_dtgt[3];
static ladder_t s_lad;
static float    s_amp, s_mod_lp;
static fcache_t s_c_hz[3];          /* Merker: nur bei Änderung neu rechnen */
static ladder_cache_t s_c_lad;
static float    s_ms;               /* letzter Wert der Modulationsquelle */
static float    s_pm = 1.f;         /* langsame Modulation: Tonhöhenfaktor am Blockende */
static float    s_fmod_g;           /* langsame Modulation: Filterkoeffizient g am Blockende (0 = neu) */

static struct {
    const float *p;
    int   w[3], lo3;
    float oct[3], fine2, fine3;
    float mix[4], pre;
    float ca, cd, cr, fa, fd, fr, as, fs;
    float glide_c, modamt, modmix, drift;
    bool  mod_osc, mod_flt;
    float kt, emph, outgain, bend;
} K;

static inline float mwave(int w, float t, float dt, float idt)
{
    switch (w) {
    case 0:  return tri(t);
    case 1:  return 0.55f * tri(t) + 0.55f * blep_saw(t, dt, idt);     /* "Haifischflosse" */
    case 2:  return blep_saw(t, dt, idt);
    case 3:  return blep_pulse(t, dt, idt, 0.5f);
    case 4:  return blep_pulse(t, dt, idt, 0.30f);
    default: return blep_pulse(t, dt, idt, 0.12f);
    }
}

static void mono_kill(void)
{
    memset(&s_ns, 0, sizeof(s_ns));
    s_gate = false;
    memset(&s_fenv, 0, sizeof(s_fenv));
    memset(&s_aenv, 0, sizeof(s_aenv));
    memset(&s_lad, 0, sizeof(s_lad));
    s_amp = 0.f;
    s_pm = 1.f; s_fmod_g = 0.f;
}

static void mono_reset(void)
{
    mono_kill();
    for (int i = 0; i < 3; i++) { s_ph[i] = (float)i * 0.31f; s_drift[i] = s_dtgt[i] = 0.f; }
    s_pitch = s_target = 60.f;
}

static void mono_note_on(uint8_t note, uint8_t vel, const float *p)
{
    bool legato = s_gate;
    ns_push(&s_ns, note, vel);
    int mode = (int)p[M_GLIDE_MODE];
    s_target = (float)note;
    bool sounding = s_aenv.stage != ENV_IDLE;
    s_gliding = sounding && ((mode == 1) || (mode == 2 && legato));
    if (!s_gliding) s_pitch = s_target;
    if (!legato) {
        /* Single Trigger: Konturen starten nur, wenn vorher keine Taste gehalten wurde */
        float vs = p[P_VEL_SENS];
        s_velgain = (1.f - vs) + vs * ((float)vel / 127.f);
        s_fenv.stage = ENV_ATTACK;
        s_aenv.stage = ENV_ATTACK;
        s_gate = true;
    }
}

static void mono_note_off(uint8_t note, const float *p)
{
    int before = ns_top(&s_ns);
    ns_remove(&s_ns, note);
    int top = ns_top(&s_ns);
    if (top < 0) {
        if (s_gate) { s_gate = false; s_fenv.stage = ENV_RELEASE; s_aenv.stage = ENV_RELEASE; }
        return;
    }
    if (top != before) {             /* zurück zur zuvor gehaltenen Note, ohne Neustart */
        s_target = (float)top;
        s_gliding = ((int)p[M_GLIDE_MODE] != 0);
        if (!s_gliding) s_pitch = s_target;
    }
}

static void mono_release_all(void)
{
    s_ns.cnt = 0;
    if (s_gate) { s_gate = false; s_fenv.stage = ENV_RELEASE; s_aenv.stage = ENV_RELEASE; }
}

static int mono_active(void) { return s_aenv.stage != ENV_IDLE; }

static void mono_prepare(const float *p, const synth_ctx_t *c)
{
    static const float kt_tab[4] = {0.f, 1.f / 3.f, 2.f / 3.f, 1.f};
    K.p = p;
    K.w[0] = (int)p[M_O1_WAVE]; K.w[1] = (int)p[M_O2_WAVE]; K.w[2] = (int)p[M_O3_WAVE];
    K.oct[0] = 12.f * ((int)p[M_O1_RANGE] - 2);
    K.oct[1] = 12.f * ((int)p[M_O2_RANGE] - 2);
    K.lo3 = (int)p[M_O3_RANGE] == 0;
    K.oct[2] = 12.f * ((int)p[M_O3_RANGE] - 3);
    K.fine2 = p[M_O2_FREQ]; K.fine3 = p[M_O3_FREQ];
    K.mix[0] = p[M_MIX1]; K.mix[1] = p[M_MIX2]; K.mix[2] = p[M_MIX3]; K.mix[3] = p[M_NOISE];
    K.pre = 0.42f * (1.f + 3.f * p[P_DRIVE]);       /* Drive = Mixer übersteuern */

    /* Decay-Schalter: Release folgt der Decay-Zeit, sonst kurzes Ausklingen */
    bool dsw = (int)p[M_DECAY_SW] != 0;
    K.fa = env_ca(p[M_FA]); K.fd = env_cdr(p[M_FD]); K.fs = p[M_FS];
    K.ca = env_ca(p[M_AA]); K.cd = env_cdr(p[M_AD]); K.as = p[M_AS];
    K.fr = env_cdr(dsw ? p[M_FD] : 0.015f);
    K.cr = env_cdr(dsw ? p[M_AD] : 0.015f);

    K.glide_c = env_coef(p[M_GLIDE] * 0.33f);
    K.modamt = clampf(p[M_MODAMT] + c->mod, 0.f, 1.f);   /* Modulationsrad = Mod-Anteil */
    K.modmix = p[M_MODMIX];
    K.mod_osc = (int)p[M_MOD_OSC] != 0 && K.modamt > 0.f;
    K.mod_flt = (int)p[M_MOD_FLT] != 0 && K.modamt > 0.f;
    K.drift = p[M_DRIFT];
    K.kt = kt_tab[(int)p[M_KEYTRACK] & 3];
    K.emph = p[M_EMPH];
    K.outgain = 1.9f * (1.f + 0.9f * K.emph);        /* Pegelverlust durch Emphasis ausgleichen */
    K.bend = c->bend;
}

static DSP_HOT void mono_block(float *mono)
{
    const float *p = K.p;
    if (s_aenv.stage == ENV_IDLE && !s_gate) { s_amp = 0.f; return; }

    env_tick(&s_fenv, K.fa, K.fd, K.fs, K.fr);
    env_tick(&s_aenv, K.ca, K.cd, K.as, K.cr);

    /* Glide */
    if (s_gliding) {
        s_pitch += (s_target - s_pitch) * K.glide_c;
        if (fabsf(s_target - s_pitch) < 0.001f) { s_pitch = s_target; s_gliding = false; }
    } else {
        s_pitch = s_target;
    }

    /* langsames Driften der Oszillatoren (bis ca. 12 Cent) */
    for (int i = 0; i < 3; i++) {
        if ((g_noise & 2047u) < 3u) s_dtgt[i] = rnd() * 0.12f;
        rnd();
        s_drift[i] += (s_dtgt[i] * K.drift - s_drift[i]) * 0.003f;
    }

    float base = s_pitch + K.bend;
    float n[3] = { base + K.oct[0] + s_drift[0], base + K.oct[1] + K.fine2 + s_drift[1],
                   base + K.oct[2] + K.fine3 + s_drift[2] };
    float f[3] = { note_hz_c(&s_c_hz[0], n[0]), note_hz_c(&s_c_hz[1], n[1]),
                   K.lo3 ? 0.5f * exp2f((K.fine3 + 7.f) * (5.f / 14.f)) : note_hz_c(&s_c_hz[2], n[2]) };   /* Lo: 0,5..16 Hz */
    float dt[3], idt[3];
    for (int i = 0; i < 3; i++) { dt[i] = clampf(f[i] / SR, 1e-7f, 0.45f); idt[i] = 1.f / dt[i]; }

    float fc0 = p[M_CUTOFF] * exp2f(p[M_CONTOUR] * s_fenv.level + K.kt * (s_pitch - 60.f) / 12.f);
    ladder_coef_t lc = ladder_coef_c(&s_c_lad, fc0, K.emph, 2);

    float target = s_aenv.level * s_velgain * K.outgain;
    float astep = (target - s_amp) * (1.f / CTRL_DIV);
    float osc_depth = K.modamt * K.modamt * 7.f;   /* Halbtöne */
    float flt_depth = K.modamt * 3.f;              /* Oktaven  */

    /* Nur hörbare Oszillatoren rechnen: Mischer-Anteil 0 und nicht Modulationsquelle = stumm */
    const bool mod_any = K.mod_osc || K.mod_flt;
    bool on[3];
    for (int k = 0; k < 3; k++) on[k] = K.mix[k] > 0.f;
    if (mod_any && K.modmix < 1.f) on[2] = true;

    /* Langsame Modulationsquelle (Osc 3 als LFO, ohne Rauschanteil): Tonhöhenfaktor und Filterkoeffizient
     * einmal je Block aus dem letzten Wert, dazwischen linear. Hörbar gleich, spart je Sample exp2f/expf.
     * Mit Rauschen oder Osc 3 im Audiobereich bleibt alles je Sample (das Rauschen hat hörbare Anteile
     * bis in die Höhen). */
    const bool slow = mod_any && K.lo3 && K.modmix <= 0.f;
    float pm_step = 0.f, g_step = 0.f, pm = 1.f;
    if (slow) {
        if (K.mod_osc) {
            float pm1 = exp2f(s_ms * osc_depth * (1.f / 12.f));
            pm = s_pm; pm_step = (pm1 - s_pm) * (1.f / CTRL_DIV); s_pm = pm1;
        }
        if (K.mod_flt) {
            ladder_coef_t l1;
            ladder_coef(&l1, fc0 * exp2f(s_ms * flt_depth), K.emph, 2);
            float g0 = s_fmod_g > 0.f ? s_fmod_g : l1.g;
            lc.g = g0; lc.k = l1.k; g_step = (l1.g - g0) * (1.f / CTRL_DIV); s_fmod_g = l1.g;
        }
    } else {
        s_pm = 1.f; s_fmod_g = 0.f;
    }

    for (int i = 0; i < CTRL_DIV; i++) {
        float o[3] = {0.f, 0.f, 0.f};
        for (int k = 0; k < 3; k++) if (on[k]) o[k] = mwave(K.w[k], s_ph[k], dt[k], idt[k]);
        float nz = rnd();

        /* Modulationsquelle: Osc 3 und Rauschen (Rauschen geglättet) */
        s_mod_lp += (nz - s_mod_lp) * 0.02f;
        float ms = (1.f - K.modmix) * o[2] + K.modmix * s_mod_lp * 2.5f;

        if (slow) {
            pm += pm_step;
            lc.g += g_step;
        } else {
            pm = 1.f;
            if (K.mod_osc) pm = exp2f(ms * osc_depth * (1.f / 12.f));
            if (K.mod_flt) ladder_coef(&lc, fc0 * exp2f(ms * flt_depth), K.emph, 2);
        }
        for (int k = 0; k < 2; k++) { s_ph[k] += dt[k] * pm; if (s_ph[k] >= 1.f) s_ph[k] -= 1.f; }
        s_ph[2] += dt[2]; if (s_ph[2] >= 1.f) s_ph[2] -= 1.f;

        float x = K.mix[0] * o[0] + K.mix[1] * o[1] + K.mix[2] * o[2] + K.mix[3] * nz;
        float y = ladder_nl2(&s_lad, &lc, x * K.pre);
        s_amp += astep;
        mono[i] += y * s_amp;
        s_ms = ms;
    }
}

const engine_t eng_mono = {
    .name = "Mono 3-OSC", .defs = s_defs,
    .reset = mono_reset, .note_on = mono_note_on, .note_off = mono_note_off,
    .release_all = mono_release_all, .kill = mono_kill,
    .prepare = mono_prepare, .block = mono_block, .active = mono_active,
};
