#!/usr/bin/env python3
"""
Erzeugt die Werks-Patterns jeder Engine (main/seq_factory_more.inc): 128 je
Engine. Die handgeschriebenen Beispiele aus seq_factory.c belegen die ersten
Plätze ihrer Engine-Bank, der Rest kommt von hier.

Jedes Pattern bekommt einen passenden Werksklang derselben Engine: Basslinien
einen Bass, Arpeggios einen Pluck, Akkorde ein Pad oder Keys usw. Dafür liest
das Skript die Namen der Werksklänge aus presets_factory.c und
presets_factory_more.inc.

Schreibweise der Schritte wie in seq_factory.c: Zeilen (0 = Grundton) durch
Komma getrennt, 'a' = Accent, 't' = Tie, "-" = Pause.

Aufruf (im Projektordner): python3 tools/gen_patterns.py
"""
import os, random, re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'main', 'seq_factory_more.inc')
PER_BANK = 128
ENG = ['ENG_VA', 'ENG_MONO', 'ENG_ACID', 'ENG_DCO', 'ENG_FM', 'ENG_DRUM', 'ENG_STR', 'ENG_WT', 'ENG_MACRO',
       'ENG_PLUCK', 'ENG_ORGAN', 'ENG_CHIP', 'ENG_AMB', 'ENG_MOD']
R = random.Random(20261204)
R2 = random.Random(20261205)   # nur für Velocity/Wahrscheinlichkeit/Ratchet und 32-Schritt-Varianten (ändert R nicht)


def ch(*xs):
    return R.choice(xs)


# ---------------------------------------------------------------- Werksklänge und vorhandene Patterns
def preset_names():
    """Namen je Engine in der Reihenfolge der Bank (Platz 0..127)."""
    src = open(os.path.join(ROOT, 'main', 'presets_factory.c'), encoding='utf-8').read()
    src = src.split('#include "presets_factory_more.inc"')[0]
    inc = open(os.path.join(ROOT, 'main', 'presets_factory_more.inc'), encoding='utf-8').read()
    names = {e: [] for e in range(len(ENG))}
    for part in (src, inc):
        for n, e in re.findall(r'\{"([^"]+)", (ENG_\w+), \{', part):
            names[ENG.index(e)].append(n)
    return names


def hand_patterns():
    """Anzahl und Namen der handgeschriebenen Patterns je Engine (aus seq_factory.c)."""
    src = open(os.path.join(ROOT, 'main', 'seq_factory.c'), encoding='utf-8').read()
    src = src.split('#include "seq_factory_more.inc"')[0]
    out = {e: [] for e in range(len(ENG))}
    for n, e in re.findall(r'\{ "([^"]+)", [^{]*?PRESET_INDEX\((ENG_\w+),', src):
        out[ENG.index(e)].append(n)
    return out


PRESETS = preset_names()


def pick(e, *keys, exp=False):
    """Platz eines passenden Werksklangs: Name enthält eines der Stichwörter."""
    names = PRESETS[e]
    cand = [i for i, n in enumerate(names)
            if any(k.lower() in n.lower() for k in keys) and (exp or not n.startswith('Exp '))]
    if not cand:
        cand = [i for i, n in enumerate(names) if not n.startswith('Exp ')][:16]
    return R.choice(cand)


# ---------------------------------------------------------------- Musik-Bausteine
SCALES = {'moll': [0, 2, 3, 5, 7, 8, 10], 'dur': [0, 2, 4, 5, 7, 9, 11], 'dorisch': [0, 2, 3, 5, 7, 9, 10],
          'phryg': [0, 1, 3, 5, 7, 8, 10], 'penta': [0, 3, 5, 7, 10], 'durpenta': [0, 2, 4, 7, 9]}
# Akkordfolgen als Stufen (0-basiert) einer Tonleiter
PROGS = {'moll': [[0, 5, 2, 6], [0, 3, 4, 0], [0, 6, 5, 6], [0, 3, 6, 2], [0, 5, 3, 4]],
         'dur': [[0, 4, 5, 3], [0, 5, 3, 4], [0, 3, 0, 4], [1, 4, 0, 0], [0, 2, 3, 4]],
         'dorisch': [[0, 3, 0, 3], [0, 6, 3, 0]]}


