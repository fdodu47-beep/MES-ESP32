#!/usr/bin/env python3
"""Erzeugt main/font_data.c aus DejaVu Sans (4 Bit Graustufen, proportional).

DejaVu-Schriften: Bitstream-Vera-Lizenz (frei verwendbar).
Aufruf: python3 tools/gen_font.py
"""
from PIL import Image, ImageDraw, ImageFont
import os

FONTS = [  # (C-Name, Datei, Pixelgröße)
    ("font_small", "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed.ttf", 14),
    ("font_bold",  "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf", 17),
    ("font_big",   "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf", 28),
    ("font_huge",  "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf", 44),
]
CHARS = [chr(c) for c in range(32, 127)] + list("ÄÖÜäöüß°→↔±·…–")

out = ['/* Automatisch erzeugt von tools/gen_font.py - nicht von Hand ändern.',
       ' * Schrift: DejaVu Sans Condensed (Bitstream Vera License). */',
       '#include "gfx.h"', '']
for name, path, size in FONTS:
    f = ImageFont.truetype(path, size)
    ascent, descent = f.getmetrics()
    bitmap = bytearray()
    glyphs = []
    for ch in CHARS:
        bbox = f.getbbox(ch)
        adv = round(f.getlength(ch))
        if bbox[2] <= bbox[0] or bbox[3] <= bbox[1]:
            glyphs.append((ord(ch), 0, 0, 0, 0, adv, len(bitmap)))
            continue
        w, h = bbox[2] - bbox[0], bbox[3] - bbox[1]
        img = Image.new("L", (w, h), 0)
        ImageDraw.Draw(img).text((-bbox[0], -bbox[1]), ch, font=f, fill=255)
        px = list(img.getdata())
        off = len(bitmap)
        nib = [p >> 4 for p in px]
        if len(nib) % 2: nib.append(0)
        for i in range(0, len(nib), 2):
            bitmap.append((nib[i] << 4) | nib[i + 1])
        glyphs.append((ord(ch), w, h, bbox[0], bbox[1], adv, off))
    out.append(f'static const uint8_t {name}_bits[{len(bitmap)}] = {{')
    for i in range(0, len(bitmap), 24):
        out.append('    ' + ','.join(str(b) for b in bitmap[i:i + 24]) + ',')
    out.append('};')
    out.append(f'static const gfx_glyph_t {name}_glyphs[{len(glyphs)}] = {{')
    for g in glyphs:
        out.append('    {%d,%d,%d,%d,%d,%d,%d},' % g)
    out.append('};')
    out.append(f'const gfx_font_t {name} = {{ {name}_glyphs, {len(glyphs)}, {name}_bits, {ascent + descent}, {ascent} }};')
    out.append('')
dst = os.path.join(os.path.dirname(__file__), '..', 'main', 'font_data.c')
open(dst, 'w').write('\n'.join(out))
print('geschrieben:', os.path.normpath(dst))
