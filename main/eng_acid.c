/*
 * Engine 2: Acid Bass - im Stil der Bass-Maschinen der 80er.
 *
 * Ein Oszillator (Saw/Square), resonantes Kaskadenfilter mit Hochpass im
 * Rückkopplungspfad und 3-Pol-Abgriff (≈ 18 dB/Okt), Filterhüllkurve mit
 * Env Mod und Decay, Accent (Velocity >= 110: lauter, kurzes Decay, Filter-
 * "Wah", das sich bei aufeinanderfolgenden Accents aufschaukelt) und Slide:
 * eine neue Note, die angeschlagen wird, während die vorige noch klingt,
 * gleitet ohne Neustart der Hüllkurven (im Sequencer: Tie).
 * Drive wirkt hier nach dem Filter, wie ein Verzerrer hinter der Maschine.
 */
#include "synth_dsp.h"

#define S(x) [(x) - P_ENGINE_BASE]
static const param_def_t s_defs[ENGINE_SLOTS] = {
    S(A_WAVE)   = {"a_wave", "Wellenform", "Oszillator", "", 0, 1, 0, 1, CURVE_ENUM, "Saw|Square", 102},
    S(A_TUNE)   = {"a_tune", "Tune", "Oszillator", "st", -12, 12, 0, 0, CURVE_LIN, "", 103},
    S(A_SLIDE)  = {"a_slide", "Slide-Zeit", "Oszillator", "s", 0.02f, 0.4f, 0.06f, 0, CURVE_LOG, "", 5},
    S(A_CUTOFF) = {"a_cutoff", "Cutoff", "Filter", "Hz", 40, 6000, 320, 0, CURVE_LOG, "", 74},
    S(A_RESO)   = {"a_reso", "Resonanz", "Filter", "%", 0, 1, 0.7f, 0, CURVE_LIN, "", 71},
    S(A_ENVMOD) = {"a_envmod", "Env Mod", "Filter", "%", 0, 1, 0.55f, 0, CURVE_LIN, "", 22},
    S(A_DECAY)  = {"a_decay", "Decay", "Filter", "s", 0.15f, 2.5f, 0.5f, 0, CURVE_LOG, "", 75},
    S(A_ACCENT) = {"a_accent", "Accent", "Filter", "%", 0, 1, 0.6f, 0, CURVE_LIN, "", 104},
};

static notestack_t s_ns;
static bool     s_gate, s_accent, s_sliding;
static float    s_pitch, s_target;
static float    s_meg;              /* Filterhüllkurve 0..1 */
static float    s_acc_cap;          /* "Accent-Sweep"-Kondensator */
static env_t    s_aenv;
static float    s_ph, s_amp;
static ladder_t s_lad;
static fcache_t s_c_hz;             /* Merker Tonhöhe → Frequenz */

static struct {
    const float *p;
    int   wave;
    float tune, bend, slide_c;
    float meg_dec, meg_dec_acc, amp_c, amp_r;
    float cutoff, reso, envmod, accent;
    float drive, drv_pre, drv_post;
} K;

static void acid_kill(void)
{
    memset(&s_ns, 0, sizeof(s_ns));
    s_gate = s_accent = s_sliding = false;
    s_meg = s_acc_cap = s_amp = 0.f;
    memset(&s_aenv, 0, sizeof(s_aenv));
    memset(&s_lad, 0, sizeof(s_lad));
}

static void acid_reset(void) { acid_kill(); s_pitch = s_target = 36.f; s_ph = 0.f; }

static void acid_note_on(uint8_t note, uint8_t vel, const float *p)
{
    (void)p;
    bool legato = s_gate;
    ns_push(&s_ns, note, vel);
    s_target = (float)note;
    if (legato) {                   /* Slide: gleiten, Hüllkurven laufen weiter */
        s_sliding = true;
        return;
    }
    s_sliding = false;
    s_pitch = s_target;
    s_accent = vel >= 110;
    s_meg = 1.f;
    s_aenv.stage = ENV_ATTACK;
    s_gate = true;
}

