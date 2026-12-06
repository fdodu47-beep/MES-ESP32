"""Trace the FUlabs logo (docs/fulabs-logo.png) into an OpenSCAD module case/fulabs_logo.scad.
Light and orange parts become the shape, the dark background and the bars in the icon stay open.
Usage: python3 tools/gen_logo.py"""
import numpy as np, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
img = plt.imread("docs/fulabs-logo.png")[..., :3].astype(float)
lum = img.max(axis=2)                       # background ~0.07, light/orange ~0.95
orange = (img[..., 0] - img[..., 2] > 0.4)
light = (lum > 0.4) & ~orange
cols = np.nonzero(light.any(axis=0))[0]
icon_right = cols[np.argmax(np.diff(cols) > 20)]   # end of the icon square (first gap in x)
xx = np.arange(img.shape[1])[None, :]
# icon: only the light square (all four bars stay open); text: light "FU" + orange "labs"
mask = (light | (orange & (xx > icon_right))).astype(float)
ys, xs = np.nonzero(mask)
y0, y1, x0, x1 = ys.min() - 2, ys.max() + 3, xs.min() - 2, xs.max() + 3
m = mask[y0:y1, x0:x1]
H = m.shape[0]
cs = plt.contour(m, levels=[0.5])
paths = []
for p in cs.get_paths():
    for poly in p.to_polygons():
        if len(poly) < 4: continue
        pts = [(x, H - 1 - y) for x, y in poly]
        # light simplification: drop points closer than 0.6 px to the previous kept one
        keep = [pts[0]]
        for q in pts[1:]:
            if (q[0]-keep[-1][0])**2 + (q[1]-keep[-1][1])**2 > 0.36: keep.append(q)
        if len(keep) >= 4: paths.append(keep)
allp = np.array([q for p in paths for q in p]); mn = allp.min(0); w, h = allp.max(0) - mn
pts, idx = [], []
for p in paths:
    idx.append(list(range(len(pts), len(pts) + len(p))))
    pts += [((x - mn[0]) / w, (y - mn[1]) / w) for x, y in p]
with open("case/fulabs_logo.scad", "w") as f:
    f.write("// FUlabs logo, traced from docs/fulabs-logo.png by tools/gen_logo.py – do not edit\n")
    f.write(f"// fulabs_logo(width): 2D outline, origin bottom-left, height = width * {h/w:.4f}\n")
    f.write(f"fulabs_logo_ratio = {h/w:.4f};\n")
    f.write("module fulabs_logo(width = 40) scale([width, width]) polygon(points = [")
    f.write(",".join(f"[{x:.5f},{y:.5f}]" for x, y in pts))
    f.write("], paths = [" + ",".join("[" + ",".join(map(str, i)) + "]" for i in idx) + "]);\n")
print(len(paths), "paths", len(pts), "points, ratio", round(h / w, 4))
