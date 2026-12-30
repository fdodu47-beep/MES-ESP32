#!/usr/bin/env python3
"""MIDI/audio prototype board on 4 x 6 cm perfboard (14 x 20 holes): layout data, check, drawings.

  python3 tools/gen_protoboard.py          check the layout against the netlist, write docs/protoboard/*.svg

Hole names: letter A-T along the 60 mm side, number 1-14 along the 40 mm side, seen from the component side."""
import os

L = "ABCDEFGHIJKLMNOPQRST"
W, H = 20, 14
ISO = {"IN4", "IN5", "OPTO_A"}          # galvanically isolated MIDI IN side

# Circuit: independent of the layout (MIDI: docs/MIDI.md, audio: docs/AUDIO-EXTENSION.md, bus: docs/BASEBOARD.md)
NETLIST = {
 "3V3": "J1.3V3 U1.6 R2.1 R4.1 C1.1 C2.+ J5.3V3",
 "5V": "J1.5V C3.+ C4.1 J4.VIN J5.5V",
 "GND": "J1.GND J1.GND2 U1.5 Q1.E R7.2 C1.2 C2.- C3.- C4.2 J3.2 J4.GND J4.SCK J5.GND",
 "IN4": "J2.4 R1.1", "OPTO_A": "R1.2 D1.K U1.1", "IN5": "J2.5 D1.A U1.2",
 "RX": "U1.4 R2.2 J1.RX", "TX": "J1.TX R6.2", "BASE": "R6.1 R7.1 Q1.B", "COLL": "Q1.C R5.2",
 "OUT5": "R5.1 J3.5", "OUT4": "R4.2 J3.4",
 "MCLK_I": "J1.MCLK R8.1", "MCLK": "R8.2 J5.SCK",
 "BCLK_I": "J1.BCLK R9.1", "BCLK": "R9.2 J4.BCK J5.BCK",
 "WS_I": "J1.WS R10.1", "WS": "R10.2 J4.LCK J5.LRC",
 "DOUT": "J1.DOUT J4.DIN", "DIN": "J1.DIN J5.OUT",
 "NC1": "J2.2", "NC2": "J2.3", "NC3": "J3.3", "NC4": "U1.3",
}
PARTS = {   # ref: {pin: hole}
 "J2": {"2": "B1", "3": "C1", "4": "D1", "5": "E1"},
 "J3": {"2": "I1", "3": "J1", "4": "K1", "5": "L1"},
 "J4": {"SCK": "N1", "BCK": "O1", "DIN": "P1", "LCK": "Q1", "GND": "R1", "VIN": "S1"},
 "J5": {"BCK": "T5", "OUT": "T6", "LRC": "T7", "SCK": "T8", "GND": "T9", "3V3": "T10", "5V": "T11"},
 "J1": {"TX": "C14", "RX": "D14", "3V3": "E14", "GND": "F14", "5V": "G14", "GND2": "H14", "DIN": "I14",
        "DOUT": "J14", "WS": "K14", "BCLK": "L14", "MCLK": "M14"},
 "U1": {"1": "C8", "2": "C9", "3": "C10", "4": "F10", "5": "F9", "6": "F8"},
 "Q1": {"C": "M7", "B": "M6", "E": "M5"},
 "D1": {"K": "B7", "A": "B10"},
 "R1": {"1": "C3", "2": "C7"}, "R2": {"1": "E13", "2": "A13"}, "R4": {"1": "G4", "2": "L4"},
 "R5": {"1": "L3", "2": "P3"}, "R6": {"1": "K6", "2": "K10"}, "R7": {"1": "O6", "2": "O10"},
 "R8": {"1": "R12", "2": "R8"}, "R9": {"1": "O5", "2": "S5"}, "R10": {"1": "L12", "2": "L8"},
 "C1": {"1": "G8", "2": "G10"}, "C2": {"+": "H6", "-": "H7"}, "C3": {"+": "Q11", "-": "P11"},
 "C4": {"1": "M12", "2": "M10"},
}
VAL = {"U1": "H11L1", "Q1": "BC547B", "D1": "1N4148", "R1": "220", "R2": "1k", "R4": "33 ½W", "R5": "10", "R6": "1k",
       "R7": "10k", "R8": "33", "R9": "33", "R10": "33", "C1": "100n", "C2": "10µ", "C3": "10µ", "C4": "100n"}
