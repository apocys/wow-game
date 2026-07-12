#!/usr/bin/env python3
"""Restore + runtime-bake the P3 demozone layout.

Restores the archived layout (dist/wowee/demozone/{objects,creatures}.json —
57 placements / 10 creatures) into both zone mirrors, then bakes objects.json
into demozone_32_32.wot doodadNames/doodads. The runtime terrain manager only
renders placements from the .wot (objects.json is editor-side), so without
this bake the game client shows an empty zone even though the editor doesn't.

Transforms mirror WoWee tools/editor/object_placer.cpp syncToTerrain():
  adtPos = (ZEROPOINT - y, z, ZEROPOINT - x)
  dp.rot = (-rot.y, rot.z - 180, -rot.x)   # degrees
  dp.scale = round(scale * 1024)
Runtime (terrain_manager.cpp:610-625) inverts this back, yielding yaw = rot.z.
"""
import json, pathlib, sys

ZP = 32.0 * 533.33333

HERE = pathlib.Path(__file__).resolve().parents[2]
ARCHIVE = HERE / "dist/wowee/demozone"
BIN = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else
    "/Users/apocys/.openclaw/workspace/tmp/wowee-mac/WoWee/build/bin")

objs = json.loads((ARCHIVE / "objects.json").read_text())
creatures = json.loads((ARCHIVE / "creatures.json").read_text())

def bake_wot(wot_path, objs):
    d = json.loads(wot_path.read_text())
    names, name_idx, doodads = [], {}, []
    for o in objs:
        p = o["path"]
        if p not in name_idx:
            name_idx[p] = len(names); names.append(p)
        x, y, z = o["pos"]; rx, ry, rz = o["rot"]
        doodads.append({
            "nameId": name_idx[p],
            "uniqueId": o["uniqueId"],
            "pos": [ZP - y, z, ZP - x],
            "rot": [-ry, rz - 180.0, -rx],
            "scale": int(round(o["scale"] * 1024)),
            "flags": 0,
        })
    d["doodadNames"] = names
    d["doodads"] = doodads
    # drop generic WMO placeholders — unresolvable, replaced by real WOM props
    d["wmoNames"] = []
    d["wmos"] = []
    wot_path.write_text(json.dumps(d, indent=1, sort_keys=True) + "\n")
    print(f"baked {wot_path}: {len(doodads)} doodads, {len(names)} models")

for zone in ["custom_zones/demozone", "output/demozone"]:
    zdir = BIN / zone
    if not zdir.exists():
        continue
    (zdir / "objects.json").write_text(json.dumps(objs, indent=2) + "\n")
    (zdir / "creatures.json").write_text(json.dumps(creatures, indent=2) + "\n")
    print(f"{zdir}: {len(objs)} objects, {len(creatures)} creatures restored")
    bake_wot(zdir / "demozone_32_32.wot", objs)