static void acid_note_off(uint8_t note, const float *p)
{
    (void)p;
    int before = ns_top(&s_ns);
    ns_remove(&s_ns, note);
    int top = ns_top(&s_ns);
    if (top < 0) {
        if (s_gate) { s_gate = false; s_aenv.stage = ENV_RELEASE; }
    } else if (top != before) {
        s_target = (float)top;
        s_sliding = true;
    }
}

static void acid_release_all(void)
{
    s_ns.cnt = 0;
    if (s_gate) { s_gate = false; s_aenv.stage = ENV_RELEASE; }
}

static int acid_active(void) { return s_aenv.stage != ENV_IDLE; }

static void acid_prepare(const float *p, const synth_ctx_t *c)
{
    K.p = p;
    K.wave = (int)p[A_WAVE];
    K.tune = p[A_TUNE]; K.bend = c->bend;
    K.slide_c = env_coef(p[A_SLIDE] * 0.33f);
    K.meg_dec = 1.f - env_cdr(p[A_DECAY]);          /* Multiplikator je Steuertakt */
    K.meg_dec_acc = 1.f - env_cdr(0.2f);            /* Accent: kurzes Decay */
    K.amp_c = env_ca(0.003f);
    K.amp_r = env_cdr(0.012f);
    K.cutoff = p[A_CUTOFF]; K.reso = p[A_RESO]; K.envmod = p[A_ENVMOD]; K.accent = p[A_ACCENT];
    K.drive = p[P_DRIVE];
    K.drv_pre = 1.f + 12.f * K.drive; K.drv_post = 1.f / (1.f + 2.f * K.drive);
}

static DSP_HOT_MORE void acid_block(float *mono)
{
    if (s_aenv.stage == ENV_IDLE) { s_amp = 0.f; return; }

    /* Verstärker: sehr kurzer Attack, langsames Abklingen solange gehalten */
    env_tick(&s_aenv, K.amp_c, env_cdr(4.f), 0.f, K.amp_r);

    /* Filterhüllkurve und Accent */
    s_meg *= s_accent ? K.meg_dec_acc : K.meg_dec;
    float acc_in = s_accent ? s_meg * K.accent : 0.f;
    s_acc_cap += (acc_in - s_acc_cap) * (acc_in > s_acc_cap ? 0.08f : 0.012f);

    /* Slide */
    if (s_sliding) {
        s_pitch += (s_target - s_pitch) * K.slide_c;
        if (fabsf(s_target - s_pitch) < 0.001f) { s_pitch = s_target; s_sliding = false; }
    }

    float hz = note_hz_c(&s_c_hz, s_pitch + K.tune + K.bend);
    float dt = clampf(hz / SR, 1e-6f, 0.45f), idt = 1.f / dt;

    float oct = K.envmod * 4.5f * s_meg + s_acc_cap * (2.f + 2.f * K.reso) + 0.25f * (s_pitch - 48.f) / 12.f;
    ladder_coef_t lc;
    ladder_coef(&lc, K.cutoff * exp2f(oct), K.reso * 0.97f, 2);
    lc.hp_a = 1.f - expf(-2.f * PI_F * 110.f / (2.f * SR));   /* Hochpass im Rückkopplungspfad */

    float gain = 1.f + (s_accent ? K.accent * 0.9f * s_meg : 0.f);
    float target = s_aenv.level * gain * 2.0f * (1.f + 0.8f * K.reso);
    float astep = (target - s_amp) * (1.f / CTRL_DIV);

    for (int i = 0; i < CTRL_DIV; i++) {
        float x = K.wave ? blep_pulse(s_ph, dt, idt, 0.5f) * 0.8f : blep_saw(s_ph, dt, idt);
        s_ph += dt; if (s_ph >= 1.f) s_ph -= 1.f;
        ladder_nl2(&s_lad, &lc, x * 0.5f);
        float y = s_lad.s[2];                      /* 3-Pol-Abgriff */
        if (K.drive > 0.f) y = softclip(y * K.drv_pre) * K.drv_post;
        s_amp += astep;
        mono[i] += y * s_amp;
    }
}

const engine_t eng_acid = {
    .name = "Acid Bass", .defs = s_defs,
    .reset = acid_reset, .note_on = acid_note_on, .note_off = acid_note_off,
    .release_all = acid_release_all, .kill = acid_kill,
    .prepare = acid_prepare, .block = acid_block, .active = acid_active,
};
