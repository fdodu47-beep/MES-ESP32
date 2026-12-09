"""Build docs/doeklong-logo.svg (light and dark variant) from case/doeklong_logo.scad.
The wordmark outline comes from OpenSCAD (Liberation Sans Bold), so the SVG needs no font.
Usage: python3 tools/gen_logo.py   (needs openscad + fonts-liberation)"""
import os, re, subprocess, tempfile

ORANGE = "#F28C28"
BARS = [(18, 18, 34), (18, 36, 48), (18, 54, 56), (18, 72, 64)]   # same as doeklong_bars in the .scad

tmp = tempfile.mkdtemp()
scad, svg = os.path.join(tmp, "w.scad"), os.path.join(tmp, "w.svg")
inc = os.path.abspath("case/doeklong_logo.scad")
open(scad, "w").write(f'include <{inc}>\ntranslate([122, 27]) text("DoeKlong", size = 52, font = doeklong_font);\n')
subprocess.run(["openscad", "-o", svg, scad], check=True, capture_output=True)
d = re.search(r'<path d="(.*?)"', open(svg).read(), re.S).group(1)
d = " ".join(d.split())
xs = [float(x) for x in re.findall(r"(-?[\d.]+),", d)]
W = round(max(xs) + 1)

def logo(ink, bg):
    bars = "".join(f'<rect x="{x}" y="{y}" width="{l}" height="11" fill="{ORANGE if i == 3 else bg}"/>'
                   for i, (x, y, l) in enumerate(BARS))
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} 100">'
            f'<rect width="100" height="100" rx="20" fill="{ink}"/>{bars}'
            f'<g transform="translate(0 100)"><path d="{d}" fill="{ink}" fill-rule="evenodd"/></g></svg>\n')

open("docs/doeklong-logo.svg", "w").write(logo("#1E2126", "#FFFFFF"))
open("docs/doeklong-logo-dark.svg", "w").write(logo("#F2F2F2", "#16181C"))
print("width", W, "ratio", round(100 / W, 4))
