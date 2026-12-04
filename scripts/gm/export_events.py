#!/usr/bin/env python3
"""GM-0.3 — export the MorphDeck event firehose to JSONL.

Reads acore_characters.character_morphdeck_events through the ac-database
docker container (no host mysql client needed) and appends any rows newer
than the stored cursor to an append-only JSONL file. The GM agent loop
(GM-3) consumes the JSONL — it never talks to the DB directly.

Usage:
  python3 scripts/gm/export_events.py            # incremental export
  python3 scripts/gm/export_events.py --tail 20  # also print last N events
State:
  var/gm/events.cursor   — last exported event id
  var/gm/events.jsonl    — the exported stream
"""
from __future__ import annotations

import argparse
import json
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
STATE_DIR = ROOT / "var" / "gm"
CURSOR_FILE = STATE_DIR / "events.cursor"
OUT_FILE = STATE_DIR / "events.jsonl"

COLUMNS = ["id", "ts", "v", "event_type", "player_guid", "creature_entry",
           "map", "zone", "x", "y", "z", "payload"]
INT_COLS = {"id", "v", "player_guid", "creature_entry", "map", "zone"}
FLOAT_COLS = {"x", "y", "z"}


def query(sql: str) -> list[list[str]]:
    proc = subprocess.run(
        ["docker", "exec", "ac-database", "mysql", "-uroot", "-ppassword",
         "-N", "--batch", "-e", sql, "acore_characters"],
        capture_output=True, text=True, check=True)
    rows = []
    for line in proc.stdout.splitlines():
        if line:
            rows.append(line.split("\t"))
    return rows


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--tail", type=int, default=0,
                        help="print the last N exported events after export")
    args = parser.parse_args()

    STATE_DIR.mkdir(parents=True, exist_ok=True)
    cursor = 0
    if CURSOR_FILE.exists():
        cursor = int(CURSOR_FILE.read_text().strip() or 0)

    rows = query(
        "SELECT {} FROM character_morphdeck_events WHERE id > {} ORDER BY id"
        .format(", ".join(COLUMNS), cursor))

    exported = 0
    with OUT_FILE.open("a", encoding="utf-8") as out:
        for row in rows:
            event = {}
            for key, value in zip(COLUMNS, row):
                if key in INT_COLS:
                    event[key] = int(value)
                elif key in FLOAT_COLS:
                    event[key] = float(value)
                elif key == "payload":
                    try:
                        event[key] = json.loads(value)
                    except json.JSONDecodeError:
                        event[key] = value
                else:
                    event[key] = value
            out.write(json.dumps(event, separators=(",", ":")) + "\n")
            cursor = event["id"]
            exported += 1

    CURSOR_FILE.write_text(str(cursor) + "\n")
    print(f"exported {exported} new event(s); cursor={cursor}; out={OUT_FILE}")

    if args.tail and OUT_FILE.exists():
        lines = OUT_FILE.read_text().splitlines()[-args.tail:]
        for line in lines:
            print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
