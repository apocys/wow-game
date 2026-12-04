#!/usr/bin/env python3
"""GM-3.3/GM-3.4 — the daily GM tick: observe, judge, propose.

One tick = read the observation window, apply judgment rules v1, write a
journal memo (evidence/gm/gm-3/journal/YYYY-MM-DD.md) and emit an action
batch validated through gm_actuate.py (dry-run by default; GM-4 graduated
go-live is controlled by var/gm/live_categories.json — see --live).

Judgment rules v1 (roadmap GM-3.4):
  a. Nest at 0 live spawns AND kill-heavy window ratio -> mark `fading`,
     plan spawn thinning consideration for adjacent over-farmed nests.
  b. Player with >= 5 preservation absorbs streak (no roster kills in
     between) -> plan one minor fragment grant (rate-capped).
  c. Nest untouched for >= 7 days -> plan one lure whisper.

Safety posture:
  * Kill switch (var/gm/gm.enabled == 0) skips the tick entirely and logs
    the skip to var/gm/tick.log — evidence for GM-3 AC5.
  * The tick only PROPOSES; gm_actuate.py enforces allowlist + rate limits.
  * --live only forwards categories enabled in var/gm/live_categories.json
    (GM-4.1 graduated go-live); everything else stays dry-run.

Usage:
  gm_tick.py                 # dry-run tick, journal + batch
  gm_tick.py --date 2026-07-26   # override tick date (testing/backfill)
  gm_tick.py --live          # execute enabled categories live (GM-4)
"""
from __future__ import annotations

import argparse
import datetime as dt
import json
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
STATE_DIR = ROOT / "var" / "gm"
ENABLED_FILE = STATE_DIR / "gm.enabled"
TICK_CURSOR = STATE_DIR / "tick.cursor"
TICK_LOG = STATE_DIR / "tick.log"
LIVE_CATEGORIES_FILE = STATE_DIR / "live_categories.json"
JOURNAL_DIR = ROOT / "docs/morphdeck-wowee/evidence/gm/gm-3/journal"
BATCH_DIR = STATE_DIR / "batches"
ACTUATE = ROOT / "scripts/gm/gm_actuate.py"

ABSORB_STREAK_MIN = 5
UNTOUCHED_DAYS = 7
KILL_HEAVY_RATIO = 1.0  # kills >= absorbs in window => kill-heavy


def sql(statement: str, database: str = "acore_characters") -> list[list[str]]:
    proc = subprocess.run(
        ["docker", "exec", "ac-database", "mysql", "-uroot", "-ppassword",
         "-N", "--batch", "-e", statement, database],
        capture_output=True, text=True)
    if proc.returncode != 0:
        raise RuntimeError(f"SQL failed: {proc.stderr.strip()}")
    return [line.split("\t") for line in proc.stdout.splitlines() if line]


def log(line: str) -> None:
    STATE_DIR.mkdir(parents=True, exist_ok=True)
    stamp = dt.datetime.now().isoformat(timespec="seconds")
    with TICK_LOG.open("a") as fh:
        fh.write(f"{stamp} {line}\n")
    print(line)


def live_categories() -> set[str]:
    if LIVE_CATEGORIES_FILE.exists():
        return set(json.loads(LIVE_CATEGORIES_FILE.read_text()))
    return set()


# --- observation -----------------------------------------------------------

