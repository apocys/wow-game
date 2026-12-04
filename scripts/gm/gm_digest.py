#!/usr/bin/env python3
"""GM-3.2 — observation digest for the AI Game Master tick.

Produces a compact (<4 KB) digest the GM agent reads each tick:
  * new firehose events since the last digest cursor
  * per-nest census (expected vs live, state)
  * per-player absorb/kill ratio over the last 7 days
  * GM kill-switch state (var/gm/gm.enabled)

Usage: python3 scripts/gm/gm_digest.py   (prints digest, updates cursor)
State: var/gm/digest.cursor
"""
from __future__ import annotations

import collections
import json
import pathlib
import subprocess

ROOT = pathlib.Path(__file__).resolve().parents[2]
STATE_DIR = ROOT / "var" / "gm"
CURSOR_FILE = STATE_DIR / "digest.cursor"
ENABLED_FILE = STATE_DIR / "gm.enabled"
MAX_EVENT_LINES = 40


def sql(statement: str, database: str = "acore_characters") -> list[list[str]]:
    proc = subprocess.run(
        ["docker", "exec", "ac-database", "mysql", "-uroot", "-ppassword",
         "-N", "--batch", "-e", statement, database],
        capture_output=True, text=True, check=True)
    return [line.split("\t") for line in proc.stdout.splitlines() if line]


def main() -> None:
    STATE_DIR.mkdir(parents=True, exist_ok=True)

    enabled = True
    if ENABLED_FILE.exists():
        enabled = ENABLED_FILE.read_text().strip() != "0"
    print(f"# GM digest — gm.enabled={'1' if enabled else '0'}")
    if not enabled:
        print("KILL SWITCH ACTIVE: take no action, propose nothing.")
        return

    cursor = int(CURSOR_FILE.read_text().strip() or 0) if CURSOR_FILE.exists() else 0

    events = sql(
        "SELECT id, ts, event_type, player_guid, creature_entry, zone, payload "
        f"FROM character_morphdeck_events WHERE id > {cursor} ORDER BY id")
    print(f"\n## New events since id {cursor}: {len(events)}")
    for row in events[-MAX_EVENT_LINES:]:
        print(" ".join(row))
    if len(events) > MAX_EVENT_LINES:
        print(f"({len(events) - MAX_EVENT_LINES} older events truncated)")
    if events:
        CURSOR_FILE.write_text(events[-1][0] + "\n")

    print("\n## Nest census")
    for nest_id, family, state, entries in sql(
            "SELECT nest_id, family, state, entries FROM morphdeck_nests "
            "ORDER BY nest_id"):
        expected = len(entries.split(",")) if entries else 0
        live = int(sql(f"SELECT COUNT(*) FROM creature WHERE id IN ({entries})",
                       "acore_world")[0][0]) if entries else 0
        flag = " <-- attention" if live < expected or state != "healthy" else ""
        print(f"{nest_id} family={family} state={state} "
              f"live={live}/{expected}{flag}")

    print("\n## Player absorb/kill ratios (7d)")
    counts: dict[str, collections.Counter] = collections.defaultdict(collections.Counter)
    for player_guid, event_type in sql(
            "SELECT player_guid, event_type FROM character_morphdeck_events "
            "WHERE ts >= NOW() - INTERVAL 7 DAY AND event_type IN "
            "('ABSORB_SUCCESS','ABSORB_FAIL','CREATURE_KILL') AND player_guid > 0"):
        counts[player_guid][event_type] += 1
    if not counts:
        print("(no combat events in window)")
    for guid, counter in sorted(counts.items()):
        absorbs = counter["ABSORB_SUCCESS"]
        kills = counter["CREATURE_KILL"] + counter["ABSORB_FAIL"]
        print(f"player {guid}: absorbs={absorbs} kills={kills} "
              f"ratio={'inf' if kills == 0 else round(absorbs / kills, 2)}")


if __name__ == "__main__":
    main()