def deg(scale, d, octave=0):
    s = SCALES[scale]
    return s[d % len(s)] + 12 * (d // len(s) + octave)


def chord(scale, d, kind='7', top=24):
    """Akkord als Zeilen (Terzschichtung auf Stufe d), innerhalb 0..top."""
    n = {'3': 3, '7': 4, '9': 5, 'sus': 3, '5': 2}[kind]
    if kind == 'sus':
        rows = [deg(scale, d), deg(scale, d + 3), deg(scale, d + 4)]
    elif kind == '5':
        rows = [deg(scale, d), deg(scale, d + 4)]
    else:
        rows = [deg(scale, d + 2 * i) for i in range(n)]
    while max(rows) > top:
        rows = [r - 12 if r == max(rows) else r for r in rows]
    rows = sorted(set(r for r in rows if 0 <= r <= 24))
    return rows


def step(rows=None, a=False, t=False):
    if not rows:
        return '-'
    return ','.join(str(r) for r in rows) + ('a' if a else '') + ('t' if t else '')


RHYTHMS = {  # 16 Schritte, x = Anschlag
    'four':    'x---x---x---x---', 'off':     '--x---x---x---x-', 'eighth':  'x-x-x-x-x-x-x-x-',
    'sixteen': 'xxxxxxxxxxxxxxxx', 'gallop':  'x-xxx-xxx-xxx-xx', 'synco':   'x--x--x---x--x--',
    'synco2':  'x-x--x-x--x-x---', 'funk':    'x--xx-x--x-xx-x-', 'tresillo': 'x--x--x-x--x--x-',
    'sparse':  'x-------x-------', 'push':    '--x--x----x--x--', 'house':   '-x-x-x-x-x-x-x-x',
}


# ---------------------------------------------------------------- Pattern-Arten
def p_bass(e, style=""):
    sc = ch('moll', 'moll', 'dorisch', 'phryg')
    rh = RHYTHMS[ch('eighth', 'synco', 'gallop', 'funk', 'synco2', 'sixteen', 'tresillo', 'off')]
    roots = [deg(sc, d) for d in ch([0, 0, 5, 3], [0, 0, 0, 6], [0, 3, 4, 0], [0, 5, 6, 4], [0, 0, 2, 0])]
    steps = []
    for i, c in enumerate(rh):
        r = roots[i // 4]
        if c == 'x':
            note = r + ch(0, 0, 0, 12, 0, 7) if style != 'sub' else r
            steps.append(step([note], a=(i % 4 == 0 and R.random() < 0.6), t=(style == 'acid' and R.random() < 0.18)))
        else:
            steps.append('-')
    return steps, ch(36, 33, 35, 38, 31, 40), ch(0.4, 0.5, 0.6, 0.75)


def p_acid(e):
    sc = ch('moll', 'phryg', 'dorisch', 'penta')
    steps = []
    for i in range(16):
        if R.random() < 0.18:
            steps.append('-')
            continue
        d = ch(0, 0, 0, 0, 1, 2, 3, 4, 5, 6) if sc != 'penta' else ch(0, 0, 0, 1, 2, 3, 4)
        note = deg(sc, d, octave=ch(0, 0, 0, 1))
        steps.append(step([min(note, 24)], a=R.random() < 0.3, t=R.random() < 0.22))
    return steps, ch(33, 36, 36, 38, 31, 41), ch(0.45, 0.5, 0.55, 0.6)


def p_arp(e):
    sc = ch('moll', 'dur', 'dorisch')
    prog = ch(*PROGS.get(sc, PROGS['moll']))
    shape = ch('up', 'down', 'updown', 'random', 'pedal')
    steps = []
    for i in range(16):
        c = chord(sc, prog[i // 4], ch('7', '3', '9'), top=24)
        if shape == 'up':
            n = c[i % len(c)]
        elif shape == 'down':
            n = c[::-1][i % len(c)]
        elif shape == 'updown':
            seq = c + c[-2:0:-1]
            n = seq[i % len(seq)]
        elif shape == 'pedal':
            n = c[0] if i % 2 == 0 else c[1 + (i // 2) % (len(c) - 1)]
        else:
            n = R.choice(c)
        steps.append(step([n], a=(i % 4 == 0)))
    return steps, ch(45, 48, 50, 52, 53), ch(0.3, 0.4, 0.5)


def p_chords(e, rh_name=None, kind=None, hold=False):
    sc = ch('moll', 'dur', 'dorisch')
    prog = ch(*PROGS.get(sc, PROGS['moll']))
    rh = RHYTHMS[rh_name or ch('four', 'off', 'synco', 'push', 'synco2', 'sparse')]
    steps = []
    for i in range(16):
        c = chord(sc, prog[i // 4], kind or ch('7', '9', '3', 'sus'))
        if hold:
            steps.append(step(c, a=(i % 4 == 0), t=(i % 4 != 3)))
        elif rh[i] == 'x':
            steps.append(step(c, a=(i % 8 == 0)))
        else:
            steps.append('-')
    return steps, ch(45, 48, 50, 43), (1.0 if hold else ch(0.25, 0.35, 0.5))


def p_lead(e):
    sc = ch('moll', 'dur', 'dorisch', 'penta', 'durpenta')
    d = ch(0, 2, 4)
    steps = []
    i = 0
    while i < 16:
        if R.random() < 0.15 and i % 4 != 0:
            steps.append('-')
            i += 1
            continue
        d = max(0, min(len(SCALES[sc]) * 2, d + ch(-2, -1, -1, 0, 1, 1, 2, 3)))
        n = min(deg(sc, d), 24)
        ln = ch(1, 1, 1, 2, 2, 3) if i < 14 else 1
        for k in range(ln):
            if i < 16:
                steps.append(step([n], a=(k == 0 and i % 4 == 0), t=(k < ln - 1)))
                i += 1
    return steps[:16], ch(55, 57, 60, 62), ch(0.7, 0.8, 0.9)


def p_pad(e):
    return p_chords(e, kind=ch('7', '9', 'sus', '3'), hold=True)


def p_bells(e):
    sc = ch('durpenta', 'penta', 'dur', 'moll')
    steps = []
    for i in range(16):
        if R.random() < 0.55:
            steps.append('-')
        else:
            steps.append(step([min(deg(sc, R.randrange(0, 9)), 24)], a=R.random() < 0.3))
    return steps, ch(60, 64, 67, 55), ch(0.5, 0.7, 0.9)


def p_ostinato(e):
    sc = ch('moll', 'dur', 'dorisch')
    cell = [deg(sc, d) for d in ch([0, 4, 7, 4], [0, 2, 4, 7], [0, 7, 9, 7], [0, 4, 2, 7], [7, 4, 0, 4])]
    cell = [min(c, 24) for c in cell]
    shift = ch([0, 0, 0, 0], [0, 0, -2, -1], [0, 3, 4, 0])
    steps = []
    for i in range(16):
        b = i // 4
        steps.append(step([max(0, min(24, cell[i % 4] + deg(sc, shift[b]) - deg(sc, 0)))], a=(i % 4 == 0)))
    return steps, ch(48, 52, 55), ch(0.4, 0.6, 0.8)


def p_skank(e):
    """Reggae/Ska: Akkorde auf den Offbeats."""
    return p_chords(e, rh_name='house' if R.random() < 0.5 else 'off', kind=ch('3', '7'))


def p_drone(e):
    """Ambient: lange gehaltene Töne, wenige Wechsel."""
    sc = ch('dur', 'moll', 'dorisch', 'durpenta')
    a = chord(sc, 0, ch('5', '3', 'sus'))
    b = chord(sc, ch(3, 5, 4), ch('5', '3', 'sus'))
    steps = [step(a, a=(i == 0), t=(i != 7)) for i in range(8)] + [step(b, a=(i == 0), t=(i != 7)) for i in range(8)]
    return steps, ch(36, 38, 41, 43, 45), 1.0


def p_sparse(e):
    sc = ch('durpenta', 'penta', 'dur')
    steps = ['-'] * 16
    for i in R.sample(range(16), ch(2, 3, 4)):
        steps[i] = step([min(deg(sc, R.randrange(0, 8)), 24)], t=R.random() < 0.5)
    steps[0] = step([0], a=True, t=True)
    return steps, ch(48, 50, 53, 55), 1.0


# Drum-Grooves. Zeilen bei Grundton 36: 0 BD, 1 Rim, 2 SD, 3 Clap, 5 Tom tief, 6 HH zu,
# 9 Tom mitte, 10 HH offen, 12 Tom hoch, 13 Becken, 20 Cowbell
GROOVES = {
    'Techno':    ('x---x---x---x---', '----x-------x---', '', '--x---x---x---x-', 'x-x-x-x-x-x-x-x-', ''),
    'House':     ('x---x---x---x---', '----x-------x---', '', '--x---x---x---x-', '-x-x-x-x-x-x-x-x', ''),
    'Electro':   ('x-----x---x-----', '----x-------x---', '----x-------x---', '', 'x-x-x-x-x-x-x-x-', ''),
    'Breakbeat': ('x---------x-----', '----x--x-x--x---', '', '', 'x-x-x-x-x-x-x-x-', ''),
    'Hip-Hop':   ('x------xx-x-----', '----x-------x---', '', '', 'x-x-x-x-x-x-x-x-', ''),
    'Trap':      ('x------x--x-----', '--------x-------', '--------x-------', '', 'xxxxx-x-xxxxxxxx', ''),
    'Disco':     ('x---x---x---x---', '----x-------x---', '----x-------x---', '--x---x---x---x-', 'xxxxxxxxxxxxxxxx', ''),
    'Garage':    ('x-----x---x-----', '----x-------x---', '', '', 'x-xxx-x-x-xxx-x-', ''),
    'Dub':       ('x-------x-------', '--------x-------', '', '', '--x---x---x---x-', 'rim'),
    'Minimal':   ('x---x---x---x---', '', '----x-------x---', '', '--x---x---x---x-', 'rim'),
    'Rock':      ('x-x-----x-x-----', '----x-------x---', '', '', 'x-x-x-x-x-x-x-x-', ''),
    'Funk':      ('x--x--x---x-----', '----x--x-x--x--x', '', '', 'xxxxxxxxxxxxxxxx', ''),
    'Latin':     ('x--x--x-x--x--x-', '', '', '', 'x-x-x-x-x-x-x-x-', 'perc'),
    'Half-Time': ('x---------x-----', '--------x-------', '', '', 'x-x-x-x-x-x-x-x-', ''),
    'Shuffle':   ('x--x--x--x--x--x', '---x-----x------', '', '', 'x-xx-xx-xx-xx-xx', ''),
    'Ambient':   ('x-------------x-', '', '', '', '--x-----x-----x-', 'perc'),
}


def p_drums(e, genre):
    bd, sd, cp, oh, hh, extra = GROOVES[genre]
    steps = []
    for i in range(16):
        rows, acc = [], False
        if bd and bd[i] == 'x':
            rows.append(0); acc = acc or i % 4 == 0
        if sd and sd[i] == 'x':
            rows.append(2); acc = True
        if cp and cp[i] == 'x':
            rows.append(3)
        if oh and oh[i] == 'x':
            rows.append(10)
        elif hh and hh[i] == 'x' and R.random() > 0.08:
            rows.append(6)
        if extra == 'rim' and i in (3, 11) and R.random() < 0.7:
            rows.append(1)
        if extra == 'perc' and R.random() < 0.25:
            rows.append(ch(5, 9, 12, 20, 1))
        if i == 15 and R.random() < 0.35:
            rows.append(ch(9, 12, 5))
        if i == 0 and R.random() < 0.25:
            rows.append(13)
        steps.append(step(sorted(set(rows)), a=acc))
    bpm = {'Techno': (126, 138), 'House': (120, 126), 'Electro': (110, 128), 'Breakbeat': (128, 140), 'Hip-Hop': (84, 96),
           'Trap': (70, 80), 'Disco': (112, 122), 'Garage': (128, 134), 'Dub': (70, 84), 'Minimal': (120, 126),
           'Rock': (100, 128), 'Funk': (96, 110), 'Latin': (96, 118), 'Half-Time': (80, 88), 'Shuffle': (100, 120),
           'Ambient': (70, 90)}[genre]
    swing = {'Hip-Hop': 0.18, 'Garage': 0.16, 'Shuffle': 0.3, 'Funk': 0.1, 'House': 0.08, 'Dub': 0.12}.get(genre, 0.0)
    return steps, 36, 0.5, R.uniform(*bpm), swing


def humanize_drums(steps, genre):
    """Ab 0.11: Hi-Hat-Dynamik, Ghost-Notes mit Wahrscheinlichkeit, Ratchets (Trap-Hats, Wirbel)."""
    out = []
    for i, st in enumerate(steps):
        if st == '-':
            # Ghost-Snare: leise und nur manchmal
            if genre not in ('Ambient', 'Dub', 'Minimal') and i % 2 == 1 and R2.random() < 0.12:
                st = f'2v{R2.randrange(36, 52)}p{R2.choice((35, 50, 60))}'
            out.append(st)
            continue
        rows = [int(x) for x in re.findall(r'\d+', st.split('a')[0].split('t')[0])]
        hat_only = rows and all(r in (6, 10) for r in rows)
        if hat_only:
            st += f'v{(100 if i % 4 == 0 else 78 if i % 2 == 0 else 58) + R2.randrange(-6, 7)}'
            if genre == 'Trap' and R2.random() < 0.3:
                st += f'r{R2.choice((2, 3, 3, 4))}'
            elif genre in ('Techno', 'House', 'Garage', 'Breakbeat') and i % 2 == 1 and R2.random() < 0.18:
                st += 'p70'
            elif R2.random() < 0.05:
                st += 'r2'
        out.append(st)
    return out


def variant32(steps, drums=False):
    """Zweiter Takt als Variation: Frage-Antwort bzw. Fill am Ende."""
    b = list(steps)
    if drums:
        b[12:16] = ['2v70', '2v80r2', '2v96r3', '0,2,13a']
    else:
        src = [x for x in steps[4:8]]
        b[12:16] = src
        if b[0] != '-' and 'a' not in b[0]:
            b[0] += 'a'
    return list(steps) + b


# ---------------------------------------------------------------- Zusammenstellung je Engine
def bank_plan(e):
    """Liste (Gewicht, Name, Funktion, Stichwörter für den Klang, Tempo-Bereich, Swing)."""
    B = lambda s='': (lambda: p_bass(e, s))
    if e == 5:
        return [(8, g, (lambda g=g: p_drums(e, g)), (g.split('-')[0], 'Kit'), None, None) for g in GROOVES]
    if e == 2:
        return [(30, 'Acid', lambda: p_acid(e), ('Acid', 'Line', 'Squelch', 'Night', 'Rave', 'Chicago', 'Bubble', 'Classic'), (120, 140), 0.06),
                (6, 'Dark Acid', lambda: p_acid(e), ('Dark', 'Deep', 'Low', 'Murky', 'Underground', 'Cave'), (118, 132), 0.04),
                (6, 'Soft Acid', lambda: p_acid(e), ('Soft', 'Mellow', 'Smooth', 'Warm', 'Round', 'Velvet'), (110, 124), 0.08),
                (4, 'Hard Acid', lambda: p_acid(e), ('Scream', 'Distort', 'Fire', 'Harsh', 'Burn', 'Rage', 'Fuzz'), (130, 145), 0.0),
                (4, 'Exp Acid', lambda: p_acid(e), ('Exp ',), (100, 140), 0.1)]
    if e == 12:
        return [(10, 'Drone', lambda: p_drone(e), ('Drone', 'Abyss', 'Monolith', 'Hum', 'Earth', 'Cave', 'Dark'), (50, 72), 0.0),
                (10, 'Pad', lambda: p_pad(e), ('Pad', 'Cloud', 'Haze', 'Field', 'Air', 'Mist', 'Calm', 'Floating', 'Horizon'), (56, 80), 0.0),
                (10, 'Generative', lambda: p_sparse(e), ('Gen', 'Garden', 'Generator', 'Sky', 'Walk', 'Light', 'Dream', 'Wanderer'), (56, 80), 0.0),
                (6, 'Bells', lambda: p_bells(e), ('Bell', 'Rain', 'Drops', 'Chime', 'Music Box', 'Sparkle'), (60, 90), 0.0),
                (4, 'Texture', lambda: p_drone(e), ('Tape', 'Vinyl', 'Static', 'Storm', 'Resonator', 'Comb', 'Dust'), (50, 70), 0.0),
                (4, 'Exp Ambient', lambda: p_sparse(e), ('Exp ',), (50, 90), 0.0)]
    if e == 13:
        return [(18, 'Bass', lambda: p_bass(e), ('Bass', 'Low', 'Sub'), (100, 128), None),
                (16, 'Melody', lambda: p_lead(e), ('Lead', 'Fold', 'West', 'Tone'), (96, 126), None),
                (16, 'Arp', lambda: p_arp(e), ('Pluck', 'Karplus', 'Harp', 'String', 'Comb'), (100, 130), None),
                (14, 'Pad', lambda: p_pad(e), ('Pad', 'Strings', 'Drift', 'Wide', 'Slow'), (70, 100), None),
                (10, 'Bells', lambda: p_bells(e), ('Bell', 'Chime', 'Ring'), (80, 110), None),
                (12, 'Generative', lambda: p_drone(e), ('Random', 'Clock', 'Quantized', 'S&H', 'Generative', 'Arp'), (96, 128), 0.0),
                (8, 'Drone', lambda: p_drone(e), ('Drone',), (60, 80), 0.0),
                (8, 'Perc', lambda: p_ostinato(e), ('Hit', 'Perc'), (100, 128), None),
                (8, 'Exp', lambda: p_lead(e) if R.random() < 0.5 else p_arp(e), ('Exp ',), (90, 130), None)]
    plan_common = {
        'bass':  (lambda: p_bass(e), ('Bass', 'Low', 'Sub', 'Thump', 'Bounce')),
        'arp':   (lambda: p_arp(e), ('Pluck', 'Arp', 'Seq', 'Pizz', 'Ping', 'Harp', 'Mallet', 'Keys')),
        'chords': (lambda: p_chords(e), ('Stab', 'Keys', 'Piano', 'Chord', 'EP', 'Brass', 'Organ')),
        'pad':   (lambda: p_pad(e), ('Pad', 'Strings', 'Choir', 'Air', 'Ensemble', 'Swell')),
        'lead':  (lambda: p_lead(e), ('Lead', 'Solo', 'Saw', 'Sync', 'Flute', 'Whistle')),
        'bells': (lambda: p_bells(e), ('Bell', 'Chime', 'Glass', 'Crystal', 'Glock', 'Celesta', 'Tine')),
        'osti':  (lambda: p_ostinato(e), ('Pluck', 'Mallet', 'Marimba', 'Harp', 'Guitar', 'Koto', 'Keys')),
        'exp':   (lambda: p_lead(e) if R.random() < 0.5 else p_arp(e), ('Exp ',)),
    }
    weights = {
        0:  dict(bass=16, arp=18, chords=18, pad=18, lead=16, bells=6, osti=8, exp=10),
        1:  dict(bass=48, lead=40, osti=10, exp=12),
        3:  dict(bass=16, arp=18, chords=22, pad=24, lead=10, osti=8, exp=10),
        4:  dict(bass=16, arp=14, chords=26, pad=10, lead=8, bells=16, osti=8, exp=10),
        6:  dict(chords=16, pad=60, osti=20, lead=8, exp=8),
        7:  dict(bass=18, arp=20, chords=14, pad=24, lead=16, bells=6, exp=10),
        8:  dict(bass=18, arp=24, chords=20, pad=16, lead=14, osti=8, exp=10),
        9:  dict(arp=30, osti=32, bells=24, lead=14, exp=10),
        10: dict(chords=60, bass=12, lead=12, pad=24, exp=8),
        11: dict(bass=20, arp=36, lead=36, osti=8, exp=10),
    }[e]
    tempo = {0: (100, 130), 1: (96, 128), 3: (96, 124), 4: (88, 120), 6: (70, 100), 7: (96, 130), 8: (96, 128),
             9: (80, 120), 10: (90, 126), 11: (120, 150)}[e]
    names = {'bass': 'Bass', 'arp': 'Arp', 'chords': 'Chords', 'pad': 'Pad', 'lead': 'Melody', 'bells': 'Bells',
             'osti': 'Ostinato', 'exp': 'Exp'}
    if e == 10:
        names['chords'] = 'Comping'
        plan_common['chords'] = (lambda: (p_skank(e) if R.random() < 0.3 else p_chords(e)), ('Organ', 'Bars', 'Jazz', 'Gospel', 'Groove', 'Soul', 'Rock', 'Drawbar', 'Club', 'Blues'))
        plan_common['pad'] = (lambda: p_pad(e), ('Cathedral', 'Chapel', 'Pipe', 'Plenum', 'Principal', 'Hymn', 'Choral', 'Organ'))
        plan_common['bass'] = (lambda: p_bass(e), ('Bass', 'Pedal', 'Lower'))
    if e == 11:
        plan_common['bass'] = (lambda: p_bass(e), ('Bass', 'Low', 'Tri'))
        plan_common['arp'] = (lambda: p_arp(e), ('Arp', 'Cascade', 'Bells', 'Tracker'))
    return [(w, names[k], plan_common[k][0], plan_common[k][1], tempo, None) for k, w in weights.items()]


DESCR = ['Night', 'Morning', 'Pulse', 'Wide', 'River', 'Circle', 'Wave', 'Trace', 'Step', 'Shine', 'Shadow', 'Spark',
         'Drift', 'Dance', 'Echo', 'Line', 'Arc', 'Breath', 'Core', 'Room']


def main():
    hand = hand_patterns()
    lines = ['/* Automatisch erzeugt von tools/gen_patterns.py – Werks-Patterns je Engine bis Platz 128.',
             ' * Nicht von Hand ändern: Generator anpassen und neu erzeugen. */']
    total = 0
    for e in range(len(ENG)):
        plan = bank_plan(e)
        need = PER_BANK - len(hand[e])
        wsum = sum(p[0] for p in plan)
        counts = [int(need * p[0] / wsum) for p in plan]
        i = 0
        while sum(counts) < need:
            counts[i % len(counts)] += 1
            i += 1
        used = set(hand[e])
        lines.append(f'    /* ---- {ENG[e]}: {need} weitere ---- */')
        for (w, label, fn, keys, tempo, swing), n in zip(plan, counts):
            for k in range(n):
                res = fn()
                if len(res) == 5:
                    steps, base, gate, bpm, sw = res
                else:
                    steps, base, gate = res
                    bpm = R.uniform(*tempo)
                    sw = swing if swing is not None else ch(0, 0, 0.06, 0.12)
                slot = pick(e, *keys, exp=label.startswith('Exp'))
                if e == 5:
                    steps = humanize_drums(steps, label)
                long32 = len(steps) == 16 and R2.random() < (0.25 if e == 5 else 0.15 if label in ('Melody', 'Bass', 'Arp', 'Ostinato', 'Acid') else 0)
                name = f'{label} {k + 1}' if label in ('Exp', 'Exp Acid', 'Exp Ambient') else f'{label} {DESCR[k % len(DESCR)]}'
                if k >= len(DESCR):
                    name += f' {k // len(DESCR) + 1}'
                name = name[:19]
                while name in used:
                    name = name[:16] + f' {R.randrange(10, 99)}'
                used.add(name)
                if long32:
                    steps = variant32(steps, drums=(e == 5))
                st = ', '.join(f'"{s}"' for s in steps)
                lines.append(f'    {{ "{name}", {round(bpm)}, {sw:.2f}f, {gate:.2f}f, {base}, PRESET_INDEX({ENG[e]}, {slot}),')
                lines.append(f'      {{ {st} }} }},')
                total += 1
    open(OUT, 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
    print(f'{OUT}: {total} Patterns')


if __name__ == '__main__':
    main()
