#!/usr/bin/env python3
"""Build a ready-to-print multi-colour 3MF for Bambu Studio (P1S/X1/A1 with AMS) from the case STLs.

The mini case, the pro case and the console panel each come as three STLs that share one origin (black body, white inlays, orange inlay).
This script puts them into ONE object with three parts and assigns each part its filament slot:
  filament 1 = black (base + lid), filament 2 = white (lettering, logo square), filament 3 = orange (bar).
The 3MF is a complete Bambu Studio project: P1S 0.4 mm nozzle, 0.20 mm Standard, three filaments
"Generic PETG" in black, white and orange (settings from tools/bambu_p1s_petg.json, see gen_bambu_profile.py).
Without that filament list Bambu Studio puts every part on filament 1.

Usage: python3 tools/gen_3mf.py        (standard library only; reads case/stl, writes case/3mf)
"""
import json, os, struct, zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STL = os.path.join(ROOT, "case", "stl")
OUT = os.path.join(ROOT, "case", "3mf")
BED = (256.0, 256.0)   # P1S build plate
PROFILE = os.path.join(ROOT, "tools", "bambu_p1s_petg.json")
APP = "BambuStudio-02.00.00.95"   # 2.0 or newer reads the project without conversion

SETS = [
    ("MES-mini-3colour.3mf", "MES mini case", ["#161616", "#FFFFFF", "#FF6A13"], [
        ("MES-mini-all-black.stl",  "case black",            1),
        ("MES-mini-all-white.stl",  "lettering + logo white", 2),
        ("MES-mini-all-orange.stl", "logo bar orange",        3),
    ]),
    ("MES-pro-3colour.3mf", "MES pro case", ["#161616", "#FFFFFF", "#FF6A13"], [
        ("MES-pro-all-black.stl",  "shell + buttons black",  1),
        ("MES-pro-all-white.stl",  "lettering + logo white", 2),
        ("MES-pro-all-orange.stl", "logo bar orange",        3),
    ]),
    ("MES-console-panel-3colour.3mf", "MES pro console panel", ["#161616", "#FFFFFF", "#FF6A13"], [
        ("MES-console-panel-black.stl",  "panel + holder bars black", 1),
        ("MES-console-panel-white.stl",  "lettering + logo white",    2),
        ("MES-console-panel-orange.stl", "logo bar orange",           3),
    ]),
    ("MES-console-tray.3mf", "MES pro console tray", ["#161616", "#FFFFFF", "#FF6A13"], [
        ("MES-console-tray.stl", "tray black", 1),
    ]),
    ("MES-snap-test.3mf", "snap-fit test pieces", ["#161616", "#FFFFFF", "#FF6A13"], [
        ("MES-snap-test.stl", "test pieces black", 1),
    ]),
]


def read_stl(path):
    """Return a list of triangles ((x,y,z),(x,y,z),(x,y,z)); ASCII or binary STL."""
    data = open(path, "rb").read()
    tris = []
    if len(data) >= 84:
        n = struct.unpack_from("<I", data, 80)[0]
        if 84 + 50 * n == len(data):
            for i in range(n):
                v = struct.unpack_from("<12f", data, 84 + 50 * i)
                tris.append((v[3:6], v[6:9], v[9:12]))
            return tris
    verts = []
    for line in data.decode("ascii", "replace").splitlines():
        p = line.split()
        if p and p[0] == "vertex":
            verts.append(tuple(float(x) for x in p[1:4]))
            if len(verts) == 3:
                tris.append(tuple(verts))
                verts = []
    return tris


def index_mesh(tris, shift):
    """Merge equal vertices; drop degenerate triangles. Returns (vertices, triangles)."""
    vid, verts, faces = {}, [], []
    for t in tris:
        ids = []
        for v in t:
            k = tuple(round(c - s, 5) for c, s in zip(v, shift))
            if k not in vid:
                vid[k] = len(verts)
                verts.append(k)
            ids.append(vid[k])
        if len(set(ids)) == 3:
            faces.append(ids)
    return verts, faces


def fmt(x):
    s = ("%.5f" % x).rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s


def project_settings(colours):
    """Metadata/project_settings.config with one filament per colour."""
    prof = json.load(open(PROFILE, encoding="utf-8"))
    cfg, n = dict(prof["settings"]), len(colours)
    for k in prof["filament_keys"]:
        if k in cfg:
            cfg[k] = [cfg[k][0]] * n
    cfg["filament_colour"] = list(colours)
    cfg["filament_self_index"] = [str(i + 1) for i in range(n)]
    cfg["filament_map"] = ["1"] * n
    return json.dumps(cfg, indent=4, ensure_ascii=False) + "\n"


