#!/usr/bin/env python3
"""Build tools/bambu_p1s_petg.json: the printer, process and filament settings that Bambu Studio writes into
Metadata/project_settings.config of a 3MF project, for a P1S with 0.4 mm nozzle, 0.20 mm Standard and Generic PETG.

The values come straight from the system profiles in the Bambu Studio repository (inheritance and the g-code
templates resolved), so Bambu Studio recognises them as its own unmodified presets. tools/gen_3mf.py reads the
file and only sets the number of filaments and their colours; "filament_keys" lists the options
that hold one value per filament. Run this again only to follow a profile update.

Usage: python3 tools/gen_bambu_profile.py   (needs internet access to raw.githubusercontent.com)
"""
import json, os, urllib.parse, urllib.request

REPO = "https://raw.githubusercontent.com/bambulab/BambuStudio/master/resources/profiles/"
PRINTER = "Bambu Lab P1S 0.4 nozzle"
PROCESS = "0.20mm Standard @BBL X1C"
FILAMENT = "Generic PETG"
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "bambu_p1s_petg.json")

# keys that only describe a preset file, not a setting
META = {"type", "name", "from", "instantiation", "inherits", "setting_id", "include", "compatible_printers",
        "compatible_printers_condition", "compatible_prints", "compatible_prints_condition", "filament_id",
        "description", "renamed_from"}


def fetch(path):
    with urllib.request.urlopen(REPO + urllib.parse.quote(path)) as r:
        return json.load(r)


index = fetch("BBL.json")
paths = {e["name"]: e["sub_path"] for s in ("machine_list", "process_list", "filament_list") for e in index[s]}
cache = {}


def flat(name):
    """Profile with everything it inherits and includes, the profile's own values last."""
    if name not in cache:
        cache[name] = fetch("BBL/" + paths[name])
    d, r = cache[name], {}
    if d.get("inherits"):
        r.update(flat(d["inherits"]))
    for inc in d.get("include", []):
        r.update(flat(inc))
    r.update(d)
    return r


printer, process, filament = flat(PRINTER), flat(PROCESS), flat(FILAMENT)
for want, prof in ((PRINTER, process), (PRINTER, filament)):
    if want not in prof.get("compatible_printers", [want]):
        raise SystemExit("%s is not compatible with %s" % (prof["name"], want))

cfg = {}
for prof in (printer, process, filament):
    cfg.update({k: v for k, v in prof.items() if k not in META})
# per-filament options: one value per filament in a project. Options with several values per filament
# (AMS drying tables) are left out; Bambu Studio fills them from its defaults.
fkeys = sorted(k for k, v in filament.items()
               if k not in META and isinstance(v, list) and len(v) == 1)
for k, v in filament.items():
    if k not in META and isinstance(v, list) and len(v) != 1:
        cfg.pop(k, None)
fkeys += ["filament_settings_id", "filament_ids"]
cfg.update({
    "name": "project_settings", "from": "project", "version": index["version"],
    "printer_settings_id": PRINTER, "print_settings_id": PROCESS, "filament_settings_id": [FILAMENT],
    "filament_ids": [filament.get("filament_id", "")],
})
with open(OUT, "w", encoding="utf-8") as f:
    json.dump({"filament_keys": fkeys, "settings": dict(sorted(cfg.items()))}, f, indent=1, ensure_ascii=False)
    f.write("\n")
print("%s: %d keys, profiles %s" % (os.path.basename(OUT), len(cfg), index["version"]))
