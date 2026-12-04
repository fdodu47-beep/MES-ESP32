#!/usr/bin/env python3
"""
Lautheitsausgleich der Werksklänge: liest die Messwerte von test/presets_check
(Spitze, RMS je Preset) und setzt in main/presets_factory.c je Preset einen
P_VOLUME-Wert, sodass alle Klänge ähnlich laut sind (Ziel: Spitze ca. 0,55,
RMS höchstens -16 dBFS). Die Lautstärke wirkt quadratisch (vol²).
Aufruf: ./presets_check > messung.txt && python3 tools/normalize_presets.py messung.txt
"""
import math, re, sys

ENG = {'Poly VA': 'ENG_VA', 'Mono 3-OSC': 'ENG_MONO', 'Acid Bass': 'ENG_ACID', 'Poly DCO': 'ENG_DCO', 'FM 4-OP': 'ENG_FM',
       'Drums': 'ENG_DRUM', 'String Machine': 'ENG_STR', 'Wavetable': 'ENG_WT', 'Macro Osc': 'ENG_MACRO',
       'Saiten & Mallets': 'ENG_PLUCK', 'Orgel': 'ENG_ORGAN', 'Chiptune': 'ENG_CHIP', 'Ambient': 'ENG_AMB', 'Modular': 'ENG_MOD'}
meas = {}
for l in open(sys.argv[1], encoding='utf-8'):
    m = re.match(r'(.{16}) +(\d+) (.{18}) Spitze ([\d.]+)  RMS +([-\d.]+)', l)
    if m:
        meas[(ENG[m.group(1).strip()], m.group(3).strip())] = (float(m.group(4)), float(m.group(5)))


def fix(mo):
    name, eng, body = mo.group(1), mo.group(2), mo.group(3)
    if (eng, name) not in meas:
        return mo.group(0)
    pk, rms = meas[(eng, name)]
    vm = re.search(r'\{P_VOLUME, ([\d.]+)f?\}', body)
    vol = float(vm.group(1)) if vm else 0.7
    g = min(0.55 / max(pk, 1e-3), 10 ** ((-16.0 - rms) / 20.0))
    nv = max(0.2, min(1.0, vol * math.sqrt(g)))
    nvs = f'{nv:.2f}f'
    if vm:
        body = body[:vm.start()] + '{P_VOLUME, ' + nvs + '}' + body[vm.end():]
    else:
        body = body[:-3] + '{P_VOLUME, ' + nvs + '}, END'
    return f'{{"{name}", {eng}, {{{body}}}'

for path in ('main/presets_factory.c', 'main/presets_factory_more.inc'):
    src = open(path, encoding='utf-8').read()
    out = re.sub(r'\{"([^"]+)", (ENG_\w+), \{(.*?END)\}', fix, src, flags=re.S)
    open(path, 'w', encoding='utf-8').write(out)
print('Lautstärken angepasst:', len(meas))
