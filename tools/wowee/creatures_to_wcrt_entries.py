#!/usr/bin/env python3
"""Convert MorphDeck clean creature catalogs (creatures[]) to WoWee WCRT JSON (entries[])."""
from __future__ import annotations
import argparse, json
from pathlib import Path

TYPE_BEAST = 1
FAMILY_CAT = 2

def convert(src: dict) -> dict:
    entries = []
    for c in src.get("creatures", []):
        stats = c.get("stats", {})
        entry = int(c.get("entry", c.get("display_id", 0)) or 0)
        level = int(stats.get("level", 1) or 1)
        entries.append({
            "creatureId": entry,
            "displayId": int(c.get("display_id", entry) or entry),
            "name": str(c.get("name", c.get("id", ""))),
            "subname": str(c.get("subname", "")),
            "minLevel": level,
            "maxLevel": level,
            "baseHealth": int(stats.get("max_health", stats.get("min_health", 50)) or 50),
            "healthPerLevel": 0,
            "baseMana": 0,
            "manaPerLevel": 0,
            "factionId": int(stats.get("faction", 35) or 35),
            "npcFlags": int(stats.get("npcflag", 0) or 0),
            "npcFlagsList": [],
            "typeId": TYPE_BEAST,
            "typeName": "beast",
            "familyId": FAMILY_CAT,
            "familyName": "cat",
            "damageMin": 5,
            "damageMax": 10,
            "attackSpeedMs": 2000,
            "baseArmor": 0,
            "walkSpeed": float(stats.get("speed_walk", 1.0) or 1.0),
            "runSpeed": float(stats.get("speed_run", 1.14286) or 1.14286),
            "gossipId": 0,
            "equippedMain": 0,
            "equippedOffhand": 0,
            "equippedRanged": 0,
            "aiFlags": 1,
            "aiFlagsList": ["passive"],
        })
    return {"name": src.get("name", "MorphDeck clean creatures"), "entries": entries}

def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("input")
    ap.add_argument("output")
    ns = ap.parse_args()
    out = convert(json.loads(Path(ns.input).read_text()))
    Path(ns.output).parent.mkdir(parents=True, exist_ok=True)
    Path(ns.output).write_text(json.dumps(out, indent=2) + "\n")
    print(f"wrote {ns.output} entries={len(out['entries'])}")
    return 0
if __name__ == "__main__": raise SystemExit(main())
