#!/usr/bin/env python3
"""
Erzeugt die Werksklänge 17-128 jeder Engine (main/presets_factory_more.inc).

Jede Engine hat Klangkategorien (Bass, Lead, Pad, ...) mit einer Vorlage und
musikalisch sinnvollen Variationsbereichen. Ein fester Zufallsstartwert sorgt
dafür, dass bei jedem Lauf dieselben Klänge entstehen. Danach gleichen
test/presets_check und tools/normalize_presets.py die Lautstärken an.

Aufruf (im Projektordner):
  python3 tools/gen_presets.py
"""
import os, random, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'main', 'presets_factory_more.inc')
PER_BANK = 128

ENG = ['ENG_VA', 'ENG_MONO', 'ENG_ACID', 'ENG_DCO', 'ENG_FM', 'ENG_DRUM', 'ENG_STR', 'ENG_WT', 'ENG_MACRO',
       'ENG_PLUCK', 'ENG_ORGAN', 'ENG_CHIP', 'ENG_AMB', 'ENG_MOD']
SHARED = {'drive': 'P_DRIVE', 'chorus_mode': 'P_CHORUS_MODE', 'chorus_mix': 'P_CHORUS_MIX', 'dly_time': 'P_DLY_TIME',
          'dly_fb': 'P_DLY_FB', 'dly_mix': 'P_DLY_MIX', 'rev_size': 'P_REV_SIZE', 'rev_damp': 'P_REV_DAMP',
          'rev_mix': 'P_REV_MIX', 'vel_sens': 'P_VEL_SENS', 'bend_range': 'P_BEND_RANGE', 'volume': 'P_VOLUME'}


# ---------------------------------------------------------------- Parameter
def load_defs():
    exe = '/tmp/mes_param_dump'
    srcs = ['tools/param_dump.c', 'main/synth.c'] + sorted('main/' + f for f in os.listdir(os.path.join(ROOT, 'main'))
                                                           if f.startswith('eng_') and f.endswith('.c'))
    subprocess.check_call(['gcc', '-O1', '-DSYNTH_HOST', '-Imain'] + srcs + ['-lm', '-o', exe], cwd=ROOT)
    defs = {}
    for line in subprocess.check_output([exe], cwd=ROOT, text=True).splitlines():
        e, i, name, lo, hi, d, curve, opts = (line.split('\t') + [''])[:8]
        defs.setdefault(int(e), {})[name] = dict(id=int(i), lo=float(lo), hi=float(hi), d=float(d),
                                                 enum=int(curve) == 2)
    return defs


def existing_names():
    src = open(os.path.join(ROOT, 'main', 'presets_factory.c'), encoding='utf-8').read()
    names = {}
    for n, e in re.findall(r'\{"([^"]+)", (ENG_\w+), \{', src):
        names.setdefault(ENG.index(e), []).append(n)
    return names


# ---------------------------------------------------------------- Helfer
R = random.Random(20261203)


def u(a, b):            # gleichverteilt
    return R.uniform(a, b)


def lg(a, b):           # logarithmisch verteilt (Frequenzen, Zeiten)
    import math
    return math.exp(R.uniform(math.log(a), math.log(b)))


def ch(*xs):
    return R.choice(xs)


def fx(style):
    """Effekte passend zur Klangart."""
    p = {}
    if style == 'dry':
        p.update(dly_mix=ch(0, 0, 0.08), rev_mix=ch(0, 0.08))
    elif style == 'bass':
        p.update(dly_mix=0, rev_mix=ch(0, 0, 0.06), drive=ch(0, 0.1, 0.2, 0.3))
    elif style == 'lead':
        p.update(dly_mix=u(0.15, 0.35), dly_fb=u(0.3, 0.5), dly_time=ch(0.25, 0.3, 0.33, 0.375, 0.5),
                 rev_mix=u(0.1, 0.25), rev_size=u(0.5, 0.75))
    elif style == 'pad':
        p.update(chorus_mode=ch(1, 2, 2, 3), chorus_mix=u(0.5, 0.85), dly_mix=u(0.1, 0.3), dly_fb=u(0.35, 0.55),
                 rev_mix=u(0.3, 0.5), rev_size=u(0.7, 0.92), rev_damp=u(0.2, 0.5))
    elif style == 'keys':
        p.update(chorus_mode=ch(0, 1, 2), chorus_mix=u(0.3, 0.6), dly_mix=ch(0, 0.1, 0.18), rev_mix=u(0.12, 0.3))
    elif style == 'pluck':
        p.update(dly_mix=u(0.15, 0.35), dly_fb=u(0.3, 0.5), dly_time=ch(0.25, 0.33, 0.375), rev_mix=u(0.15, 0.3))
    elif style == 'space':
        p.update(dly_mix=u(0.3, 0.5), dly_fb=u(0.5, 0.7), dly_time=ch(0.375, 0.5, 0.6), rev_mix=u(0.4, 0.6),
                 rev_size=u(0.85, 0.98), rev_damp=u(0.1, 0.4))
    elif style == 'room':
        p.update(rev_mix=u(0.1, 0.25), rev_size=u(0.4, 0.65), dly_mix=0)
    if 'chorus_mode' in p and p['chorus_mode'] == 0:
        del p['chorus_mode']
    return p


class Bank:
    def __init__(self, eng, defs, taken):
        self.e, self.defs, self.items, self.names = eng, defs[eng], [], set(taken)

    def add(self, name, params):
        base = name
        k = 2
        while name in self.names or len(name) > 18:
            name = (base[:15] + ' ' + str(k)) if len(base) > 15 else f'{base} {k}'
            k += 1
        self.names.add(name)
        self.items.append((name, params))

    def fill(self, cats, total):
        """cats: Liste (Gewicht, Namensliste, Generator). Verteilt total Klänge reihum."""
        weights = [c[0] for c in cats]
        counts = [int(total * w / sum(weights)) for w in weights]
        i = 0
        while sum(counts) < total:
            counts[i % len(counts)] += 1
            i += 1
        for (w, names, gen), n in zip(cats, counts):
            pool = list(names)
            R.shuffle(pool)
            for j in range(n):
                nm = pool[j % len(pool)]
                self.add(nm, gen())

    def code(self):
        out = []
        for name, params in self.items:
            parts = []
            for k, v in params.items():
                d = self.defs.get(k)
                if d is None:
                    raise SystemExit(f'{ENG[self.e]}: unbekannter Parameter {k}')
                v = max(d['lo'], min(d['hi'], v))
                if d['enum']:
                    v = round(v)
                sym = SHARED.get(k, f"{d['id']} /*{k}*/")
                if abs(v - d['d']) < 1e-6 and k != 'volume':
                    continue
                vs = f'{v:.3g}' if abs(v) < 1000 else f'{round(v)}'
                parts.append(f'{{{sym}, {vs}{"f" if ("." in vs or "e" in vs) else ""}}}')
            if not any(p.startswith('{P_VOLUME') for p in parts):
                parts.append('{P_VOLUME, 0.7f}')
            if len(parts) > 63:
                raise SystemExit(f'{name}: zu viele Parameter ({len(parts)}), max. 63')
            body = ', '.join(parts + ['END'])
            out.append(f'    {{"{name}", {ENG[self.e]}, {{{body}}}}},')
        return out


