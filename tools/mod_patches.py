#!/usr/bin/env python3
"""
Patches für die Modular-Engine (Engine 13): Bausteine, 16 handgemachte Werks-Patches
und ein Generator für die Plätze 17-128 (über tools/gen_presets.py --engine 13).

Ein Patch ist eine Liste von bis zu 8 Modulen (Typ, Eingang A, Eingang B, Regler 1-3)
plus Ausgang, Release und Pegel. Die Reglerwerte sind 0..1; die Hilfsfunktionen unten
rechnen musikalische Werte (Hz, Halbtöne, Sekunden) in Reglerwerte um, genauso wie
main/eng_mod.c sie zurückrechnet.
"""
import math

TYPES = ['off', 'vco', 'noise', 'lpf', 'hpf', 'bpf', 'vca', 'adsr', 'lfo', 'mix', 'sh', 'slew', 'quant',
         'fold', 'comb', 'ring', 'clkdiv', 'atten']
SRC = {None: 0, 'm1': 1, 'm2': 2, 'm3': 3, 'm4': 4, 'm5': 5, 'm6': 6, 'm7': 7, 'm8': 8,
       'note': 9, 'gate': 10, 'vel': 11, 'modw': 12, 'rand': 13, 'clock': 14}
WAVE = {'sine': 0.0, 'tri': 1 / 3, 'saw': 2 / 3, 'square': 1.0}
LFO_SHAPE = {'sine': 0.0, 'tri': 0.2, 'saw': 0.4, 'square': 0.6, 'sh': 0.8, 'smooth': 1.0}
SCALE = {'chrom': 0.0, 'major': 0.13, 'minor': 0.26, 'penta': 0.38, 'mpenta': 0.51, 'dorian': 0.63, 'whole': 0.76, 'oct': 0.9}


def cut(hz):            # Filter-Cutoff
    return max(0.0, min(1.0, (math.log2(hz) - 4.3219) / 9.8))


def semi(st):           # VCO-Stimmung / Comb-Stimmung in Halbtönen (-24..24)
    return max(0.0, min(1.0, (st + 24) / 48))


def att(s):             # ADSR-Attack in Sekunden
    return max(0.0, min(1.0, math.log2(max(s, 0.001) / 0.001) / 12.3))


def dec(s):             # ADSR-Decay/Release in Sekunden
    return max(0.0, min(1.0, math.log2(max(s, 0.005) / 0.005) / 10.0))


def lfo_rate(hz):
    return max(0.0, min(1.0, math.log2(max(hz, 0.02) / 0.02) / 11.0))


def sh_rate(hz):
    return max(0.0, min(1.0, math.log2(max(hz, 0.1) / 0.1) / 9.0))


def slew(s):
    return max(0.0, min(1.0, math.log2(max(s, 0.001) / 0.001) / 11.0))


def bip(x):             # bipolarer Regler -1..1 -> 0..1
    return max(0.0, min(1.0, (x + 1) / 2))


def ring_ratio(r):
    return max(0.0, min(1.0, math.log2(r / 0.25) / 5.0))


def div(n):             # Clock-Teiler 1..16
    return (n - 1 + 0.5) / 16


def M(t, a=None, b=None, k1=0.5, k2=0.5, k3=0.5):
    return (t, a, b, k1, k2, k3)


def params(mods, out=None, rel=0.3, level=0.8, **fx):
    """Patch -> Parameter-Wörterbuch für gen_presets (Namen wie in eng_mod.c)."""
    p = {}
    for i in range(8):
        t, a, b, k1, k2, k3 = mods[i] if i < len(mods) else ('off', None, None, 0.5, 0.5, 0.5)
        n = i + 1
        p[f'm{n}_type'] = TYPES.index(t)
        p[f'm{n}_a'] = SRC[a]
        p[f'm{n}_b'] = SRC[b]
        p[f'm{n}_k1'] = round(k1, 3)
        p[f'm{n}_k2'] = round(k2, 3)
        p[f'm{n}_k3'] = round(k3, 3)
    p['mod_out'] = out if out else len(mods)
    p['mod_rel'] = rel
    p['mod_level'] = level
    p.update(fx)
    return p