def build(name, title, colours, parts):
    meshes = [(read_stl(os.path.join(STL, f)), label, ext) for f, label, ext in parts]
    allv = [v for tris, _, _ in meshes for t in tris for v in t]
    if not allv:
        raise SystemExit("no geometry for " + name)
    lo = [min(v[i] for v in allv) for i in range(3)]
    hi = [max(v[i] for v in allv) for i in range(3)]
    # parts keep their relative position; the object origin is the centre of its footprint at z = 0
    shift = ((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2])

    model = ['<?xml version="1.0" encoding="UTF-8"?>',
             '<model unit="millimeter" xml:lang="en-US" '
             'xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" '
             'xmlns:BambuStudio="http://schemas.bambulab.com/package/2021">',
             ' <metadata name="Application">%s</metadata>' % APP,
             ' <metadata name="BambuStudio:3mfVersion">1</metadata>',
             ' <metadata name="Title">%s</metadata>' % title,
             ' <metadata name="Designer">DoeKlong</metadata>',
             ' <resources>']
    cfg_parts = []
    for i, (tris, label, ext) in enumerate(meshes, start=1):
        verts, faces = index_mesh(tris, shift)
        model.append('  <object id="%d" type="model">' % i)
        model.append('   <mesh>')
        model.append('    <vertices>')
        model += ['     <vertex x="%s" y="%s" z="%s"/>' % tuple(fmt(c) for c in v) for v in verts]
        model.append('    </vertices>')
        model.append('    <triangles>')
        model += ['     <triangle v1="%d" v2="%d" v3="%d"/>' % tuple(f) for f in faces]
        model.append('    </triangles>')
        model.append('   </mesh>')
        model.append('  </object>')
        cfg_parts.append(
            '    <part id="%d" subtype="normal_part">\n'
            '      <metadata key="name" value="%s"/>\n'
            '      <metadata key="matrix" value="1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1"/>\n'
            '      <metadata key="extruder" value="%d"/>\n'
            '      <mesh_stat face_count="%d" edges_fixed="0" degenerate_facets="0" facets_removed="0" '
            'facets_reversed="0" backwards_edges="0"/>\n'
            '    </part>' % (i, label, ext, len(faces)))
    obj = len(meshes) + 1
    model.append('  <object id="%d" type="model">' % obj)
    model.append('   <components>')
    model += ['    <component objectid="%d" transform="1 0 0 0 1 0 0 0 1 0 0 0"/>' % i
              for i in range(1, obj)]
    model.append('   </components>')
    model.append('  </object>')
    model.append(' </resources>')
    model.append(' <build>')
    model.append('  <item objectid="%d" transform="1 0 0 0 1 0 0 0 1 %s %s 0" printable="1"/>'
                 % (obj, fmt(BED[0] / 2), fmt(BED[1] / 2)))
    model.append(' </build>')
    model.append('</model>')

    config = ('<?xml version="1.0" encoding="UTF-8"?>\n<config>\n'
              '  <object id="%d">\n'
              '    <metadata key="name" value="%s"/>\n'
              '    <metadata key="extruder" value="1"/>\n'
              '%s\n'
              '  </object>\n'
              '  <plate>\n'
              '    <metadata key="plater_id" value="1"/>\n'
              '    <metadata key="plater_name" value=""/>\n'
              '    <metadata key="locked" value="false"/>\n'
              '    <model_instance>\n'
              '      <metadata key="object_id" value="%d"/>\n'
              '      <metadata key="instance_id" value="0"/>\n'
              '      <metadata key="identify_id" value="%d"/>\n'
              '    </model_instance>\n'
              '  </plate>\n'
              '</config>\n') % (obj, title, "\n".join(cfg_parts), obj, 100 + obj)

    content_types = ('<?xml version="1.0" encoding="UTF-8"?>\n'
                     '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">\n'
                     ' <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>\n'
                     ' <Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>\n'
                     ' <Default Extension="config" ContentType="text/xml"/>\n'
                     '</Types>\n')
    rels = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">\n'
            ' <Relationship Target="/3D/3dmodel.model" Id="rel-1" '
            'Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>\n'
            '</Relationships>\n')

    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, name)
    fixed = (1980, 1, 1, 0, 0, 0)   # same bytes for the same STLs, so git sees no change
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for arc, text in (("[Content_Types].xml", content_types), ("_rels/.rels", rels),
                          ("3D/3dmodel.model", "\n".join(model) + "\n"),
                          ("Metadata/model_settings.config", config),
                          ("Metadata/project_settings.config", project_settings(colours))):
            info = zipfile.ZipInfo(arc, fixed)
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, text)
    size = [hi[i] - lo[i] for i in range(3)]
    print("%s: %d parts, %.1f x %.1f x %.1f mm" % (name, len(meshes), *size))


if __name__ == "__main__":
    for s in SETS:
        build(*s)