# ---------------------------------------------------------------- Poly VA
def bank_va(b):
    def bass():
        return dict(osc1_wave=ch(0, 0, 1), osc2_wave=ch(0, 1, 3), osc2_semi=ch(-12, -12, 0, 12), osc2_fine=u(-8, 8),
                    osc_mix=u(0.3, 0.6), cutoff=lg(150, 900), reso=u(0.05, 0.6), flt_env=u(0.8, 3.5),
                    fenv_d=lg(0.08, 0.5), fenv_s=u(0, 0.3), aenv_d=lg(0.2, 0.8), aenv_s=u(0.4, 1), aenv_r=lg(0.05, 0.2),
                    keytrack=u(0.3, 0.8), **fx('bass'))

    def lead():
        return dict(osc1_wave=ch(0, 1, 0), osc2_wave=ch(0, 1, 2), osc2_semi=ch(0, 0, 7, 12, -12), osc2_fine=u(3, 20),
                    pw=u(0.2, 0.5), cutoff=lg(1200, 6000), reso=u(0.1, 0.45), flt_env=u(0.5, 2.5),
                    fenv_d=lg(0.15, 0.8), aenv_s=u(0.7, 1), aenv_r=lg(0.15, 0.5), lfo_rate=u(4.5, 6.5),
                    lfo_pitch=ch(0, 0.05, 0.1), bend_range=ch(2, 2, 7, 12), **fx('lead'))

    def pad():
        return dict(osc1_wave=ch(0, 0, 1, 2), osc2_wave=ch(0, 1, 2), osc2_semi=ch(0, 0, 12, 7, -12),
                    osc2_fine=u(6, 25), cutoff=lg(500, 3500), reso=u(0.05, 0.35), flt_env=u(-0.5, 1.5),
                    fenv_a=lg(0.3, 2), fenv_d=lg(0.8, 3), aenv_a=lg(0.3, 2.5), aenv_d=lg(0.8, 3), aenv_s=u(0.7, 1),
                    aenv_r=lg(0.8, 3), lfo_rate=lg(0.08, 1.5), lfo_filter=u(0, 1.2), noise=ch(0, 0, 0.05),
                    **fx('pad'))

    def keys():
        return dict(osc1_wave=ch(2, 3, 1, 0), osc2_wave=ch(3, 2, 1), osc2_semi=ch(12, 0, 19, 24), osc2_fine=u(0, 6),
                    osc_mix=u(0.2, 0.5), cutoff=lg(1500, 6000), flt_env=u(0.3, 1.5), fenv_d=lg(0.3, 1.2),
                    aenv_d=lg(0.8, 2.5), aenv_s=u(0.1, 0.4), aenv_r=lg(0.3, 0.8), vel_sens=u(0.7, 1), **fx('keys'))

    def pluck():
        return dict(osc1_wave=ch(0, 1), osc2_wave=ch(0, 1, 2), osc2_semi=ch(0, 12, 7, 19), osc2_fine=u(0, 10),
                    cutoff=lg(300, 1500), reso=u(0.1, 0.55), flt_env=u(2, 4.5), fenv_d=lg(0.08, 0.35), fenv_s=0,
                    aenv_d=lg(0.2, 0.7), aenv_s=0, aenv_r=lg(0.15, 0.5), **fx('pluck'))

    def brass():
        return dict(osc2_fine=u(5, 14), cutoff=lg(400, 1200), reso=u(0.1, 0.3), flt_env=u(2.5, 4),
                    fenv_a=lg(0.03, 0.15), fenv_d=lg(0.3, 0.8), fenv_s=u(0.4, 0.7), aenv_a=lg(0.02, 0.1),
                    aenv_s=u(0.75, 0.95), aenv_r=lg(0.15, 0.4), lfo_rate=u(4.5, 6), lfo_pitch=ch(0, 0.04),
                    **fx('keys'))

    def stab():
        return dict(osc2_semi=ch(0, 7, 12, 5), osc2_fine=u(5, 15), cutoff=lg(500, 2000), reso=u(0.2, 0.6),
                    flt_env=u(1.5, 3.5), fenv_d=lg(0.1, 0.3), fenv_s=0, aenv_d=lg(0.15, 0.4), aenv_s=0,
                    aenv_r=lg(0.1, 0.3), drive=u(0, 0.25), **fx('pluck'))

    def sweep():
        return dict(osc2_wave=ch(0, 1), flt_type=ch(0, 0, 1, 2), cutoff=lg(200, 1200), reso=u(0.5, 0.85),
                    flt_env=u(-1, 1), lfo_wave=ch(0, 1, 2), lfo_rate=lg(0.05, 0.6), lfo_filter=u(1.5, 3.5),
                    aenv_a=lg(0.3, 1.5), aenv_s=1, aenv_r=lg(1, 3), noise=ch(0, 0.1, 0.3), **fx('space'))

    def bell():
        return dict(osc1_wave=3, osc2_wave=ch(3, 2), osc2_semi=ch(19, 24, 31, 28), osc2_fine=u(0, 4),
                    osc_mix=u(0.25, 0.45), cutoff=lg(5000, 12000), flt_env=0, aenv_d=lg(1, 3), aenv_s=0,
                    aenv_r=lg(1, 2.5), vel_sens=0.8, **fx('space'))

    def wob():
        return dict(osc2_wave=1, osc2_semi=ch(-12, 0), cutoff=lg(120, 400), reso=u(0.4, 0.7), flt_env=0,
                    lfo_wave=ch(0, 1, 3), lfo_rate=ch(2, 3, 4, 6, 8), lfo_filter=u(2, 3.5), aenv_s=1,
                    aenv_r=0.1, drive=u(0.2, 0.5), dly_mix=0)

    def exp():
        return dict(osc1_wave=ch(0, 1, 2, 3), osc2_wave=ch(0, 1, 2, 3), osc2_semi=ch(-24, -17, 1, 6, 11, 13, 23),
                    osc2_fine=u(-50, 50), osc_mix=u(0.2, 0.8), pw=u(0.05, 0.95), noise=u(0, 0.7), flt_type=ch(1, 2, 1, 0),
                    cutoff=lg(200, 6000), reso=u(0.5, 0.95), flt_env=u(-5, 5), fenv_a=lg(0.001, 2), fenv_d=lg(0.01, 3),
                    lfo_wave=ch(2, 3, 1), lfo_rate=lg(0.1, 18), lfo_pitch=ch(0, 0, 0.3, 1, 2), lfo_filter=u(0, 4),
                    aenv_a=lg(0.001, 1), aenv_s=u(0.3, 1), aenv_r=lg(0.2, 3), drive=u(0, 0.6), **fx(ch('space', 'lead', 'dry')))

    b.fill([
        (16, ['Deep Bass', 'Round Bass', 'Punch Bass', 'Velvet Bass', 'Tight Bass', 'Warm Bass', 'Grit Bass', 'Mod Bass',
              'Hollow Bass', 'Rubber Bass', 'Night Bass', 'Pulse Bass', 'Soft Bass', 'Synth Bass', 'Low Saw', 'Bounce Bass'], bass),
        (16, ['Saw Lead', 'Sync Lead', 'Bright Lead', 'Soft Lead', 'Solo Lead', 'Fifth Lead', 'Octave Lead', 'Pulse Lead',
              'Silk Lead', 'Glide Saw', 'Hero Lead', 'Whistle Lead', 'Thin Lead', 'Fat Lead', 'Echo Lead', 'Dream Lead'], lead),
        (20, ['Analog Pad', 'Slow Pad', 'Dark Pad', 'Air Pad', 'Silk Pad', 'Dream Pad', 'Night Pad', 'Cloud Pad', 'Haze Pad',
              'Polar Pad', 'Sunrise Pad', 'Calm Pad', 'Deep Pad', 'Soft Strings', 'Wide Pad', 'Choir Synth', 'Motion Pad',
              'Velvet Pad', 'Ocean Pad', 'Glow Pad'], pad),
        (12, ['Soft Keys', 'Synth Piano', 'Mellow Keys', 'Bell Keys', 'Sine Keys', 'Tine Keys', 'Glass Keys', 'Dream Keys',
              'Warm Keys', 'Reed Piano', 'Toy Keys', 'Felt Keys'], keys),
        (12, ['Pluck', 'Short Pluck', 'Bright Pluck', 'Dark Pluck', 'House Pluck', 'Reso Pluck', 'Arp Pluck', 'Pizz Synth',
              'Seq Pluck', 'Echo Pluck', 'Tick Pluck', 'Pop Pluck'], pluck),
        (8, ['Synth Brass', 'Soft Brass', 'Bright Brass', 'Horn Section', 'Brass Pad', 'Fanfare', 'Swell Brass', 'Power Brass'], brass),
        (8, ['House Stab', 'Rave Stab', 'Club Stab', 'Short Stab', 'Reso Stab', 'Fifth Stab', 'Organ Stab', 'Dub Stab'], stab),
        (10, ['Slow Sweep', 'Filter Wind', 'Space Sweep', 'Reso Drift', 'Noise Sweep', 'Phase Sweep', 'Rising Air',
              'Dark Drone', 'Tidal Sweep', 'Sci-Fi'], sweep),
        (6, ['Sine Bell', 'Crystal', 'Chime', 'Music Box', 'Bell Pad', 'Tine Bell'], bell),
        (4, ['Wobble 2', 'Dub Wobble', 'Wub Bass', 'Grime Bass'], wob),
        (16, ['Exp Noise Band', 'Exp S&H Filter', 'Exp Highpass', 'Exp Metal Ring', 'Exp Glitch Saw', 'Exp Drift',
               'Exp Insect', 'Exp Radio', 'Exp Pulse Storm', 'Exp Ghost', 'Exp Gate Noise', 'Exp Detuned'], exp),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Mono 3-OSC
def bank_mono(b):
    def base(**k):
        p = dict(m_o1_range=ch(1, 2), m_o2_range=ch(1, 2), m_o2_freq=u(-0.2, 0.2), m_drift=u(0.1, 0.4))
        p.update(k)
        return p

    def bass():
        return base(m_o1_range=ch(0, 1), m_o2_range=ch(0, 1), m_o1_wave=ch(2, 3, 1), m_o2_wave=ch(2, 3, 4),
                    m_o3_range=ch(1, 2, 0), m_o3_wave=ch(2, 3, 0), m_mix3=ch(0, 0.4, 0.6), m_cutoff=lg(200, 900),
                    m_emph=u(0.1, 0.55), m_contour=u(1.5, 3.5), mfenv_d=lg(0.15, 0.6), mfenv_s=u(0, 0.35),
                    maenv_s=u(0.7, 1), m_keytrack=ch(1, 2), m_glide=lg(0.02, 0.12), m_glide_mode=ch(0, 2), **fx('bass'))

    def lead():
        return base(m_o1_wave=ch(2, 3, 4), m_o2_wave=ch(2, 3, 5), m_o2_range=ch(2, 3), m_o2_freq=ch(0.08, 0.15, 7, 5),
                    m_o3_range=ch(3, 4, 0), m_o3_wave=ch(0, 2), m_mix3=ch(0, 0.3), m_cutoff=lg(800, 3500),
                    m_emph=u(0.2, 0.6), m_contour=u(1, 3), mfenv_d=lg(0.3, 1.2), mfenv_s=u(0.3, 0.7),
                    maenv_s=u(0.8, 1), m_keytrack=ch(2, 3), m_glide=lg(0.04, 0.25), m_glide_mode=ch(1, 2, 2),
                    bend_range=ch(2, 7, 12), **fx('lead'))

    def soft():
        return base(m_o1_wave=ch(0, 1), m_o2_wave=ch(0, 1), m_o3_range=ch(3, 4), m_o3_wave=0, m_mix2=u(0.3, 0.7),
                    m_mix3=u(0, 0.4), m_cutoff=lg(600, 2000), m_emph=u(0, 0.25), m_contour=u(0.5, 2),
                    mfenv_a=lg(0.02, 0.3), maenv_a=lg(0.02, 0.2), maenv_s=0.9, m_glide=lg(0.03, 0.15),
                    m_glide_mode=2, m_modmix=0, m_modamt=ch(0, 0.1), m_mod_osc=ch(0, 1), m_o3_freq=-7,
                    **fx('lead'))

    def brass():
        return base(m_o1_wave=2, m_o2_wave=2, m_o3_wave=ch(2, 3), m_mix3=u(0.4, 0.8), m_o3_freq=u(-0.3, 0.3),
                    m_cutoff=lg(300, 900), m_emph=u(0.1, 0.3), m_contour=u(3, 4.5), mfenv_a=lg(0.05, 0.3),
                    mfenv_d=lg(0.5, 1.5), mfenv_s=u(0.4, 0.7), maenv_a=lg(0.02, 0.1), maenv_s=0.9, **fx('keys'))

    def perc():
        return base(m_o1_wave=ch(2, 3), m_o2_wave=ch(2, 3, 0), m_o2_range=ch(2, 3, 4), m_mix1=1, m_mix2=1,
                    m_cutoff=lg(800, 2500), m_emph=u(0.2, 0.5), m_contour=u(1.5, 3), mfenv_d=lg(0.1, 0.4), mfenv_s=0,
                    maenv_d=lg(0.2, 0.6), maenv_s=0, m_decay_sw=1, m_noise=ch(0, 0.15), **fx('pluck'))

    def fxs():
        return base(m_o3_range=0, m_o3_freq=u(-7, 7), m_o3_wave=ch(0, 2, 3), m_modmix=u(0, 0.6), m_modamt=u(0.3, 0.9),
                    m_mod_osc=ch(0, 1), m_mod_flt=1, m_noise=u(0, 0.4), m_cutoff=lg(300, 2000), m_emph=u(0.4, 0.85),
                    maenv_s=1, maenv_a=lg(0.01, 1), **fx('space'))

    def reso():
        return base(m_o1_wave=ch(2, 3), m_o2_wave=ch(2, 5), m_cutoff=lg(200, 700), m_emph=u(0.65, 0.92),
                    m_contour=u(2, 4), mfenv_d=lg(0.2, 0.8), mfenv_s=u(0.1, 0.4), m_keytrack=3,
                    m_glide=lg(0.05, 0.2), m_glide_mode=2, **fx('lead'))

    def exp():
        return base(m_o1_wave=ch(0, 1, 2, 3, 4, 5), m_o2_wave=ch(0, 1, 2, 3, 4, 5), m_o2_freq=u(-7, 7),
                    m_o3_range=ch(0, 0, 3, 4, 5), m_o3_freq=u(-7, 7), m_o3_wave=ch(0, 1, 2, 3, 4, 5), m_mix3=u(0, 0.8),
                    m_noise=u(0, 0.5), m_cutoff=lg(200, 4000), m_emph=u(0.6, 1), m_contour=u(0, 5), m_keytrack=ch(0, 3),
                    mfenv_a=lg(0.001, 2), mfenv_d=lg(0.05, 4), mfenv_s=u(0, 1), maenv_s=u(0.6, 1), m_modmix=u(0, 1),
                    m_modamt=u(0.3, 1), m_mod_osc=ch(0, 1, 1), m_mod_flt=ch(0, 1, 1), m_drift=u(0.3, 1),
                    m_glide=lg(0.05, 1), m_glide_mode=ch(0, 1), **fx(ch('space', 'lead')))

    b.fill([
        (34, ['Mono Bass', 'Pedal Bass', 'Rubber Low', 'Funk Mono', 'Deep Mono', 'Growl', 'Thick Bass', 'Pulse Low',
              'Classic Low', 'Saw Low', 'Square Low', 'Kick Bass', 'Bass Glide', 'Big Low', 'Soft Low', 'Punch Mono',
              'Seq Bass', 'Octave Bass', 'Velvet Low', 'Dark Mono'], bass),
        (26, ['Mono Lead', 'Fat Solo', 'Prog Lead', 'Wide Solo', 'Bright Solo', 'Fifth Solo', 'Sync Mono', 'Glide Solo',
              'Rock Lead', 'Square Solo', 'Funk Lead', 'Narrow Lead', 'Hot Lead', 'Liquid Lead'], lead),
        (12, ['Flute Mono', 'Soft Solo', 'Whistle', 'Tri Lead', 'Ocarina', 'Mellow Mono', 'Air Solo', 'Sine Solo'], soft),
        (10, ['Mono Horn', 'Tuba', 'Brass Mono', 'Swell Horn', 'Trombone', 'Horn Solo'], brass),
        (12, ['Blip', 'Mono Pluck', 'Perc Mono', 'Click Bass', 'Tom Mono', 'Zap', 'Pluck Low', 'Short Mono'], perc),
        (8, ['Siren', 'Laser', 'Alarm', 'UFO', 'Noise Wind', 'Drone Mono', 'Wobble Mono', 'Robot'], fxs),
        (10, ['Reso Lead', 'Emphasis', 'Wah Mono', 'Squeal', 'Reso Bass', 'Peak Lead'], reso),
        (16, ['Exp Cross Mod', 'Exp Audio FM', 'Exp Ringing', 'Exp Lo Wobble', 'Exp Chaos', 'Exp Self Osc',
               'Exp Noise Mod', 'Exp Bent', 'Exp Detune 7', 'Exp Sub Rumble', 'Exp Whine', 'Exp Bird'], exp),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Acid
def bank_acid(b):
    def acid(dark=False, soft=False):
        def g():
            return dict(a_wave=ch(0, 0, 1), a_tune=ch(0, 0, 0, -12, 12, 7, -5), a_cutoff=lg(90, 300) if dark else lg(200, 1100),
                        a_reso=u(0.3, 0.6) if soft else u(0.55, 0.95), a_envmod=u(0.2, 0.5) if soft else u(0.4, 0.95),
                        a_decay=lg(0.2, 1.5), a_accent=u(0.3, 1), a_slide=lg(0.03, 0.15),
                        drive=ch(0, 0.2, 0.4, 0.6) if not soft else ch(0, 0.1),
                        dly_mix=ch(0, 0, 0.15, 0.25), dly_fb=u(0.3, 0.55), dly_time=ch(0.25, 0.375),
                        rev_mix=ch(0, 0, 0.1, 0.2))
        return g

    b.fill([
        (40, ['Acid Line', 'Squelch Line', 'Night Acid', 'Rave Acid', 'Classic Line', 'Chicago', 'Warehouse', 'Bubble',
              'Twisted', 'Elastic', 'Zapper', 'Acid Rain', 'Rubber Acid', 'Snappy', 'Acid Drive', 'Toxic', 'Acid Rise',
              'Wild Acid', 'Peak Acid', 'Acid Bite'], acid()),
        (30, ['Dark Acid', 'Low Acid', 'Murky', 'Underground', 'Deep Line', 'Dub Line', 'Cave', 'Night Bass',
              'Bottom Acid', 'Slow Acid', 'Sub Line', 'Shadow'], acid(dark=True)),
        (26, ['Soft Line', 'Mellow Acid', 'Round Acid', 'Smooth', 'Warm Acid', 'Gentle', 'Velvet Acid', 'Lounge Acid',
              'Silk Acid', 'Calm Acid'], acid(soft=True)),
        (16, ['Acid Scream', 'Distorted', 'Acid Fire', 'Harsh Line', 'Overdrive', 'Fuzz Acid', 'Burn', 'Acid Rage'],
         lambda: dict(acid()(), a_reso=u(0.8, 0.98), a_envmod=u(0.7, 1), drive=u(0.6, 1))),
        (16, ['Exp Acid Tone', 'Exp Gurgle', 'Exp Resonator', 'Exp Acid Space', 'Exp Rubber Echo', 'Exp Laser',
               'Exp Drip', 'Exp Talking', 'Exp Zip', 'Exp Acid Dub'],
         lambda: dict(a_wave=ch(0, 1), a_tune=ch(-12, -7, -5, 5, 7, 12), a_cutoff=lg(40, 3000), a_reso=u(0.85, 1),
                      a_envmod=u(0, 1), a_decay=lg(0.15, 2.5), a_accent=u(0.6, 1), a_slide=lg(0.1, 0.4),
                      drive=u(0, 0.9), **fx('space'))),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Poly DCO
def bank_dco(b):
    def base(**k):
        p = dict(j_saw=ch(1, 1, 0), j_pulse=ch(0, 1, 1), j_pw=u(0.2, 0.6), j_pwm_src=ch(0, 1, 1, 2), j_sub=ch(0, 0, 0.3, 0.6))
        if not p['j_saw'] and not p['j_pulse']:
            p['j_saw'] = 1
        p.update(k)
        return p

    def pad():
        return base(j_cutoff=lg(500, 3000), j_reso=u(0, 0.3), j_env=u(0, 0.4), jenv_a=lg(0.3, 2.5),
                    jenv_d=lg(1, 4), jenv_s=u(0.6, 1), jenv_r=lg(1, 3.5), j_lfo_rate=lg(0.2, 3),
                    j_lfo_flt=ch(0, 0.1, 0.25), j_lfo_delay=ch(0, 0.5, 1), j_hpf=ch(0, 1), **fx('pad'))

    def strings():
        return base(j_saw=1, j_pulse=0, j_cutoff=lg(1500, 5000), j_reso=u(0, 0.15), j_env=u(0, 0.2),
                    jenv_a=lg(0.15, 0.8), jenv_s=0.9, jenv_r=lg(0.6, 2), j_hpf=ch(1, 2), j_lfo_pitch=ch(0, 0.03),
                    chorus_mode=ch(1, 2, 3), chorus_mix=u(0.6, 0.9), rev_mix=u(0.2, 0.4), rev_size=u(0.6, 0.85))

    def bass():
        return base(j_range=ch(0, 0, 1), j_sub=u(0.4, 1), j_cutoff=lg(200, 900), j_reso=u(0.1, 0.5), j_env=u(0.3, 0.75),
                    jenv_a=0.002, jenv_d=lg(0.15, 0.6), jenv_s=u(0.2, 0.6), jenv_r=lg(0.05, 0.2), j_keytrack=u(0.3, 0.8),
                    j_vca=ch(0, 1), **fx('bass'))

    def keys():
        return base(j_cutoff=lg(800, 4000), j_reso=u(0, 0.25), j_env=u(0.2, 0.5), jenv_d=lg(0.6, 2.5),
                    jenv_s=u(0.1, 0.4), jenv_r=lg(0.3, 0.9), j_keytrack=u(0.4, 0.9), **fx('keys'))

    def brass():
        return base(j_saw=1, j_pulse=ch(0, 1), j_cutoff=lg(400, 1200), j_reso=u(0.1, 0.3), j_env=u(0.5, 0.8),
                    jenv_a=lg(0.03, 0.15), jenv_d=lg(0.4, 1), jenv_s=u(0.5, 0.8), jenv_r=lg(0.2, 0.5),
                    chorus_mode=ch(1, 2), chorus_mix=u(0.3, 0.6), rev_mix=u(0.15, 0.3))

    def pluck():
        return base(j_cutoff=lg(300, 1200), j_reso=u(0.2, 0.6), j_env=u(0.5, 0.9), jenv_d=lg(0.1, 0.5), jenv_s=0,
                    jenv_r=lg(0.1, 0.4), **fx('pluck'))

    def sweep():
        return base(j_cutoff=lg(200, 1200), j_reso=u(0.4, 0.8), j_env=u(0.3, 0.8), j_env_pol=ch(0, 1),
                    jenv_a=lg(0.5, 3), jenv_d=lg(2, 6), jenv_s=u(0.3, 0.8), jenv_r=lg(1, 4), j_lfo_flt=u(0.2, 0.5),
                    j_lfo_rate=lg(0.1, 1), j_noise=ch(0, 0.2), **fx('space'))

    def lead():
        return base(j_range=ch(1, 2), j_cutoff=lg(1000, 4000), j_reso=u(0.1, 0.4), j_env=u(0.2, 0.5),
                    jenv_s=u(0.7, 1), jenv_r=lg(0.15, 0.4), j_lfo_pitch=ch(0, 0.04, 0.08), j_lfo_rate=u(4.5, 6),
                    j_lfo_delay=ch(0.3, 0.6), **fx('lead'))

    def exp():
        return base(j_range=ch(0, 1, 2), j_pw=u(0.02, 0.98), j_pwm_src=ch(1, 2), j_sub=u(0, 1), j_noise=u(0.2, 1),
                    j_hpf=ch(2, 3, 0), j_cutoff=lg(100, 10000), j_reso=u(0.6, 1), j_env=u(0.4, 1), j_env_pol=ch(0, 1, 1),
                    j_lfo_flt=u(0.3, 1), j_lfo_rate=lg(0.1, 20), j_lfo_pitch=ch(0, 0.2, 0.6), j_vca=ch(0, 1),
                    jenv_a=lg(0.001, 3), jenv_d=lg(0.05, 8), jenv_s=u(0, 1), jenv_r=lg(0.5, 6), **fx('space'))

    b.fill([
        (22, ['Chorus Pad', 'Poly Pad', 'Silk Pad', 'Dusk Pad', 'Cloud DCO', 'Warm Poly', 'Air DCO', 'Slow Poly',
              'Dream DCO', 'Night Poly', 'Haze DCO', 'Breath Pad', 'Ether', 'Polar DCO'], pad),
        (14, ['Poly Strings', 'Synth Strings', 'Wide Strings', 'Soft Strings', 'Bright Strings', 'String Pad',
              'Analog Strings', 'Silver Strings'], strings),
        (18, ['Poly Bass', 'Sub DCO', 'Pluck Bass', 'Round DCO', 'Deep DCO', 'Funk DCO', 'Low Pulse', 'Gate Bass',
              'Bounce DCO', 'Fat DCO'], bass),
        (16, ['Poly Keys', 'DCO Piano', 'Soft DCO', 'Bright Keys', 'Chord Keys', 'Mellow DCO', 'Pulse Piano', 'Pop Keys'], keys),
        (12, ['Poly Horn', 'DCO Brass', 'Soft Horn', 'Fanfare DCO', 'Brass Chord', 'Big Brass'], brass),
        (12, ['Poly Pluck', 'DCO Pluck', 'Arp Poly', 'Short DCO', 'Reso Poly', 'Seq Poly'], pluck),
        (10, ['Poly Sweep', 'Rise DCO', 'Inverse Pad', 'Drift Pad', 'Space Poly', 'Wind DCO'], sweep),
        (8, ['Poly Lead', 'DCO Solo', 'Pulse Solo', 'Saw Solo', 'Vibe Lead', 'Wide Solo'], lead),
        (16, ['Exp Noise Choir', 'Exp HPF Swarm', 'Exp Inverse', 'Exp Sub Drone', 'Exp PWM Storm', 'Exp Gate Pulse',
               'Exp Thin Air', 'Exp Vibrato', 'Exp Dark Matter', 'Exp Breath'], exp),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- FM 4-OP
def bank_fm(b):
    def op(n, ratio, lvl, a=0.002, d=1.2, s=0.5, r=0.3, wave=0, fine=0):
        return {f'fm{n}_ratio': ratio, f'fm{n}_lvl': lvl, f'fm{n}_a': a, f'fm{n}_d': d, f'fm{n}_s': s, f'fm{n}_r': r,
                f'fm{n}_wave': wave, f'fm{n}_fine': fine}

    def epiano():
        p = dict(fm_alg=ch(4, 5), fm_velmod=u(0.6, 0.9))
        p.update(op(1, 1, 0.85, d=lg(1.5, 4), s=u(0.1, 0.3), r=lg(0.3, 0.8)))
        p.update(op(2, ch(1, 14, 7), u(0.25, 0.5), d=lg(0.3, 1.2), s=0, r=0.3))
        p.update(op(3, ch(1, 2), u(0.5, 0.8), d=lg(1, 3), s=u(0.1, 0.3), r=lg(0.3, 0.7)))
        p.update(op(4, ch(1, 3, 14), u(0.15, 0.4), d=lg(0.2, 0.8), s=0))
        p.update(fx('keys'))
        return p

    def bass():
        p = dict(fm_alg=ch(0, 1, 2), fm_fb=u(0, 0.5), fm_velmod=u(0.5, 0.9))
        p.update(op(1, ch(0.5, 1), 0.85, d=lg(0.4, 1.5), s=u(0.3, 0.7), r=lg(0.05, 0.2)))
        p.update(op(2, ch(1, 2, 0.5), u(0.3, 0.6), d=lg(0.1, 0.5), s=u(0, 0.3), r=0.1))
        p.update(op(3, ch(1, 3, 2), u(0.1, 0.4), d=lg(0.1, 0.4), s=0, r=0.1))
        p.update(op(4, ch(1, 5, 7), u(0, 0.3), d=lg(0.05, 0.3), s=0, r=0.1))
        p.update(fx('bass'))
        return p

    def bell():
        p = dict(fm_alg=ch(4, 5, 6), fm_velmod=u(0.4, 0.8))
        p.update(op(1, 1, 0.8, d=lg(2, 6), s=0, r=lg(1.5, 4)))
        p.update(op(2, ch(3.5, 2.76, 4.1, 7), u(0.3, 0.6), d=lg(1, 4), s=0, r=lg(1, 3), fine=u(0, 0.1)))
        p.update(op(3, ch(1, 2), u(0.3, 0.6), d=lg(2, 5), s=0, r=lg(1.5, 4)))
        p.update(op(4, ch(5.19, 6.3, 9, 11), u(0.2, 0.5), d=lg(0.5, 2), s=0, r=1))
        p.update(fx('space'))
        return p

    def pad():
        p = dict(fm_alg=ch(5, 6, 7), fm_lfo_rate=lg(0.2, 4), fm_lfo_amp=ch(0, 0.1), fm_lfo_pitch=ch(0, 0.03))
        p.update(op(1, 1, 0.7, a=lg(0.3, 2), d=2, s=0.9, r=lg(1, 3)))
        p.update(op(2, ch(1, 2), u(0.2, 0.45), a=lg(0.5, 2.5), d=3, s=u(0.5, 0.9), r=lg(1, 3), fine=u(0, 0.05)))
        p.update(op(3, ch(1, 0.5, 2), u(0.4, 0.7), a=lg(0.3, 2), d=2, s=0.9, r=lg(1, 3), fine=u(0.01, 0.04)))
        p.update(op(4, ch(1, 2, 3), u(0.1, 0.35), a=lg(0.5, 3), d=3, s=0.7, r=2))
        p.update(fx('pad'))
        return p

    def brass():
        p = dict(fm_alg=ch(0, 1, 4), fm_fb=u(0.2, 0.6), fm_lfo_rate=5.5, fm_lfo_pitch=ch(0, 0.03))
        p.update(op(1, 1, 0.85, a=lg(0.03, 0.1), d=1, s=0.8, r=0.3))
        p.update(op(2, 1, u(0.4, 0.65), a=lg(0.05, 0.2), d=lg(0.3, 1), s=u(0.4, 0.7), r=0.3))
        p.update(op(3, ch(1, 2), u(0.3, 0.6), a=lg(0.03, 0.15), d=0.8, s=0.7, r=0.3))
        p.update(op(4, 1, u(0.2, 0.5), a=0.05, d=0.6, s=0.6, r=0.3))
        p.update(fx('keys'))
        return p

    def pluck():
        p = dict(fm_alg=ch(0, 2, 4), fm_fb=u(0, 0.4), fm_velmod=0.8)
        p.update(op(1, 1, 0.85, d=lg(0.3, 1.5), s=0, r=lg(0.2, 0.6)))
        p.update(op(2, ch(1, 2, 3, 4), u(0.3, 0.65), d=lg(0.05, 0.3), s=0, r=0.2))
        p.update(op(3, ch(1, 2, 5), u(0.2, 0.5), d=lg(0.1, 0.5), s=0, r=0.3))
        p.update(op(4, ch(1, 7, 9), u(0.1, 0.4), d=lg(0.03, 0.2), s=0, r=0.2))
        p.update(fx('pluck'))
        return p

    def organ():
        p = dict(fm_alg=7, fm_lfo_rate=6, fm_lfo_amp=ch(0, 0.15))
        p.update(op(1, 1, u(0.6, 0.8), d=1, s=1, r=0.08))
        p.update(op(2, 2, u(0.3, 0.6), d=1, s=1, r=0.08))
        p.update(op(3, ch(3, 4), u(0.2, 0.5), d=1, s=1, r=0.08))
        p.update(op(4, ch(0.5, 6, 8), u(0, 0.3), d=1, s=1, r=0.08))
        p.update(fx('room'))
        return p

    def metal():
        p = dict(fm_alg=ch(0, 1, 3), fm_fb=u(0.4, 0.9))
        p.update(op(1, 1, 0.8, d=lg(0.5, 2), s=u(0, 0.5), r=0.5))
        p.update(op(2, ch(1.41, 2.5, 3.5, 7.1), u(0.4, 0.7), d=lg(0.3, 2), s=u(0, 0.4), r=0.5, wave=ch(0, 1, 2)))
        p.update(op(3, ch(1.73, 4.2, 6.6), u(0.3, 0.7), d=lg(0.2, 1.5), s=u(0, 0.3), r=0.5, wave=ch(0, 2)))
        p.update(op(4, ch(2.3, 5.1, 9.4), u(0.3, 0.7), d=lg(0.2, 1), s=u(0, 0.3), r=0.5))
        p.update(fx('lead'))
        return p

    def exp():
        p = dict(fm_alg=R.randrange(8), fm_fb=u(0.4, 1), fm_velmod=u(0, 1), fm_lfo_rate=lg(0.1, 20),
                 fm_lfo_pitch=ch(0, 0.1, 0.4), fm_lfo_amp=ch(0, 0.3, 0.7))
        for n in range(1, 5):
            p.update(op(n, ch(0.5, 1, 1.41, 2.76, 3.14, 4.7, 7.13, 11.2, 13.9, 15.6), u(0.3, 0.9) if n > 1 else 0.85,
                        a=lg(0.001, 2), d=lg(0.05, 6), s=u(0, 0.8), r=lg(0.2, 3), wave=R.randrange(4), fine=u(0, 0.5)))
        p.update(fx(ch('space', 'lead')))
        return p

    b.fill([
        (18, ['Tine Piano', 'FM Piano', 'Tine EP', 'Soft EP', 'Bright EP', 'Ballad EP', 'Dyno EP', 'Glass EP',
              'Classic EP', 'Mellow EP', 'Suitcase', 'Pop EP'], epiano),
        (16, ['Solid Bass', 'FM Sub', 'Eighties Bass', 'Wood Bass', 'Pick Bass', 'Synth FM Bass', 'Punch FM', 'Funk FM',
              'Rubber FM', 'Thump'], bass),
        (16, ['FM Bell', 'Tubular', 'Crystal FM', 'Chime FM', 'FM Bells', 'Ice Bell', 'Temple', 'Gamelan', 'Bell Tree',
              'Celesta FM'], bell),
        (16, ['FM Pad', 'Warm FM Pad', 'Digi Pad', 'Air FM', 'Choir FM', 'Glass Choir', 'Soft FM', 'Wave FM',
              'Dream FM', 'Shimmer FM'], pad),
        (12, ['Brass FM', 'Horns FM', 'Trumpet FM', 'Synth Horn', 'Sax FM', 'Brass Hit'], brass),
        (16, ['Pluck FM', 'Harp FM', 'Guitar FM', 'Mallet FM', 'Pizz FM', 'Koto FM', 'Vibes FM', 'Clav FM', 'Harpsi FM',
              'Steel FM'], pluck),
        (8, ['Organ FM', 'Drawbar FM', 'Perc Organ FM', 'Reed FM', 'Pipe FM', 'Combo FM'], organ),
        (10, ['Metal FM', 'Robot FM', 'Clang', 'Scrape', 'Gong FM', 'Noise FM', 'Digital Lead', 'Bite FM'], metal),
        (16, ['Exp Inharmonic', 'Exp Feedback', 'Exp Shatter', 'Exp Alien', 'Exp Gong Swell', 'Exp Bitter',
               'Exp Squeal FM', 'Exp Glass Rain', 'Exp Tremor', 'Exp Radio FM', 'Exp Bent Bell', 'Exp Static'], exp),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Drums
def bank_drum(b):
    def kit(style):
        def g():
            p = {}
            if style == '909':
                p.update(d_kick_tune=lg(45, 60), d_kick_decay=lg(0.3, 0.6), d_kick_punch=u(0.5, 0.8), d_kick_click=u(0.3, 0.6),
                         d_sn_tune=u(-2, 4), d_sn_snappy=u(0.5, 0.8), d_hh_tone=lg(6000, 10000), d_ch_decay=lg(0.03, 0.07),
                         d_oh_decay=lg(0.3, 0.6), rev_mix=ch(0, 0.08))
            elif style == '808':
                p.update(d_kick_tune=lg(38, 50), d_kick_decay=lg(0.6, 1.4), d_kick_punch=u(0.2, 0.45), d_kick_click=u(0, 0.2),
                         d_sn_tune=u(-4, 2), d_sn_snappy=u(0.3, 0.6), d_sn_decay=lg(0.1, 0.25), d_hh_tone=lg(4500, 8000),
                         d_cb_lvl=u(0.4, 0.7), d_cp_decay=lg(0.2, 0.45), rev_mix=ch(0, 0.1))
            elif style == 'tight':
                p.update(d_kick_tune=lg(50, 70), d_kick_decay=lg(0.15, 0.3), d_kick_punch=u(0.6, 0.9), d_kick_click=u(0.4, 0.8),
                         d_sn_decay=lg(0.06, 0.12), d_sn_ndecay=lg(0.08, 0.15), d_ch_decay=lg(0.015, 0.04),
                         d_oh_decay=lg(0.15, 0.3), d_tom_decay=lg(0.1, 0.25))
            elif style == 'lofi':
                p.update(d_kick_tune=lg(42, 58), d_kick_decay=lg(0.3, 0.7), d_hh_tone=lg(3000, 5500), d_sn_tune=u(-6, 0),
                         d_sn_snappy=u(0.2, 0.5), d_cy_lvl=u(0.2, 0.4), drive=u(0.2, 0.6), rev_mix=ch(0, 0.1))
            elif style == 'big':
                p.update(d_kick_tune=lg(45, 58), d_kick_decay=lg(0.5, 1), d_kick_punch=u(0.6, 0.9), d_sn_decay=lg(0.2, 0.4),
                         d_sn_ndecay=lg(0.25, 0.5), d_cp_decay=lg(0.3, 0.6), d_tom_decay=lg(0.5, 1), d_oh_decay=lg(0.5, 1),
                         d_cy_decay=lg(2, 4), rev_mix=u(0.25, 0.45), rev_size=u(0.7, 0.9))
            elif style == 'perc':
                p.update(d_kick_lvl=u(0.4, 0.7), d_tom_tune=u(-6, 8), d_tom_decay=lg(0.2, 0.6), d_tom_lvl=u(0.8, 1),
                         d_cb_tune=u(-6, 6), d_cb_lvl=u(0.7, 1), d_rim_lvl=u(0.7, 1), d_hh_lvl=u(0.3, 0.6),
                         rev_mix=u(0.1, 0.25))
            elif style == 'electro':
                p.update(d_kick_tune=lg(40, 55), d_kick_decay=lg(0.4, 0.9), d_kick_punch=u(0.4, 0.7), d_sn_tune=u(0, 8),
                         d_sn_snappy=u(0.6, 0.9), d_cp_tone=lg(900, 2000), d_hh_tune=u(-3, 5), d_ch_decay=lg(0.02, 0.06),
                         dly_mix=ch(0, 0.12), dly_time=0.375, rev_mix=ch(0.05, 0.15))
            elif style == 'deep':
                p.update(d_kick_tune=lg(35, 46), d_kick_decay=lg(0.7, 1.5), d_kick_punch=u(0.1, 0.4), d_sn_tune=u(-8, -2),
                         d_sn_decay=lg(0.15, 0.3), d_hh_tone=lg(3500, 6500), d_hh_lvl=u(0.4, 0.6), rev_mix=u(0.15, 0.3),
                         dly_mix=ch(0, 0.15), dly_time=ch(0.375, 0.5))
            p.update(d_hh_tune=p.get('d_hh_tune', u(-2, 2)), d_cy_decay=p.get('d_cy_decay', lg(1, 2.5)),
                     dly_mix=p.get('dly_mix', 0))
            return p
        return g

    b.fill([
        (14, ['Kit 909 B', 'Club 909', 'Techno Kit', 'Hard 909', 'Rave Kit', 'Peak Kit', 'Warehouse Kit', 'Acid Kit'], kit('909')),
        (14, ['Kit 808 B', 'Boom Kit', 'Trap Kit 2', 'Hip-Hop Kit', 'Bass Kit', 'Miami Kit', 'Snap Kit', 'Cowbell Kit'], kit('808')),
        (14, ['Tight Kit 2', 'Minimal Kit', 'Click Kit', 'Dry Kit', 'Short Kit', 'Micro Kit', 'Tick Kit', 'Studio Kit'], kit('tight')),
        (14, ['Lo-Fi Kit 2', 'Dusty Kit', 'Tape Kit', 'Crunch Kit', 'Vinyl Kit', 'Garage Kit', 'Grit Kit', 'Old Kit'], kit('lofi')),
        (14, ['Big Kit', 'Arena Kit', 'Room Kit', 'Stadium', 'Epic Kit', 'Ballad Kit', 'Power Kit', 'Hall Kit 2'], kit('big')),
        (14, ['Perc Kit', 'Conga Kit', 'Latin Kit', 'Tribal Kit', 'Bongo Kit', 'Block Kit', 'World Kit', 'Clave Kit'], kit('perc')),
        (14, ['Electro Kit', 'Synth Kit', 'Robo Kit', 'Funk Kit', 'Zap Kit', 'Pop Kit', 'Snare Kit', 'Clap Kit'], kit('electro')),
        (14, ['Deep Kit', 'Dub Kit 2', 'Sub Kit', 'Night Kit', 'Ambient Kit', 'Low Kit', 'Lounge Kit', 'Soft Kit 2'], kit('deep')),
        (16, ['Exp Tuned Kit', 'Exp Metal Kit', 'Exp Glitch Kit', 'Exp Toy Kit', 'Exp Space Kit', 'Exp Bent Kit',
               'Exp Clank Kit', 'Exp Laser Kit'],
         lambda: dict(d_kick_tune=lg(30, 120), d_kick_decay=lg(0.08, 1.5), d_kick_punch=u(0, 1), d_kick_click=u(0, 1),
                      d_sn_tune=u(-12, 12), d_sn_decay=lg(0.05, 1), d_sn_snappy=u(0, 1), d_cp_tone=lg(600, 3000),
                      d_tom_tune=u(-12, 12), d_tom_decay=lg(0.08, 1.2), d_hh_tune=u(-12, 12), d_hh_tone=lg(3000, 12000),
                      d_oh_decay=lg(0.1, 2), d_cy_decay=lg(0.4, 5), d_cb_tune=u(-12, 12), drive=u(0, 0.8),
                      dly_mix=u(0, 0.35), dly_fb=u(0.3, 0.7), dly_time=ch(0.125, 0.1875, 0.25, 0.375), rev_mix=u(0, 0.4))),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- String Machine
def bank_str(b):
    def strings():
        return dict(st_16=u(0.3, 0.9), st_8=u(0.6, 1), st_4=u(0, 0.6), st_wave=0, st_tone=lg(1500, 8000),
                    st_attack=lg(0.05, 1.2), st_release=lg(0.4, 2.5), st_vibrato=u(0, 0.3), st_ensemble=u(0.5, 1),
                    st_phaser=ch(0, 0, 0.3), rev_mix=u(0.15, 0.4), rev_size=u(0.6, 0.9), dly_mix=ch(0, 0.1))

    def brass():
        return dict(st_16=u(0.3, 0.8), st_8=u(0.6, 1), st_4=u(0, 0.4), st_wave=1, st_tone=lg(1200, 5000),
                    st_attack=lg(0.02, 0.3), st_release=lg(0.2, 1), st_vibrato=u(0, 0.2), st_ensemble=u(0.3, 0.8),
                    st_phaser=ch(0, 0.4), rev_mix=u(0.1, 0.3))

    def phaser():
        return dict(st_16=u(0.4, 0.9), st_8=u(0.6, 1), st_4=u(0.1, 0.7), st_wave=ch(0, 0, 1), st_tone=lg(2000, 8000),
                    st_attack=lg(0.1, 1.5), st_release=lg(0.8, 3), st_ensemble=u(0.6, 1), st_phaser=u(0.5, 1),
                    st_ph_rate=lg(0.08, 1), st_ph_fb=u(0.3, 0.8), rev_mix=u(0.25, 0.45), rev_size=u(0.7, 0.92))

    def dark():
        return dict(st_16=u(0.7, 1), st_8=u(0.4, 0.8), st_4=0, st_tone=lg(500, 1500), st_attack=lg(0.3, 2.5),
                    st_release=lg(1, 4), st_ensemble=u(0.6, 1), st_vibrato=u(0, 0.15), rev_mix=u(0.3, 0.5),
                    rev_size=u(0.8, 0.95))

    def bright():
        return dict(st_16=u(0, 0.4), st_8=u(0.5, 1), st_4=u(0.5, 1), st_tone=lg(5000, 12000), st_attack=lg(0.01, 0.3),
                    st_release=lg(0.3, 1.2), st_vibrato=u(0.1, 0.35), st_ensemble=u(0.5, 1), rev_mix=u(0.15, 0.35),
                    dly_mix=ch(0, 0.15))

    def space():
        p = strings()
        p.update(st_attack=lg(0.8, 3), st_release=lg(2, 5), **fx('space'))
        return p

    b.fill([
        (34, ['Analog Strings', 'Ensemble Pad', 'Silk Strings', 'Warm Strings', 'Wide Strings', 'Chamber', 'Soft Section',
              'Velvet Strings', 'Viola Synth', 'Legato Strings', 'Sweet Strings', 'Film Strings', 'Gentle Strings',
              'Classic Ensemble', 'Long Strings', 'Lush Strings'], strings),
        (20, ['Synth Brass', 'Soft Brass', 'Horn Ensemble', 'Brass Pad', 'Bright Brass', 'Mellow Brass', 'Brass Swell',
              'Reed Ensemble', 'Fanfare Str', 'Brass Strings'], brass),
        (20, ['Phase Strings', 'Phase Ensemble', 'Swirl', 'Phaser Pad', 'Space Phase', 'Airflow', 'Orbit', 'Liquid Strings',
              'Phase Brass', 'Rotor Strings'], phaser),
        (14, ['Low Strings', 'Cello Section', 'Contrabass', 'Dark Ensemble', 'Shadow Strings', 'Night Strings', 'Doom'], dark),
        (12, ['High Strings', 'Violin Section', 'Bright Section', 'Glass Strings', 'Airy Strings', 'Shine'], bright),
        (12, ['Space Ensemble', 'Nebula', 'Cathedral Str', 'Infinite', 'Galaxy', 'Ambient Str'], space),
        (16, ['Exp Jet Phaser', 'Exp Comb Str', 'Exp Seasick', 'Exp Swarm Str', 'Exp Tape Warble', 'Exp Ice Organ',
               'Exp Sub Choir', 'Exp Spiral'],
         lambda: dict(st_16=u(0, 1), st_8=u(0, 1), st_4=u(0, 1), st_wave=ch(0, 1), st_tone=lg(400, 12000),
                      st_attack=lg(0.005, 3), st_release=lg(0.5, 5), st_vibrato=u(0.4, 1), st_ensemble=u(0, 1),
                      st_phaser=u(0.7, 1), st_ph_rate=lg(0.05, 2), st_ph_fb=u(0.7, 0.9), drive=u(0, 0.5),
                      **fx('space'))),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Wavetable
def bank_wt(b):
    def base(**k):
        p = dict(wt_table=ch(0, 1, 2, 3), wt_pos=u(0, 1), wt_env_pos=u(-0.5, 0.6), wt_detune=lg(2, 25))
        p.update(k)
        return p

    def pad():
        return base(wt_lfo_pos=u(0.1, 0.5), wt_lfo_rate=lg(0.05, 0.8), wt_cutoff=lg(1500, 8000), wt_reso=u(0, 0.3),
                    wt_flt_env=u(-0.5, 1), wtm_a=lg(0.5, 3), wtm_d=lg(1, 5), wtm_s=u(0.3, 0.8), wta_a=lg(0.3, 2.5),
                    wta_d=2, wta_s=u(0.8, 1), wta_r=lg(1, 3.5), **fx('pad'))

    def bass():
        return base(wt_table=ch(0, 1, 3), wt_detune=lg(1, 8), wt_sub=u(0.3, 0.8), wt_cutoff=lg(300, 1500),
                    wt_reso=u(0.1, 0.5), wt_flt_env=u(1, 3.5), wtm_d=lg(0.15, 0.6), wtm_s=u(0, 0.3), wta_d=lg(0.2, 0.8),
                    wta_s=u(0.5, 1), wta_r=lg(0.05, 0.2), wt_keytrack=u(0.3, 0.7), **fx('bass'))

    def lead():
        return base(wt_detune=lg(5, 20), wt_cutoff=lg(2000, 9000), wt_reso=u(0.1, 0.4), wt_flt_env=u(0.3, 2),
                    wt_lfo_pos=ch(0, 0.15, 0.3), wt_lfo_rate=lg(0.3, 6), wtm_d=lg(0.3, 1.5), wta_s=u(0.8, 1),
                    wta_r=lg(0.15, 0.5), bend_range=ch(2, 12), **fx('lead'))

    def keys():
        return base(wt_table=ch(1, 2, 3), wt_cutoff=lg(2000, 8000), wt_flt_env=u(0.5, 2), wtm_d=lg(0.3, 1.5),
                    wtm_s=u(0, 0.3), wta_d=lg(0.8, 2.5), wta_s=u(0.1, 0.4), wta_r=lg(0.3, 0.9), **fx('keys'))

    def pluck():
        return base(wt_env_pos=u(0.3, 0.9), wt_cutoff=lg(800, 4000), wt_reso=u(0.1, 0.5), wt_flt_env=u(2, 4.5),
                    wtm_d=lg(0.08, 0.4), wtm_s=0, wta_d=lg(0.2, 0.7), wta_s=0, wta_r=lg(0.15, 0.4), **fx('pluck'))

    def sweep():
        return base(wt_lfo_pos=u(0.4, 1), wt_lfo_rate=lg(0.03, 0.3), wt_env_pos=u(-1, 1), wt_cutoff=lg(800, 5000),
                    wt_reso=u(0.3, 0.7), wtm_a=lg(1, 6), wtm_d=lg(3, 9), wtm_s=u(0.2, 0.8), wta_a=lg(0.5, 3),
                    wta_s=1, wta_r=lg(2, 5), **fx('space'))

    def vocal():
        return base(wt_table=1, wt_lfo_pos=u(0.2, 0.6), wt_lfo_rate=lg(0.2, 3), wt_cutoff=lg(2000, 7000),
                    wta_a=lg(0.05, 0.6), wta_s=0.9, wta_r=lg(0.5, 1.5), **fx('pad'))

    b.fill([
        (24, ['Wave Pad', 'Morph Pad', 'Table Pad', 'Evolve', 'Drift Pad', 'Shimmer', 'Wide Wave', 'Soft Morph',
              'Glass Morph', 'Aurora', 'Pulse Wave', 'Digital Air', 'Breathing', 'Spectral'], pad),
        (18, ['Wave Bass', 'Digi Bass', 'Morph Bass', 'Growl Wave', 'Formant Low', 'Sub Wave', 'Reese', 'Neuro', 'Table Bass'], bass),
        (16, ['Wave Lead', 'Digi Lead', 'Morph Lead', 'Glass Lead', 'Saw Stack', 'Hyper Lead', 'Bright Wave', 'Vowel Lead'], lead),
        (14, ['Wave Keys', 'Digi Keys', 'Glass Piano', 'Bell Wave', 'Wave Piano', 'Morph Keys', 'Crystal Keys'], keys),
        (14, ['Wave Pluck', 'Digi Pluck', 'Glass Pluck', 'Morph Pluck', 'Zap Pluck', 'Tick Wave', 'Click Wave'], pluck),
        (14, ['Wave Sweep', 'Scanner', 'Time Lapse', 'Ice Field', 'Deep Space', 'Data Stream', 'Machine'], sweep),
        (12, ['Vox Pad', 'Choir Wave', 'Vowel Pad', 'Ooh Aah', 'Talk Pad', 'Mouth'], vocal),
        (16, ['Exp Scan Fast', 'Exp Wave Glitch', 'Exp Comb Scan', 'Exp Formant Zap', 'Exp Digi Chaos', 'Exp Rotor Wave',
               'Exp Reverse', 'Exp Fracture', 'Exp Table Rain', 'Exp Granular'],
         lambda: base(wt_pos=u(0, 1), wt_env_pos=ch(-1, 1, -0.8, 0.8), wt_lfo_pos=u(0.5, 1), wt_lfo_rate=lg(2, 20),
                      wt_detune=lg(15, 50), wt_sub=u(0, 0.6), wt_cutoff=lg(200, 15000), wt_reso=u(0.5, 0.9),
                      wt_flt_env=u(-5, 5), wtm_a=lg(0.001, 3), wtm_d=lg(0.05, 6), wtm_s=u(0, 1), wta_a=lg(0.001, 2),
                      wta_s=u(0.5, 1), wta_r=lg(0.5, 4), **fx(ch('space', 'lead')))),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Macro Osc
def bank_macro(b):
    # Modell 4 (Additiv) und 6 (Schwarm) sind am teuersten: seltener verwenden
    def base(models, **k):
        p = dict(mc_model=ch(*models), mc_harm=u(0, 1), mc_timbre=u(0.1, 0.9), mc_morph=u(0.1, 0.9),
                 mc_env_timbre=u(-0.3, 0.6), mc_env_morph=u(-0.3, 0.4))
        p.update(k)
        return p

    def pad():
        return base((0, 1, 2, 3, 5, 5, 6, 4), mc_sustain=1, mc_decay=lg(1, 4), mc_lfo_rate=lg(0.1, 1.5),
                    mc_lfo_timbre=u(0.1, 0.4), mc_lpg_color=u(0.3, 0.8), **fx('pad'))

    def bass():
        return base((0, 1, 2, 2), mc_sustain=ch(0, 1), mc_decay=lg(0.2, 0.8), mc_lpg_color=u(0.4, 0.9),
                    mc_timbre=u(0.1, 0.6), **fx('bass'))

    def pluck():
        return base((0, 1, 2, 3, 4), mc_sustain=0, mc_decay=lg(0.15, 0.9), mc_lpg_color=u(0.2, 0.8),
                    mc_env_timbre=u(0.2, 0.8), **fx('pluck'))

    def lead():
        return base((0, 1, 2, 3), mc_sustain=1, mc_decay=lg(0.3, 1.5), mc_lfo_rate=lg(3, 7), mc_lfo_timbre=u(0, 0.25),
                    mc_lpg_color=u(0.5, 1), bend_range=ch(2, 7), **fx('lead'))

    def chord():
        return base((5,), mc_sustain=ch(0, 1), mc_decay=lg(0.3, 2), mc_lpg_color=u(0.3, 0.8), **fx('keys'))

    def vocal():
        return base((3,), mc_sustain=1, mc_decay=lg(0.5, 2), mc_lfo_rate=lg(0.2, 3), mc_lfo_timbre=u(0.1, 0.5),
                    **fx('pad'))

    def noise():
        return base((7,), mc_sustain=ch(0, 1), mc_decay=lg(0.05, 2), mc_timbre=u(0.3, 0.95), **fx('space'))

    def perc():
        return base((1, 2, 7), mc_sustain=0, mc_decay=lg(0.1, 0.4), mc_lpg_color=u(0.4, 0.9), mc_env_timbre=u(0.4, 1),
                    **fx('room'))

    b.fill([
        (22, ['Macro Pad', 'Fold Pad', 'Digital Pad', 'Morph Pad', 'Air Macro', 'Swarm Soft', 'Additive Air',
              'Harmonic Pad', 'Macro Air', 'Organic Pad', 'Resonant Pad', 'Glow Macro'], pad),
        (16, ['Macro Bass', 'Fold Bass', 'FM Low', 'Gate Bass', 'Buzz Bass', 'Round Fold', 'Thump Bass', 'Edge Bass'], bass),
        (20, ['LPG Pluck', 'Fold Pluck', 'Macro Pluck', 'West Coast', 'Bongo LPG', 'Wood Pluck', 'Ping', 'Bongo Ping',
              'FM Ping', 'Formant Ping', 'Drop'], pluck),
        (16, ['Macro Lead', 'Fold Lead', 'Formant Solo', 'FM Solo', 'Sharp Lead', 'Buzz Lead', 'Nasal Lead', 'Glass Solo'], lead),
        (12, ['Chord Macro', 'Minor Chord', 'Major Chord', 'Sus Chord', 'Dub Chord', 'Chord Pluck', 'Stab Chord'], chord),
        (10, ['Vowel Pad', 'Ahh', 'Ooh', 'Talk Box', 'Choir Macro', 'Formant Drone'], vocal),
        (8, ['Wind', 'Ocean', 'Breath', 'Hiss Tone', 'Storm', 'Whistle Wind'], noise),
        (8, ['Click', 'Rim LPG', 'Metal Hit', 'Clank', 'Shaker LPG', 'Snap'], perc),
        (16, ['Exp Fold Chaos', 'Exp Ring Fold', 'Exp Formant Glitch', 'Exp FM Scream', 'Exp Noise Tone', 'Exp Swarm Drift',
               'Exp Morph Storm', 'Exp Bell Fold', 'Exp Pinged', 'Exp Chord Smear'],
         lambda: base((0, 1, 1, 2, 2, 3, 5, 7), mc_harm=u(0, 1), mc_timbre=u(0.6, 1), mc_morph=u(0, 1),
                      mc_env_timbre=u(-1, 1), mc_env_morph=u(-1, 1), mc_sustain=ch(0, 1), mc_decay=lg(0.05, 4),
                      mc_lpg_color=u(0, 1), mc_lfo_rate=lg(0.1, 20), mc_lfo_timbre=u(0.3, 1), **fx('space'))),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Saiten & Mallets
def bank_pluck(b):
    def model(m, decay, bright, **k):
        def g():
            p = dict(pl_model=m, pl_decay=lg(*decay), pl_bright=u(*bright), pl_position=u(0.1, 0.45),
                     pl_hard=u(0.3, 0.9), pl_struct=u(0, 0.6), pl_damp=u(0.2, 0.7))
            for kk, vv in k.items():
                p[kk] = vv() if callable(vv) else vv
            p.update(fx(ch('pluck', 'room', 'keys')))
            return p
        return g

    b.fill([
        (34, ['Nylon', 'Acoustic', 'Steel String', 'Banjo', 'Mandolin', 'Lute', 'Pizzicato', 'Harp Gliss', 'Sitar',
              'Dulcimer', 'Zither', 'Bouzouki', 'Ukulele', 'Shamisen', 'Oud', 'Clean Guitar', 'Muted Guitar', 'Harpsichord',
              'Bass Guitar', 'Upright Pluck', 'Cimbalom', 'Guzheng'], model(0, (0.5, 6), (0.3, 0.9))),
        (20, ['Wood Marimba', 'Soft Marimba', 'Bass Marimba', 'Balafon', 'Log Drum', 'Wood Mallet', 'Bamboo',
              'Xylo Bright', 'Temple Block', 'Mbira'], model(1, (0.3, 2.5), (0.3, 0.8))),
        (18, ['Vibes', 'Soft Vibes', 'Jazz Vibes', 'Tremolo Vibes', 'Celesta', 'Metal Mallet', 'Bright Vibes', 'Dream Vibes'],
         model(2, (1, 5), (0.4, 0.9), pl_tremolo=lambda: ch(0, 0.3, 0.5))),
        (22, ['Small Bell', 'Hand Bell', 'Bell Choir', 'Tibetan Bowl', 'Wind Chime', 'Gong', 'Cow Bell', 'Triangle',
              'Crotale', 'Temple Bell', 'Sleigh Bell', 'Singing Bowl'], model(3, (1.5, 10), (0.4, 0.9))),
        (18, ['Tube Bell', 'Pipe', 'Metal Pipe', 'Chimes', 'Bottle', 'Hollow Tube', 'Air Pipe', 'Glass Tube'],
         model(4, (1, 6), (0.3, 0.8))),
        (16, ['Exp Prepared', 'Exp Bowed Metal', 'Exp Stiff Wire', 'Exp Glass Harp', 'Exp Spring', 'Exp Gong Wire',
               'Exp Bent Bell', 'Exp Long Tine', 'Exp Rattle', 'Exp Shimmer Bar'],
         model(ch(0, 3, 4), (3, 12), (0.6, 1), pl_struct=lambda: u(0.7, 1), pl_position=lambda: u(0.02, 0.5),
               pl_damp=lambda: u(0, 0.3), pl_tremolo=lambda: ch(0, 0.6, 1))),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Orgel
def bank_organ(b):
    PRESETS = [  # Zugriegel 16' 5 1/3' 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1'
        '888000000', '888800000', '888888888', '868000000', '808000008', '008000000', '888000008', '800000888',
        '688600000', '876500000', '843000000', '888600000', '685300000', '676543210', '888400004', '806000000',
        '008800000', '888886000', '400800000', '003000888', '888040000', '868600006', '845000000', '885000040',
        '808400000', '800808000', '864200000', '880080000', '007740000', '666666666', '876543200', '858000000',
    ]

    def make():
        bars = ch(*PRESETS)
        p = {f'or_d{i}': int(c) for i, c in enumerate(bars)}
        # leichte Abwandlungen
        for i in range(9):
            if R.random() < 0.15:
                p[f'or_d{i}'] = max(0, min(8, p[f'or_d{i}'] + ch(-2, -1, 1, 2)))
        if all(v == 0 for v in p.values()):
            p['or_d2'] = 8
        p.update(or_perc=ch(0, 0, 1, 2), or_perc_fast=ch(0, 1), or_perc_lvl=u(0.4, 0.8), or_click=u(0, 0.6),
                 or_leslie=ch(0, 1, 1, 2), or_leslie_mix=u(0.4, 0.9), drive=ch(0, 0, 0.15, 0.3, 0.5),
                 rev_mix=u(0.05, 0.3), rev_size=u(0.5, 0.85))
        return p

    def church():
        p = {f'or_d{i}': int(c) for i, c in enumerate(ch('888888888', '868686868', '808080808', '888808080', '848484848'))}
        p.update(or_perc=0, or_click=u(0, 0.2), or_leslie=0, rev_mix=u(0.4, 0.6), rev_size=u(0.88, 0.98))
        return p

    b.fill([
        (80, ['Jazz B', 'Blues Organ', 'Soul Organ', 'Groove Organ', 'Smoky', 'Club Organ', 'Rock Drawbar', 'Funk Drawbar',
              'Shuffle', 'Gospel Full', 'Ballad 2', 'Soft Drawbar', 'Lounge', 'Organ Bass', 'Perc 3rd', 'Swing Organ',
              'Groove Trio', 'Organ Trio', 'Drawbar Pad', 'Hard Rock Org', 'Classic Bars', 'Bright Bars', 'Mellow Bars', 'Dark Bars',
              'Upper Manual', 'Lower Manual', 'Pedal Bars', 'Rotary Slow', 'Rotary Fast', 'Overdrive Org', 'Dirty Bars',
              'Clean Bars', 'Pop Organ', 'Reggae Bubble', 'Ska Organ', 'Sixties', 'Psychedelic', 'Baroque Pop',
              'Prog Organ', 'Fusion Bars'], make),
        (32, ['Cathedral', 'Chapel', 'Pipe Organ', 'Plenum', 'Principal', 'Flute Stop', 'Mixture', 'Bach Organ',
              'Wedding', 'Requiem', 'Sanctus', 'Hymn', 'Choral Organ', 'Diapason', 'Great Organ', 'Swell Organ'], church),
        (16, ['Exp Odd Bars', 'Exp Bell Organ', 'Exp Spin', 'Exp Fuzz Organ', 'Exp Calliope', 'Exp Hollow',
               'Exp Click Org', 'Exp Fifths'],
         lambda: dict({f'or_d{i}': R.randrange(9) for i in range(9)}, or_d2=R.randrange(4, 9), or_perc=ch(1, 2),
                      or_perc_fast=ch(0, 1), or_perc_lvl=u(0.6, 1), or_click=u(0.5, 1), or_leslie=2,
                      or_leslie_mix=u(0.8, 1), drive=u(0.4, 1), **fx('space'))),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Chiptune
def bank_chip(b):
    def base(**k):
        p = dict(ch_wave=ch(0, 0, 1, 2, 4), ch_pw=ch(0.125, 0.25, 0.5), cha_d=lg(0.05, 0.5), cha_s=u(0.3, 1),
                 cha_r=lg(0.03, 0.3), ch_bits=ch(4, 6, 8, 8, 12, 16), ch_downsample=ch(1, 1, 1, 2, 4))
        p.update(k)
        return p

    def lead():
        return base(ch_wave=ch(0, 0, 2, 4), ch_vib=u(0.1, 0.5), ch_vib_delay=u(0.1, 0.6), ch_pwm_depth=ch(0, 0.3, 0.6),
                    ch_pwm_rate=lg(0.5, 6), **fx('lead'))

    def arp():
        return base(ch_arp=ch(1, 2), ch_arp_rate=ch(12, 16, 20, 25, 30, 40), cha_s=u(0.6, 1), **fx('pluck'))

    def bass():
        return base(ch_wave=ch(0, 1, 1, 2), ch_pw=ch(0.25, 0.5), cha_s=u(0.6, 1), cha_r=lg(0.02, 0.1), ch_flt=ch(0, 1),
                    ch_cutoff=lg(300, 2000), **fx('bass'))

    def perc():
        return base(ch_wave=ch(3, 3, 0, 1), cha_d=lg(0.06, 0.3), cha_s=0, cha_r=lg(0.05, 0.15), ch_flt=0,
                    ch_bits=ch(6, 8, 12), ch_downsample=ch(1, 2), **fx('dry'))

    def pad():
        return base(ch_wave=ch(0, 1, 4), cha_a=lg(0.1, 1), cha_s=u(0.7, 1), cha_r=lg(0.4, 1.5), ch_pwm_depth=u(0.3, 0.8),
                    ch_pwm_rate=lg(0.2, 2), ch_flt=ch(0, 1), ch_cutoff=lg(1000, 5000), ch_vib=ch(0, 0.2), **fx('pad'))

    def fxs():
        return base(ch_wave=ch(0, 2, 3), ch_vib=u(0.5, 1), ch_vib_delay=0, ch_arp=ch(0, 1, 2), ch_arp_rate=ch(40, 60),
                    ch_bits=ch(2, 3, 4), ch_downsample=ch(4, 8, 16), **fx('space'))

    b.fill([
        (26, ['8-Bit Lead', 'Console Lead', 'Pulse Solo', 'Hero Theme', 'Square Hero', 'Vibrato Chip', 'Handheld',
              'Level One', 'Boss Theme', 'Chip Flute', 'Retro Solo', 'Saw Chip', 'Overworld', 'Castle'], lead),
        (22, ['Chip Arp 2', 'Chord Arp', 'Fast Arp', 'Home Comp Arp', 'Major Arp', 'Minor Arp', 'Demo Arp', 'Tracker Arp',
              'Cascade', 'Arp Bells'], arp),
        (20, ['Chip Bass', 'Tri Bass', 'Pulse Bass 2', 'Saw Bass 8', 'Bit Bass', 'Low Square', 'Tracker Bass', 'Gate Chip'], bass),
        (16, ['Chip Kick', 'Chip Snare', 'Chip Hat', 'Noise Burst', 'Blip Perc', 'Tick', 'Laser Shot', 'Coin'], perc),
        (14, ['Chip Pad', 'PWM Chip Pad', 'Soft 8-Bit', 'Pixel Pad', 'Dream Chip', 'Night Level', 'Pulse Choir'], pad),
        (14, ['Power Up', 'Game Over', 'Jump', 'Explosion', 'Teleport', '1-Up', 'Warp Zone', 'Glitch'], fxs),
        (16, ['Exp Bit Rot', 'Exp Alias', 'Exp Glitch Arp', 'Exp Lo-Res Pad', 'Exp Crush Noise', 'Exp Broken Cart',
               'Exp Chip Choir', 'Exp Data Burst'],
         lambda: base(ch_wave=R.randrange(5), ch_pw=u(0.05, 0.5), ch_pwm_rate=lg(0.1, 10), ch_pwm_depth=u(0, 1),
                      cha_a=lg(0.001, 1), cha_s=u(0.3, 1), cha_r=lg(0.1, 2), ch_flt=ch(0, 1, 2, 3), ch_cutoff=lg(200, 8000),
                      ch_reso=u(0.3, 0.9), ch_arp=ch(0, 1, 2), ch_arp_rate=lg(4, 60), ch_vib=u(0, 1), ch_bits=ch(3, 4, 5),
                      ch_downsample=ch(2, 4, 8, 12), **fx('space'))),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Ambient & Drone
def bank_amb(b):
    def base(**k):
        p = dict(am_wave=u(0.1, 0.7), am_density=ch(2, 3, 3, 4, 5), am_detune=u(4, 20), am_stack=ch(0, 1, 1, 2, 3, 4, 5, 6),
                 am_drift=u(0.2, 0.6), am_motion=lg(0.02, 0.3), am_cutoff=lg(500, 4000), am_reso=u(0, 0.4),
                 am_flt_mod=u(0.2, 0.7), am_attack=lg(1.5, 10), am_release=lg(4, 15), am_shimmer=ch(0, 0.2, 0.35, 0.5),
                 rev_mix=u(0.4, 0.62), rev_size=u(0.85, 0.98), rev_damp=u(0.15, 0.5))
        p.update(k)
        return p

    def pad():
        return base(chorus_mode=ch(0, 1, 2), chorus_mix=u(0.3, 0.7))

    def drone():
        return base(am_wave=u(0.4, 0.95), am_density=ch(4, 5, 6), am_stack=ch(0, 1, 2, 3), am_cutoff=lg(250, 1200),
                    am_reso=u(0.2, 0.6), am_flt_mod=u(0.4, 0.9), am_motion=lg(0.01, 0.08), am_attack=lg(5, 20),
                    am_release=lg(10, 25), am_noise=ch(0, 0, 0.2))

    def gen():
        return base(am_drone_lvl=u(0.2, 0.7), am_gen=ch(1, 2, 2, 3), am_scale=R.randrange(7), am_gen_range=ch(2, 2, 3, 4),
                    am_gen_len=lg(1.5, 10), am_gen_bright=u(0.1, 0.7), am_gen_lvl=u(0.5, 0.9),
                    dly_mix=u(0.2, 0.45), dly_fb=u(0.4, 0.65), dly_time=ch(0.375, 0.5, 0.6))

    def bells():
        return base(am_drone_lvl=ch(0, 0, 0.2), am_gen=ch(2, 3), am_scale=R.randrange(7), am_gen_range=ch(2, 3, 4),
                    am_gen_len=lg(0.6, 5), am_gen_bright=u(0.4, 0.9), am_gen_lvl=0.9, am_attack=1, am_release=4,
                    dly_mix=u(0.25, 0.5), dly_fb=u(0.4, 0.65), dly_time=ch(0.25, 0.375, 0.5))

    def texture():
        return base(am_wave=u(0.6, 1), am_noise=u(0.3, 0.8), am_comb=ch(0, 0.4, 0.7), am_cutoff=lg(400, 3000),
                    am_flt_mod=u(0.5, 1), am_motion=lg(0.05, 0.5), drive=ch(0, 0.15, 0.3))

    def shimmer():
        return base(am_wave=u(0.1, 0.5), am_stack=ch(1, 3, 4, 6), am_shimmer=u(0.6, 0.95), am_cutoff=lg(1500, 6000))

    def exp():
        return base(am_wave=u(0, 1), am_density=R.randrange(1, 7), am_detune=u(0, 40), am_stack=R.randrange(7),
                    am_drift=u(0.5, 1), am_motion=lg(0.1, 2), am_cutoff=lg(100, 10000), am_reso=u(0.5, 0.95),
                    am_flt_mod=u(0.6, 1), am_noise=u(0, 0.7), am_comb=u(0.3, 1), am_attack=lg(0.05, 10),
                    am_release=lg(1, 20), am_shimmer=u(0, 1), am_gen=ch(0, 1, 3), am_scale=R.randrange(7),
                    am_gen_bright=u(0.5, 1), drive=u(0, 0.5), dly_mix=u(0, 0.4), dly_fb=u(0.5, 0.75))

    b.fill([
        (22, ['Drift Pad', 'Slow Cloud', 'Still Water', 'Haze', 'Aurora Pad', 'Morning Mist', 'Warm Field', 'Silver Air',
              'Weightless', 'Calm Sea', 'Soft Horizon', 'Floating'], pad),
        (20, ['Low Drone', 'Earth Drone', 'Cave Drone', 'Engine Room', 'Monolith', 'Deep Hum', 'Organ Drone', 'Fifth Drone',
              'Tanpura Drone', 'Abyss'], drone),
        (20, ['Generator', 'Night Garden', 'Slow Notes', 'Lullaby Gen', 'Pentatonic Sky', 'Dorian Walk', 'Lydian Light',
              'Minor Dream', 'Star Field', 'Wanderer'], gen),
        (14, ['Glass Rain', 'Wind Chimes Gen', 'Crystal Drops', 'Bell Garden', 'Music Box Gen', 'Raindrops', 'Sparkle'], bells),
        (12, ['Tape Hiss', 'Vinyl Dust', 'Resonator', 'Comb Field', 'Static Air', 'Storm Front'], texture),
        (8, ['Shimmer Pad', 'Heaven', 'Ascension', 'Light Beam'], shimmer),
        (16, ['Exp Feedback Fog', 'Exp Comb Swarm', 'Exp Noise Choir', 'Exp Fast Drift', 'Exp Metal Drone', 'Exp Glitch Field',
              'Exp Broken Tape', 'Exp Bell Storm', 'Exp Ring Cloud', 'Exp Unstable'], exp),
    ], PER_BANK - 16)


# ---------------------------------------------------------------- Modular
def bank_mod(b):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import mod_patches
    RM = random.Random(20261206)      # eigener Zufall: die übrigen Bänke bleiben unverändert
    import math
    um = lambda a, c: RM.uniform(a, c)
    lgm = lambda a, c: math.exp(RM.uniform(math.log(a), math.log(c)))
    chm = lambda *xs: RM.choice(xs)
    cats = mod_patches.make_bank(um, lgm, chm, RM)
    weights = [c[0] for c in cats]
    total = PER_BANK - 16
    counts = [int(total * w / sum(weights)) for w in weights]
    i = 0
    while sum(counts) < total:
        counts[i % len(counts)] += 1
        i += 1
    for (w, names, gen), n in zip(cats, counts):
        pool = list(names)
        RM.shuffle(pool)
        for j in range(n):
            b.add(pool[j % len(pool)], gen())


def curated_mod_code(defs):
    """C-Code der 16 handgemachten Modular-Patches (für presets_factory.c)."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import mod_patches
    b = Bank(ENG.index('ENG_MOD'), defs, [])
    for name, p in mod_patches.curated():
        b.add(name, p)
    return b.code()


# ---------------------------------------------------------------- Ausgabe
def main():
    defs = load_defs()
    if '--curated-mod' in sys.argv:
        print('\n'.join(curated_mod_code(defs)))
        return
    only = None
    if '--engine' in sys.argv:
        only = int(sys.argv[sys.argv.index('--engine') + 1])
    taken = existing_names()
    gens = [bank_va, bank_mono, bank_acid, bank_dco, bank_fm, bank_drum, bank_str, bank_wt, bank_macro, bank_pluck,
            bank_organ, bank_chip, bank_amb, bank_mod]
    if only is not None:
        # nur eine Bank neu erzeugen, die übrigen (bereits lautheitsangepassten) Abschnitte bleiben
        b = Bank(only, defs, taken.get(only, []))
        gens[only](b)
        b.items = b.items[:PER_BANK - len(taken.get(only, []))]
        sec = [f'    /* ---- {ENG[only]}: {len(b.items)} weitere ---- */'] + b.code()
        src = open(OUT, encoding='utf-8').read().rstrip('\n').split('\n')
        start = next((i for i, l in enumerate(src) if l.startswith(f'    /* ---- {ENG[only]}:')), None)
        if start is None:
            src += sec
        else:
            end = next((i for i in range(start + 1, len(src)) if src[i].startswith('    /* ---- ENG_')), len(src))
            src = src[:start] + sec + src[end:]
        open(OUT, 'w', encoding='utf-8').write('\n'.join(src) + '\n')
        print(f'{OUT}: {ENG[only]} mit {len(b.items)} Klängen ersetzt')
        return
    lines = ['/* Automatisch erzeugt von tools/gen_presets.py – Werksklänge 17-128 je Engine.',
             ' * Nicht von Hand ändern: Generator anpassen und neu erzeugen, danach',
             ' * test/presets_check + tools/normalize_presets.py für die Lautstärken. */']
    total = 0
    for e, gen in enumerate(gens):
        have = len(taken.get(e, []))
        b = Bank(e, defs, taken.get(e, []))
        gen(b)
        b.items = b.items[:PER_BANK - have]
        lines.append(f'    /* ---- {ENG[e]}: {len(b.items)} weitere ---- */')
        lines += b.code()
        total += len(b.items)
    open(OUT, 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
    print(f'{OUT}: {total} Klänge')


if __name__ == '__main__':
    main()