# ---------------------------------------------------------------- handgemachte Patches (Plätze 1-16)
def curated():
    return [
        ('Modular Init', params([M('vco', k1=WAVE['saw'], k2=semi(0), k3=0),
                                 M('lpf', 'm1', 'm4', cut(900), 0.25, bip(0.4)),
                                 M('vca', 'm2', 'm4', 0.8, 1.0, 0),
                                 M('adsr', k1=att(0.002), k2=dec(0.4), k3=0.6)], out=3, rel=0.3)),
        ('Classic Sub', params([M('vco', k1=WAVE['saw'], k2=semi(0), k3=0),
                                M('vco', k1=WAVE['square'], k2=semi(-12), k3=0),
                                M('mix', 'm1', 'm2', 0.4, 0.45, 0.5),
                                M('lpf', 'm3', 'm5', cut(400), 0.45, bip(0.55)),
                                M('adsr', k1=att(0.002), k2=dec(0.25), k3=0.4),
                                M('vca', 'm4', 'm5', 0.8, 1.0, 0)], out=6, rel=0.15, rev_mix=0)),
        ('West Coast Fold', params([M('vco', k1=WAVE['sine'], k2=semi(0), k3=0),
                                    M('adsr', k1=att(0.003), k2=dec(0.6), k3=0.2),
                                    M('fold', 'm1', 'm2', 0.55, 0.55, 1.0),
                                    M('lpf', 'm3', 'm2', cut(1500), 0.1, bip(0.5)),
                                    M('vca', 'm4', 'm2', 0.9, 1.0, 0)], out=5, rel=0.5, dly_mix=0.2, rev_mix=0.2)),
        ('Karplus Pluck', params([M('comb', None, None, semi(0), 0.985, 0.6)], out=1, rel=2.5, level=0.9,
                                 rev_mix=0.2, dly_mix=0.15)),
        ('Random Melody', params([M('sh', None, 'clock', 0.5, 0.0, 0),
                                  M('quant', 'm1', None, SCALE['mpenta'], 0.5, 0),
                                  M('vco', 'm2', None, WAVE['saw'], semi(0), 0.5),
                                  M('adsr', 'clock', None, att(0.002), dec(0.15), 0.0),
                                  M('lpf', 'm3', 'm4', cut(700), 0.5, bip(0.5)),
                                  M('vca', 'm5', 'm4', 0.9, 1.0, 0)], out=6, rel=0.3, dly_mix=0.3, dly_fb=0.45, rev_mix=0.2)),
        ('Ring Bell', params([M('vco', k1=WAVE['sine'], k2=semi(0), k3=0),
                              M('ring', 'm1', None, ring_ratio(2.76), 1.0, 0),
                              M('adsr', k1=att(0.001), k2=dec(2.0), k3=0.0),
                              M('vca', 'm2', 'm3', 0.9, 1.0, 0)], out=4, rel=2.0, rev_mix=0.3)),
        ('Noise Wind', params([M('noise', k1=0.9, k2=1.0),
                               M('lfo', k1=lfo_rate(0.15), k2=LFO_SHAPE['smooth'], k3=1.0),
                               M('bpf', 'm1', 'm2', cut(900), 0.85, bip(0.4)),
                               M('vca', 'm3', 'm5', 1.0, 1.0, 0),
                               M('adsr', k1=att(0.8), k2=dec(1.0), k3=1.0)], out=4, rel=2.0, rev_mix=0.45, rev_size=0.9)),
        ('Dual Osc Strings', params([M('vco', k1=WAVE['saw'], k2=semi(0), k3=0),
                                     M('vco', k1=WAVE['saw'], k2=semi(0.25), k3=0),
                                     M('mix', 'm1', 'm2', 0.4, 0.4, 0.5),
                                     M('lpf', 'm3', 'm6', cut(2200), 0.1, bip(0.15)),
                                     M('vca', 'm4', 'm6', 0.9, 1.0, 0),
                                     M('adsr', k1=att(0.5), k2=dec(1.0), k3=0.85)], out=5, rel=1.2,
                                    chorus_mode=2, chorus_mix=0.7, rev_mix=0.35)),
        ('FM Bass', params([M('vco', k1=WAVE['sine'], k2=semi(12), k3=0),
                            M('vca', 'm1', 'm4', 1.0, 1.0, 0),
                            M('vco', 'm2', None, WAVE['sine'], semi(0), 0.55),
                            M('adsr', k1=att(0.001), k2=dec(0.18), k3=0.15),
                            M('lpf', 'm3', None, cut(3000), 0.1, 0.5),
                            M('adsr', k1=att(0.002), k2=dec(0.5), k3=0.7),
                            M('vca', 'm5', 'm6', 0.9, 1.0, 0)], out=7, rel=0.2, rev_mix=0)),
        ('Clock Arp', params([M('lfo', k1=lfo_rate(0.27), k2=LFO_SHAPE['saw'], k3=1.0),
                              M('quant', 'm1', None, SCALE['minor'], 0.5, 0),
                              M('vco', 'm2', None, WAVE['square'], semi(0), 0.5),
                              M('clkdiv', None, None, div(2), 0.4, 0),
                              M('adsr', 'm4', None, att(0.002), dec(0.2), 0.0),
                              M('lpf', 'm3', 'm5', cut(600), 0.45, bip(0.45)),
                              M('vca', 'm6', 'm5', 0.9, 1.0, 0)], out=7, rel=0.4, dly_mix=0.3, dly_fb=0.5)),
        ('Drone Fifths', params([M('vco', k1=WAVE['saw'], k2=semi(0), k3=0),
                                 M('vco', k1=WAVE['saw'], k2=semi(7), k3=0),
                                 M('mix', 'm1', 'm2', 0.4, 0.35, 0.5),
                                 M('lfo', k1=lfo_rate(0.07), k2=LFO_SHAPE['sine'], k3=1.0),
                                 M('lpf', 'm3', 'm4', cut(600), 0.55, bip(0.25))], out=5, rel=4.0,
                                rev_mix=0.5, rev_size=0.92, chorus_mode=1, chorus_mix=0.6)),
        ('Comb Resonator', params([M('noise', k1=1.0, k2=1.0),
                                   M('adsr', k1=att(0.001), k2=dec(0.05), k3=0.0),
                                   M('vca', 'm1', 'm2', 0.6, 1.0, 0),
                                   M('comb', 'm3', None, semi(0), 0.97, 0.75)], out=4, rel=1.5, rev_mix=0.25)),
        ('Vibrato Lead', params([M('lfo', k1=lfo_rate(5.5), k2=LFO_SHAPE['sine'], k3=0.03),
                                 M('vco', 'm1', None, WAVE['square'], semi(0), 0.5),
                                 M('lpf', 'm2', 'm4', cut(1800), 0.3, bip(0.3)),
                                 M('adsr', k1=att(0.01), k2=dec(0.8), k3=0.8),
                                 M('vca', 'm3', 'm4', 0.85, 1.0, 0)], out=5, rel=0.3, dly_mix=0.25, rev_mix=0.2)),
        ('S&H Filter', params([M('vco', k1=WAVE['saw'], k2=semi(0), k3=0),
                               M('sh', None, 'clock', 0.5, 0.15, 0),
                               M('lpf', 'm1', 'm2', cut(800), 0.7, bip(0.5)),
                               M('adsr', k1=att(0.005), k2=dec(0.5), k3=0.8),
                               M('vca', 'm3', 'm4', 0.85, 1.0, 0)], out=5, rel=0.3, dly_mix=0.25, dly_fb=0.5)),
        ('Folded Pluck', params([M('comb', None, None, semi(0), 0.97, 0.8),
                                 M('fold', 'm1', None, 0.45, 0.5, 0.6),
                                 M('hpf', 'm2', None, cut(120), 0.1, 0.5)], out=3, rel=1.5, dly_mix=0.25, rev_mix=0.2)),
        ('Velocity Wah', params([M('vco', k1=WAVE['saw'], k2=semi(0), k3=0),
                                 M('adsr', None, 'vel', att(0.003), dec(0.35), 0.1),
                                 M('bpf', 'm1', 'm2', cut(400), 0.8, bip(0.7)),
                                 M('adsr', k1=att(0.002), k2=dec(0.6), k3=0.7),
                                 M('vca', 'm3', 'm4', 1.0, 1.0, 0)], out=5, rel=0.25)),
    ]