def observe(cursor: int) -> dict:
    events = sql(
        "SELECT id, ts, event_type, player_guid, creature_entry, zone, payload "
        f"FROM character_morphdeck_events WHERE id > {cursor} ORDER BY id")

    nests = []
    for nest_id, family, state, entries in sql(
            "SELECT nest_id, family, state, entries FROM morphdeck_nests "
            "ORDER BY nest_id"):
        entry_list = [e for e in entries.split(",") if e]
        expected = len(entry_list)
        live = int(sql("SELECT COUNT(*) FROM creature WHERE id IN "
                       f"({entries})", "acore_world")[0][0]) if entry_list else 0
        # last event touching any of this nest's entries
        touched = sql(
            "SELECT MAX(ts) FROM character_morphdeck_events WHERE "
            f"creature_entry IN ({entries}) AND event_type IN "
            "('ABSORB_SUCCESS','ABSORB_FAIL','CREATURE_KILL')") if entry_list else []
        last_touch = touched[0][0] if touched and touched[0][0] != "NULL" else None
        nests.append({"nest_id": nest_id, "family": family, "state": state,
                      "entries": entry_list, "expected": expected,
                      "live": live, "last_touch": last_touch})

    # per-player window stats + streak detection (ordered event walk)
    players: dict[str, dict] = {}
    for pid, etype in sql(
            "SELECT player_guid, event_type FROM character_morphdeck_events "
            "WHERE ts >= NOW() - INTERVAL 7 DAY AND player_guid > 0 AND "
            "event_type IN ('ABSORB_SUCCESS','ABSORB_FAIL','CREATURE_KILL') "
            "ORDER BY id"):
        stats = players.setdefault(pid, {"absorbs": 0, "kills": 0, "streak": 0,
                                         "best_streak": 0})
        if etype == "ABSORB_SUCCESS":
            stats["absorbs"] += 1
            stats["streak"] += 1
            stats["best_streak"] = max(stats["best_streak"], stats["streak"])
        else:
            stats["kills"] += 1
            stats["streak"] = 0
    return {"events": events, "nests": nests, "players": players}


# --- judgment --------------------------------------------------------------

def judge(obs: dict, granted_this_tick: set[str]) -> tuple[list[dict], list[str]]:
    """Apply rules v1. Returns (actions, reasoning lines)."""
    actions: list[dict] = []
    notes: list[str] = []

    # Rule (a): nest farmed to zero + kill-heavy window
    window_kills = sum(p["kills"] for p in obs["players"].values())
    window_absorbs = sum(p["absorbs"] for p in obs["players"].values())
    kill_heavy = window_absorbs == 0 and window_kills > 0 or (
        window_absorbs > 0 and window_kills / max(window_absorbs, 1) >= KILL_HEAVY_RATIO)
    for nest in obs["nests"]:
        if nest["live"] == 0 and nest["expected"] > 0 and \
                nest["state"] == "healthy" and kill_heavy:
            # cite event ids touching this nest
            ids = [e[0] for e in obs["events"]
                   if e[4] in nest["entries"] and e[2] in
                   ("CREATURE_KILL", "ABSORB_FAIL")]
            notes.append(
                f"RULE-A: nest {nest['nest_id']} ({nest['family']}) is at "
                f"0/{nest['expected']} live with a kill-heavy window "
                f"(kills={window_kills}, absorbs={window_absorbs}); "
                f"citing events {','.join(ids) or 'window-level'} -> "
                "mark fading.")
            actions.append({"action": "nest_set_state",
                            "args": {"nest_id": nest["nest_id"],
                                     "state": "fading"}})

    # Rule (b): preservation streak -> minor grant (max one per tick)
    for pid, stats in sorted(obs["players"].items()):
        if stats["best_streak"] >= ABSORB_STREAK_MIN and not granted_this_tick:
            name_rows = sql(f"SELECT name FROM characters WHERE guid = {pid}")
            if not name_rows:
                continue
            name = name_rows[0][0]
            notes.append(
                f"RULE-B: player {name} (guid {pid}) holds a preservation "
                f"streak of {stats['best_streak']} absorbs "
                f"(window absorbs={stats['absorbs']}, kills={stats['kills']}) "
                "-> propose one capped fragment grant.")
            actions.append({"action": "grant_fragment",
                            "args": {"character": name}})
            granted_this_tick.add(pid)

    # Rule (c): untouched nest for >= 7 days -> one lure whisper (max one)
    lured = False
    for nest in obs["nests"]:
        if lured or nest["state"] != "healthy" or nest["expected"] == 0:
            continue
        untouched = nest["last_touch"] is None or (
            dt.datetime.now() - dt.datetime.fromisoformat(nest["last_touch"])
        ).days >= UNTOUCHED_DAYS
        if untouched and nest["nest_id"] not in ("nursery_hub", "primordia_vault"):
            notes.append(
                f"RULE-C: nest {nest['nest_id']} ({nest['family']}) untouched "
                f"for >= {UNTOUCHED_DAYS} days (last_touch="
                f"{nest['last_touch']}) -> propose one lure whisper.")
            actions.append({"action": "whisper", "args": {"message":
                f"The {nest['family'].lower()} dens have gone quiet. "
                "The Nursery remembers when they sang."}})
            lured = True

    return actions, notes