TRACKS = [  # bare wire on the solder side, soldered to every pad it crosses
 "B7-C7-C8", "C3-C2-D2-D1", "B10-B9-D9-D3-E3-E1",                         # MIDI IN, isolated
 "A13-D13-D14", "D13-D12-F12-F10", "E13-E14", "F8-G8-G4", "G6-H6",         # RX, 3V3
 "F9-M9-M10-S10-S9-T9", "F14-F13-H13-H7-I7-I1", "G9-G10", "H13-H14", "I5-N5-N1", "N2-R2-R1", "P10-P11",   # GND
 "K1-K4-L4", "L1-L3", "K6-O6", "M7-P7-P3",                                # MIDI OUT
 "M12-Q12-Q11-T11", "S5-T5", "R8-T8", "M14-R14-R12", "L8-Q8-Q7-T7", "K14-K13-L13-L12",                     # 5V, clocks
]
WIRES = [   # insulated wire on the solder side: number, from, to
 ("C14", "K10"), ("F8", "E13"), ("G8", "T10"), ("G14", "M12"), ("T11", "S1"),
 ("J14", "P1"), ("I14", "T6"), ("L14", "O5"), ("S5", "O1"), ("T7", "Q1"),
]
COL = {"3V3": "#d1342f", "5V": "#e07b00", "GND": "#1d2330", "IN": "#7a3fb0", "RX": "#1565c0", "TX": "#0b8f6a",
       "OUT": "#0b8f6a", "I2S": "#1565c0"}