# ---------------------------------------------------------------- Generator für die Plätze 17-128
def make_bank(u, lg, ch, R):
    """Liefert Liste (Gewicht, Namen, Erzeuger) wie die anderen Bänke in gen_presets.py."""

    def env(a=(0.001, 0.01), d=(0.1, 0.8), s=(0.0, 0.7)):
        return M('adsr', k1=att(lg(*a)), k2=dec(lg(*d)), k3=u(*s))

    def osc(w=None, st=0):
        return M('vco', k1=WAVE[w or ch('saw', 'saw', 'square', 'tri')], k2=semi(st), k3=0)

    def fxs(style):
        if style == 'bass':
            return dict(rev_mix=0, dly_mix=0, drive=ch(0, 0, 0.15, 0.3))
        if style == 'lead':
            return dict(dly_mix=u(0.15, 0.35), dly_fb=u(0.3, 0.5), dly_time=ch(0.25, 0.33, 0.375), rev_mix=u(0.1, 0.25))
        if style == 'pad':
            return dict(chorus_mode=ch(1, 2, 3), chorus_mix=u(0.5, 0.8), rev_mix=u(0.3, 0.5), rev_size=u(0.8, 0.95),
                        dly_mix=u(0.1, 0.25))
        if style == 'space':
            return dict(dly_mix=u(0.3, 0.5), dly_fb=u(0.5, 0.7), dly_time=ch(0.375, 0.5), rev_mix=u(0.4, 0.6), rev_size=0.92)
        return dict(rev_mix=u(0.1, 0.3), dly_mix=ch(0, 0.15, 0.25))

    def bass():
        sub = R.random() < 0.6
        mods = [osc(), osc(ch('square', 'sine', 'saw'), -12) if sub else M('noise', k1=0.5, k2=0.0),
                M('mix', 'm1', 'm2', u(0.35, 0.5), u(0.3, 0.5) if sub else 0, 0.5),
                M('lpf', 'm3', 'm5', cut(lg(150, 900)), u(0.2, 0.75), bip(u(0.3, 0.7))),
                env((0.001, 0.005), (0.08, 0.5), (0.0, 0.5)),
                M('vca', 'm4', 'm5', 0.85, 1.0, 0)]
        if R.random() < 0.3:
            mods[3] = M('lpf', 'm7', 'm5', mods[3][3], mods[3][4], mods[3][5])
            mods.append(M('fold', 'm3', None, u(0.2, 0.5), 0.5, u(0.3, 0.7)))
            mods[5] = M('vca', 'm4', 'm5', 0.85, 1.0, 0)
        return params(mods, out=6, rel=lg(0.05, 0.3), **fxs('bass'))

    def fm_bass():
        r = ch(1, 2, 3, 0.5)
        return params([M('vco', k1=WAVE['sine'], k2=semi(12 * math.log2(r)), k3=0),
                       M('vca', 'm1', 'm4', 1.0, 1.0, 0),
                       M('vco', 'm2', None, WAVE[ch('sine', 'tri')], semi(0), u(0.3, 0.75)),
                       env((0.001, 0.003), (0.08, 0.4), (0.0, 0.3)),
                       env((0.001, 0.004), (0.2, 0.8), (0.4, 0.8)),
                       M('vca', 'm3', 'm5', 0.9, 1.0, 0)], out=6, rel=lg(0.05, 0.3), **fxs('bass'))

    def lead():
        mods = [M('lfo', k1=lfo_rate(u(4.5, 6.5)), k2=LFO_SHAPE['sine'], k3=u(0, 0.04)),
                M('vco', 'm1', None, WAVE[ch('saw', 'square')], semi(0), 0.5),
                M('vco', 'm1', None, WAVE[ch('saw', 'square', 'tri')], semi(ch(0, 0.25, 7, 12, -12)), 0.5),
                M('mix', 'm2', 'm3', 0.4, u(0.2, 0.4), 0.5),
                M('lpf', 'm4', 'm6', cut(lg(800, 3500)), u(0.1, 0.6), bip(u(0.1, 0.5))),
                env((0.002, 0.03), (0.3, 1.5), (0.5, 0.9)),
                M('vca', 'm5', 'm6', 0.85, 1.0, 0)]
        return params(mods, out=7, rel=lg(0.1, 0.6), **fxs('lead'))

    def fold_lead():
        return params([M('vco', k1=WAVE[ch('sine', 'tri')], k2=semi(0), k3=0),
                       env((0.002, 0.05), (0.3, 1.5), (0.3, 0.8)),
                       M('fold', 'm1', 'm2', u(0.3, 0.8), u(0.4, 0.7), u(0.6, 1.0)),
                       M('lpf', 'm3', None, cut(lg(2000, 8000)), u(0.0, 0.3), 0.5),
                       M('vca', 'm4', 'm2', 0.9, 1.0, 0)], out=5, rel=lg(0.1, 0.8), **fxs('lead'))

    def pad():
        mods = [osc(ch('saw', 'saw', 'square', 'tri')),
                osc(ch('saw', 'tri', 'square'), ch(0.25, 0.5, 7, 12, -12)),
                M('mix', 'm1', 'm2', 0.4, 0.4, 0.5),
                M('lfo', k1=lfo_rate(lg(0.05, 0.6)), k2=ch(LFO_SHAPE['sine'], LFO_SHAPE['tri'], LFO_SHAPE['smooth']), k3=u(0.3, 1.0)),
                M('lpf', 'm3', 'm4', cut(lg(500, 3000)), u(0.1, 0.5), bip(u(0.1, 0.35))),
                env((0.3, 2.5), (0.8, 3.0), (0.6, 1.0)),
                M('vca', 'm5', 'm6', 0.85, 1.0, 0)]
        return params(mods, out=7, rel=lg(0.8, 4.0), **fxs('pad'))

    def pluck():
        if R.random() < 0.5:
            return params([M('comb', None, None, semi(ch(0, 0, 12)), u(0.95, 0.993), u(0.3, 0.9))]
                          + ([M('fold', 'm1', None, u(0.2, 0.6), 0.5, u(0.3, 0.7))] if R.random() < 0.3 else []),
                          rel=lg(0.8, 3.0), level=0.9, **fxs('lead'))
        return params([osc(ch('saw', 'square', 'tri')),
                       env((0.001, 0.003), (0.1, 0.6), (0.0, 0.0)),
                       M('lpf', 'm1', 'm2', cut(lg(200, 900)), u(0.2, 0.7), bip(u(0.4, 0.8))),
                       M('vca', 'm3', 'm2', 0.9, 1.0, 0)], out=4, rel=lg(0.1, 0.6), **fxs('lead'))

    def bell():
        return params([M('vco', k1=WAVE['sine'], k2=semi(ch(0, 12)), k3=0),
                       M('ring', 'm1', None, ring_ratio(ch(1.41, 2.76, 3.5, 1.5, 4.2, 5.4)), u(0.6, 1.0), 0),
                       env((0.001, 0.002), (0.8, 4.0), (0.0, 0.0)),
                       M('vca', 'm2', 'm3', 0.9, 1.0, 0)], out=4, rel=lg(1.0, 4.0), **fxs('space'))

    def seq_gen():
        sc = ch('minor', 'mpenta', 'penta', 'dorian', 'major', 'whole')
        src = ch('sh', 'lfo')
        m1 = (M('sh', None, 'clock', 0.5, u(0, 0.2), 0) if src == 'sh'
              else M('lfo', k1=lfo_rate(lg(0.1, 0.6)), k2=ch(LFO_SHAPE['saw'], LFO_SHAPE['tri'], LFO_SHAPE['sine']), k3=u(0.5, 1.0)))
        return params([m1,
                       M('quant', 'm1', None, SCALE[sc], bip(ch(0, 0, 7, -5) / 12), 0),
                       M('vco', 'm2', None, WAVE[ch('saw', 'square', 'tri')], semi(0), 0.5),
                       M('clkdiv', None, None, div(ch(1, 1, 2, 3, 4)), u(0.2, 0.6), 0),
                       M('adsr', 'm4', None, att(0.002), dec(lg(0.08, 0.4)), 0.0),
                       M('lpf', 'm3', 'm5', cut(lg(300, 1200)), u(0.3, 0.7), bip(u(0.3, 0.6))),
                       M('vca', 'm6', 'm5', 0.9, 1.0, 0)], out=7, rel=0.4, **fxs('space'))

    def perc():
        kind = ch('noise', 'ring', 'comb')
        if kind == 'noise':
            return params([M('noise', k1=u(0.4, 1.0), k2=1.0),
                           env((0.001, 0.002), (0.03, 0.3), (0.0, 0.0)),
                           M(ch('bpf', 'hpf', 'lpf'), 'm1', 'm2', cut(lg(300, 6000)), u(0.2, 0.8), bip(u(0, 0.5))),
                           M('vca', 'm3', 'm2', 1.0, 1.0, 0)], out=4, rel=0.1, **fxs('room'))
        if kind == 'ring':
            return params([M('vco', k1=WAVE[ch('sine', 'tri', 'square')], k2=semi(ch(0, 12, -12)), k3=0),
                           M('ring', 'm1', None, ring_ratio(u(1.2, 6)), 1.0, 0),
                           env((0.001, 0.002), (0.05, 0.5), (0.0, 0.0)),
                           M('vca', 'm2', 'm3', 1.0, 1.0, 0)], out=4, rel=0.2, **fxs('room'))
        return params([M('noise', k1=1.0, k2=1.0),
                       env((0.001, 0.001), (0.01, 0.04), (0.0, 0.0)),
                       M('vca', 'm1', 'm2', 0.6, 1.0, 0),
                       M('comb', 'm3', None, semi(ch(0, 12, -12, 7)), u(0.85, 0.97), u(0.3, 0.9))], out=4, rel=lg(0.3, 1.2), **fxs('room'))

    def drone():
        return params([osc(ch('saw', 'square', 'tri')),
                       osc(ch('saw', 'tri', 'sine'), ch(7, 12, -12, 5, 0.25)),
                       M('mix', 'm1', 'm2', 0.4, 0.35, 0.5),
                       M('lfo', k1=lfo_rate(lg(0.03, 0.2)), k2=ch(LFO_SHAPE['sine'], LFO_SHAPE['smooth']), k3=1.0),
                       M(ch('lpf', 'bpf'), 'm3', 'm4', cut(lg(200, 1200)), u(0.3, 0.8), bip(u(0.15, 0.4))),
                       M('noise', k1=u(0.2, 0.6), k2=u(0, 0.3)),
                       M('mix', 'm5', 'm6', 0.5, 0.3, 0.5)], out=7, rel=lg(3, 8), **fxs('space'))

    def exp():
        # Zufällige, aber lauffähige Verkabelung: Quelle, Bearbeitung, Modulation, Hüllkurve, VCA
        srcs = [ch(M('vco', ch('m3', 'm4', None), None, u(0, 1), semi(ch(0, 0, 7, 12, -12)), u(0, 0.8)),
                   M('comb', None, None, semi(ch(0, 12)), u(0.9, 0.99), u(0.2, 1)),
                   M('noise', k1=u(0, 1), k2=1.0))]
        mods = srcs + [M(ch('fold', 'ring', 'bpf', 'lpf', 'hpf'), 'm1', ch('m3', 'm4', None), u(0, 1), u(0.3, 0.9), u(0, 1)),
                       M(ch('lfo', 'sh', 'slew'), ch(None, 'rand', 'm1'), ch(None, 'clock'), u(0, 1), u(0, 1), u(0.3, 1)),
                       M('lfo', k1=lfo_rate(lg(0.05, 20)), k2=u(0, 1), k3=u(0.2, 1)),
                       env((0.001, 0.5), (0.05, 2.0), (0.0, 0.8)),
                       M('vca', 'm2', 'm5', 0.8, 1.0, 0)]
        return params(mods, out=6, rel=lg(0.2, 3), drive=ch(0, 0.2), **fxs(ch('space', 'room', 'lead')))

    return [
        (14, ['Mod Bass', 'Sub Patch', 'Patch Bass', 'Cable Bass', 'Low Patch', 'Filter Bass', 'Warm Patch Bass', 'Fold Bass'], bass),
        (8, ['FM Patch Bass', 'Ratio Bass', 'Sine Mod Bass', 'Bell Bass'], fm_bass),
        (12, ['Mod Lead', 'Patch Lead', 'Dual Lead', 'Sync-ish Lead', 'Octave Patch', 'Fifth Patch Lead'], lead),
        (8, ['Fold Lead', 'West Lead', 'Buchla-ish Tone', 'Wave Fold'], fold_lead),
        (14, ['Mod Pad', 'Patch Pad', 'Slow Patch', 'Cable Strings', 'LFO Pad', 'Drift Patch', 'Wide Patch'], pad),
        (12, ['Patch Pluck', 'String Patch', 'Karplus Harp', 'Comb Pluck', 'Pluck Fold'], pluck),
        (8, ['Ring Bell', 'Patch Bell', 'Metal Bell', 'Ring Chime'], bell),
        (12, ['Random Seq', 'Clock Melody', 'Quantized Walk', 'S&H Melody', 'Patch Arp', 'Generative Patch'], seq_gen),
        (8, ['Noise Hit', 'Ring Perc', 'Comb Hit', 'Patch Perc', 'Metal Hit'], perc),
        (6, ['Patch Drone', 'Cable Drone', 'Fifth Drone', 'Low Patch Drone'], drone),
        (10, ['Exp Patch', 'Exp Cables', 'Exp Feedback', 'Exp Chaos', 'Exp Fold Noise', 'Exp Ring Mess'], exp),
    ]