# --- journal + batch -------------------------------------------------------

def write_journal(date: str, obs: dict, actions: list[dict],
                  notes: list[str], batch_result: str) -> pathlib.Path:
    JOURNAL_DIR.mkdir(parents=True, exist_ok=True)
    path = JOURNAL_DIR / f"{date}.md"
    attention = [n for n in obs["nests"]
                 if n["live"] < n["expected"] or n["state"] != "healthy"]
    lines = [
        f"# GM journal — {date}",
        "",
        "*The Nursery's Memory, observing.*",
        "",
        "## What I saw",
        f"- {len(obs['events'])} new firehose events this window.",
        f"- {len(obs['nests'])} nests; "
        f"{len(attention)} need attention: "
        + (", ".join(f"{n['nest_id']} ({n['live']}/{n['expected']}, {n['state']})"
                     for n in attention) or "none"),
        f"- {len(obs['players'])} active players in the 7-day window.",
        "",
        "## What I conclude",
    ]
    lines += [f"- {note}" for note in notes] or ["- Nothing warrants action; a quiet day in the Nursery."]
    lines += [
        "",
        "## What I propose",
        "```json",
        json.dumps({"actions": actions}, indent=2),
        "```",
        "",
        "## Actuator verdict",
        "```",
        batch_result.strip(),
        "```",
        "",
    ]
    path.write_text("\n".join(lines))
    return path


def run_tick(date: str, live: bool) -> int:
    STATE_DIR.mkdir(parents=True, exist_ok=True)
    BATCH_DIR.mkdir(parents=True, exist_ok=True)

    enabled = not (ENABLED_FILE.exists() and
                   ENABLED_FILE.read_text().strip() == "0")
    if not enabled:
        log(f"TICK {date}: SKIPPED — kill switch active (gm.enabled=0)")
        return 0

    cursor = int(TICK_CURSOR.read_text().strip() or 0) \
        if TICK_CURSOR.exists() else 0
    obs = observe(cursor)
    actions, notes = judge(obs, set())

    batch_result = "(no actions proposed — no batch submitted)"
    if actions:
        batch_file = BATCH_DIR / f"tick-{date}.json"
        batch_file.write_text(json.dumps({"actions": actions}, indent=2))
        cats = live_categories()
        run_live = live and all(a["action"] in cats for a in actions)
        cmd = [sys.executable, str(ACTUATE), "--batch", str(batch_file)]
        if run_live:
            cmd.append("--live")
        proc = subprocess.run(cmd, capture_output=True, text=True)
        batch_result = proc.stdout + proc.stderr
        if live and not run_live:
            batch_result += ("\n(live requested but at least one action's "
                             "category is not enabled in live_categories.json "
                             "— whole batch kept dry-run: GM-4.1 gate)")

    journal = write_journal(date, obs, actions, notes, batch_result)
    if obs["events"]:
        TICK_CURSOR.write_text(obs["events"][-1][0] + "\n")
    log(f"TICK {date}: OK — {len(obs['events'])} events, "
        f"{len(actions)} action(s) proposed, journal={journal.relative_to(ROOT)}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--date", default=dt.date.today().isoformat())
    parser.add_argument("--live", action="store_true",
                        help="execute categories enabled in "
                             "var/gm/live_categories.json (GM-4)")
    args = parser.parse_args()
    return run_tick(args.date, args.live)


if __name__ == "__main__":
    sys.exit(main())