def xy(h): return L.index(h[0]), int(h[1:]) - 1
def cells(t):
    pts = [xy(h) for h in t.split("-")]; out = [pts[0]]
    for (a, b), (c, d) in zip(pts, pts[1:]):
        assert a == c or b == d, t
        n = max(abs(c - a), abs(d - b)); out += [(a + (c - a) * i // n, b + (d - b) * i // n) for i in range(1, n + 1)]
    return out

def check():
    """Rebuild the nets from pads, tracks and wires only, then compare with NETLIST."""
    par = {(x, y): (x, y) for x in range(W) for y in range(H)}
    def f(p):
        while par[p] != p: p = par[p]
        return p
    metal = set()
    for t in TRACKS:
        c = cells(t); metal |= set(c)
        for a, b in zip(c, c[1:]): par[f(a)] = f(b)
    for a, b in WIRES: par[f(xy(a))] = f(xy(b)); metal |= {xy(a), xy(b)}
    pin, used = {}, {}
    for r, ps in PARTS.items():
        for n, h in ps.items():
            assert xy(h) not in used, f"hole {h} used twice"
            used[xy(h)] = f"{r}.{n}"; pin[f"{r}.{n}"] = f(xy(h))
    want = {p: n for n, s in NETLIST.items() for p in s.split()}
    assert set(want) == set(pin), set(want) ^ set(pin)
    root = {}
    for n, s in NETLIST.items():
        r = {pin[p] for p in s.split()}
        assert len(r) == 1, f"net {n} is open: {s}"
        r = r.pop(); assert r not in root, f"short: {n} and {root[r]}"
        root[r] = n
    metal |= set(used); net = {}
    for p in metal:
        assert f(p) in root, f"unconnected copper at {p}"; net[p] = root[f(p)]
    side = lambda n: n in ISO or n in ("NC1", "NC2", "NC4")
    gap = min(((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) ** .5 for a in net if side(net[a]) for b in net if not side(net[b]))
    assert gap >= 2, f"isolation gap {gap}"
    assert not {(0, 0), (0, H - 1), (W - 1, 0), (W - 1, H - 1)} & metal, "corner hole used"
    print(f"OK: {len(NETLIST)} nets, {len(pin)} pins, {len(TRACKS)} bare tracks, {len(WIRES)} insulated wires, "
          f"MIDI IN isolation {gap * 2.54:.1f} mm between hole centres")
    return net

S, M = 40, 2.54                          # px per pitch
def px(v): return v / M * S
BW, BH = px(60), px(40)
X0, Y0 = px((60 - 19 * M) / 2), px((40 - 13 * M) / 2)
def col(n):
    if n.startswith("NC"): return "#9ca3af"
    return COL["IN"] if n in ISO else COL["OUT"] if n in ("OUT4", "OUT5", "COLL", "BASE") else COL.get(n, COL["I2S"])
T = {"de": {"top": "Bestückungsseite (von oben, Vorderkante = Buchsenseite oben)",
            "bot": "Lötseite (Platine wie eine Buchseite umgedreht, Spalte A ist rechts)",
            "leg": ["blanker Draht", "isolierter Draht mit Nummer", "MIDI IN, galvanisch getrennt"], "from": "vom P4"},
     "en": {"top": "Component side (from above, front edge = socket side at the top)",
            "bot": "Solder side (board turned over like a page, column A is on the right)",
            "leg": ["bare wire", "insulated wire with number", "MIDI IN, galvanically isolated"], "from": "from the P4"}}

def draw(side, lang, net):
    bot = side == "bot"; ox, oy = 90, 120
    def P(p): x = X0 + p[0] * S; return (ox + (BW - x if bot else x), oy + Y0 + p[1] * S)
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {ox*2+BW:.0f} {oy+BH+120:.0f}" font-family="Helvetica,Arial,sans-serif" role="img" aria-label="{T[lang][side]}">',
         '<rect width="100%" height="100%" fill="#fff"/>',
         f'<text x="{ox}" y="32" font-size="20" font-weight="700" fill="#1d2330">{T[lang][side]}</text>',
         f'<rect x="{ox}" y="{oy}" width="{BW:.1f}" height="{BH:.1f}" rx="8" fill="#e3f0e6" stroke="#4d8a5e" stroke-width="2"/>']
    def tx(x, y, s, z=13, c="#1d2330", a="middle", w=600, extra=""):
        o.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{z}" text-anchor="{a}" fill="{c}" font-weight="{w}" {extra}>{s}</text>')
    for dx in (2.4, 57.6):
        for dy in (2.4, 37.6): o.append(f'<circle cx="{ox+px(dx):.1f}" cy="{oy+px(dy):.1f}" r="{px(1):.1f}" fill="#fff" stroke="#4d8a5e" stroke-width="2"/>')
    for x in range(W):
        for y in range(H):
            a, b = P((x, y)); o.append(f'<circle cx="{a:.1f}" cy="{b:.1f}" r="8" fill="#d6b878"/><circle cx="{a:.1f}" cy="{b:.1f}" r="4" fill="#fff"/>')
    for x in range(W):
        a = P((x, 0))[0]
        for yy in ((oy - 8, oy + BH + 17) if bot else (oy - 50, oy + BH + 62)): tx(a, yy, L[x], 12, "#6b7280")
    for y in range(H):
        for xx in ((ox - 14, ox + BW + 14) if bot else (ox - 14,)): tx(xx, P((0, y))[1] + 4, y + 1, 12, "#6b7280")
    for t in TRACKS:
        pts = [P(xy(h)) for h in t.split("-")]
        o.append(f'<polyline points="{" ".join(f"{a:.1f},{b:.1f}" for a,b in pts)}" fill="none" stroke="{col(net[xy(t.split("-")[0])])}" stroke-width="{7 if bot else 5}" stroke-linecap="round" stroke-linejoin="round" opacity="{.95 if bot else .22}"/>')
    pinat = {xy(h): (r, n) for r, ps in PARTS.items() for n, h in ps.items()}
    if bot:
        for p, (r, n) in pinat.items():
            a, b = P(p); o.append(f'<circle cx="{a:.1f}" cy="{b:.1f}" r="8.5" fill="#fff" stroke="{col(net[p])}" stroke-width="3"/>')
        lab = []
        for i, (a, b) in enumerate(WIRES, 1):
            (x1, y1), (x2, y2) = P(xy(a)), P(xy(b)); dx, dy = x2 - x1, y2 - y1; ln = (dx * dx + dy * dy) ** .5
            k = 16 if i % 2 else -16
            mx, my = (x1 + x2) / 2 - dy / ln * k * 2, (y1 + y2) / 2 + dx / ln * k * 2; c = col(net[xy(a)])
            o.append(f'<path d="M{x1:.1f} {y1:.1f}Q{mx:.1f} {my:.1f} {x2:.1f} {y2:.1f}" fill="none" stroke="#fff" stroke-width="7"/>'
                     f'<path d="M{x1:.1f} {y1:.1f}Q{mx:.1f} {my:.1f} {x2:.1f} {y2:.1f}" fill="none" stroke="{c}" stroke-width="3" stroke-dasharray="9 5"/>')
            for q in ((x1, y1), (x2, y2)): o.append(f'<circle cx="{q[0]:.1f}" cy="{q[1]:.1f}" r="6" fill="{c}"/>')
            u = {6: .3, 7: .72, 8: .5}.get(i, .5); v = 1 - u         # spread the numbers
            lab.append((v*v*x1 + 2*u*v*mx + u*u*x2, v*v*y1 + 2*u*v*my + u*u*y2, i, c))
        for a, b, i, c in lab:
            o.append(f'<circle cx="{a:.1f}" cy="{b:.1f}" r="12" fill="#fff" stroke="{c}" stroke-width="2.5"/>'); tx(a, b + 5, i, 14, c, w=700)
        for r in PARTS:                                         # part names small, for orientation
            ps = [P(xy(h)) for h in PARTS[r].values()]
            if r[0] == "J":
                x = sum(p[0] for p in ps) / len(ps); y = ps[0][1]
                if r == "J5": tx(ox - 38, sum(p[1] for p in ps) / len(ps) + 5, r, 15, w=700)
                else: tx(x, oy - 28 if y < oy + BH / 2 else oy + BH + 40, r, 15, w=700)
    else:
        for r, ps in PARTS.items():
            q = {n: P(xy(h)) for n, h in ps.items()}; v = list(q.values())
            xs, ys = [p[0] for p in v], [p[1] for p in v]; x1, x2, y1, y2 = min(xs), max(xs), min(ys), max(ys); cx, cy = (x1 + x2) / 2, (y1 + y2) / 2
            hor = y1 == y2
            if r[0] == "J":
                o.append(f'<rect x="{x1-18}" y="{y1-18}" width="{x2-x1+36}" height="{y2-y1+36}" rx="4" fill="#2b2f3a"/>')
                for n, (a, b) in q.items():
                    c = "#9ca3af" if NETLIST_PIN[f"{r}.{n}"].startswith("NC") else "#e8c55a"
                    o.append(f'<circle cx="{a:.1f}" cy="{b:.1f}" r="7" fill="{c}"/>'); s = n.replace("GND2", "GND")
                    if r == "J5": tx(a + 44, b + 5, s, 13, a="start")
                    else:
                        up = y1 < oy + BH / 2; yy = oy - 8 if up else oy + BH + 10
                        o.append(f'<text x="{a:.1f}" y="{yy:.1f}" font-size="13" font-weight="600" fill="#1d2330" text-anchor="{"start" if up else "end"}" transform="rotate(-90 {a:.1f} {yy:.1f}) translate(0 4)">{s}</text>')
                nm = {"J1": f"J1 {T[lang]['from']}", "J2": "J2 MIDI IN", "J3": "J3 MIDI OUT", "J4": "J4 PCM5102 (AUDIO OUT)", "J5": "J5 PCM1808"}[r]
                if r == "J5": tx(0, 0, nm, 15, w=700, extra=f'transform="translate({ox+BW+74:.0f} {cy:.0f}) rotate(90)"')
                else: tx(cx, oy - 68 if y1 < oy + BH / 2 else oy + BH + 84, nm, 15, w=700)
                continue
            if r == "U1":
                o.append(f'<rect x="{x1-14}" y="{y1-20}" width="{x2-x1+28}" height="{y2-y1+40}" rx="4" fill="#2b2f3a"/><path d="M{cx-10} {y1-20}a10 10 0 0 0 20 0" fill="#e3f0e6"/><circle cx="{x1+18}" cy="{y1}" r="4" fill="#fff"/>')
                for n, (a, b) in q.items(): o.append(f'<circle cx="{a}" cy="{b}" r="7" fill="#c9ced8"/>'); tx(a, b + 4, n, 10)
                tx(cx, cy + 2, r, 15, "#fff"); tx(cx, cy + 18, VAL[r], 12, "#fff"); continue
            if r == "Q1":       # pins C, B, E upwards; flat side faces right (towards J5)
                o.append(f'<path d="M{cx+16} {cy-46}V{cy+46}H{cx}A46 46 0 0 1 {cx} {cy-46}Z" fill="#2b2f3a" opacity=".92"/>')
                for n, (a, b) in q.items(): o.append(f'<circle cx="{a}" cy="{b}" r="8" fill="#c9ced8"/>'); tx(a, b + 4, n, 11)
                tx(cx - 26, cy + 5, "Q1", 13, "#fff"); continue
            o.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#777" stroke-width="3"/>')
            if r in ("C2", "C3"):
                o.append(f'<circle cx="{cx}" cy="{cy}" r="39" fill="#2c4f8a" opacity=".9"/>')
                tx(cx + (0 if hor else 22), cy + (-14 if hor else 5), r, 13, "#fff"); tx(cx + (0 if hor else -22), cy + (26 if hor else 5), "10µ", 11, "#fff")
                for (a, b), s in ((q["+"], "+"), (q["-"], "−")): o.append(f'<circle cx="{a}" cy="{b}" r="8" fill="#fff"/>'); tx(a, b + 5, s, 15, w=700)
                continue
            f = {"R": "#d8c39a", "D": "#c9502e", "C": "#e2a33b"}[r[0]]; tcol = "#fff" if r[0] == "D" else "#1d2330"
            ln = (x2 - x1 if hor else y2 - y1); bl = min(ln - 26, 112); bw = 24 if r != "R4" else 30
            w, h = (bl, bw) if hor else (bw, bl)
            o.append(f'<rect x="{cx-w/2}" y="{cy-h/2}" width="{w}" height="{h}" rx="6" fill="{f}" stroke="#6b5427"/>')
            if r == "D1":
                o.append(f'<rect x="{cx-w/2}" y="{cy-h/2+6}" width="{w}" height="7" fill="#111"/>')      # cathode ring, K is on top
            for a, b in v: o.append(f'<circle cx="{a}" cy="{b}" r="7" fill="#c0c0c0" stroke="#666"/>')
            t = f"{r} {VAL[r]}" if r[0] != "D" else "D1"
            tx(0, 0, t, 13 if len(t) < 9 else 12, tcol, extra=f'transform="translate({cx} {cy}){"" if hor else " rotate(-90)"} translate(0 4.5)"')
    y = oy + BH + (102 if not bot else 78); x = ox
    items = [(COL["I2S"], "bare"), (COL["I2S"], "ins"), (COL["IN"], "bare")]
    if bot:
        for (c, k), s in zip(items, T[lang]["leg"]):
            o.append(f'<line x1="{x}" y1="{y}" x2="{x+44}" y2="{y}" stroke="{c}" stroke-width="{7 if k=="bare" else 3}" {"stroke-dasharray=\'9 5\'" if k=="ins" else ""}/>'); tx(x + 54, y + 5, s, 14, a="start", w=400); x += 290
        x = ox
        for n in ("3V3", "5V", "GND", "MIDI OUT / TX", "I²S / RX"):
            c = COL.get(n, COL["OUT"] if "OUT" in n else COL["I2S"]); o.append(f'<rect x="{x}" y="{y+14}" width="16" height="16" fill="{c}"/>'); tx(x + 24, y + 27, n, 14, a="start", w=400); x += 90 if len(n) < 5 else 160
    o.append("</svg>"); return "\n".join(o)

if __name__ == "__main__":
    NETLIST_PIN = {p: n for n, s in NETLIST.items() for p in s.split()}
    net = check(); d = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "protoboard"); os.makedirs(d, exist_ok=True)
    for side, n in (("top", "top"), ("bot", "solder")):
        for lang in ("en", "de"):
            open(os.path.join(d, f"{n}{'.de' if lang == 'de' else ''}.svg"), "w", encoding="utf8").write(draw(side, lang, net))
