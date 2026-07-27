#!/usr/bin/env python3
"""GM-4.2/GM-4.3 — the nest fading pipeline: healthy → fading → dead,
plus the restoration path back to healthy.

Runs after the daily tick (or standalone). All world writes go through
gm_actuate.py batches — this script only OBSERVES state_since / firehose
evidence and PROPOSES transitions; the actuator enforces allowlist, rate
limits, the GM-4.1 per-category live gate and the kill switch.

Pipeline rules (roadmap GM-4.2):
  * fading → dead: a nest that has been `fading` for >= FADING_WARNING_DAYS
    real days with NO preservation play (zero ABSORB_SUCCESS on its entries
    since state_since) dies. Its remaining live spawns are removed via
    `npc_delete` (inverse captured per spawn — fully reversible) and a zone
    announce marks the loss.
  * fading → healthy (restoration): >= HEAL_ABSORBS successful absorbs on
    the nest's entries since state_since heal it. Any spawns removed while
    it faded are restored via `gm_actuate.py --revert` of their audit rows,
    and a celebratory whisper fires (GM-5.4 payoff).
  * dead → (restoration path): same HEAL_ABSORBS rule applies — sustained
    preservation play near the dead nest revives it to `healthy`.
  * healthy → fading is a JUDGMENT call and stays in gm_tick.py (rule A);
    this script owns only the mechanical consequences after that call.

Warning cue (GM-5.3): every healthy→fading transition proposed by the tick
is expected to be accompanied by a zone announce; this script re-announces
a nest entering its LAST warning day so players get a final chance.

Scarcity (GM-4.3) is server-side C++: a dead nest blocks absorbs for the
whole family (morphdeck_absorb.h Verdict::FamilyFaded) — nothing to do
here beyond driving the state.

Usage:
  gm_lifecycle.py                 # dry-run: propose transitions
  gm_lifecycle.py --live          # execute via actuator (GM-4.1 gated)
  gm_lifecycle.py --date 2026-08-06   # override date (testing/backfill)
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
BATCH_DIR = STATE_DIR / "batches"
LOG_FILE = STATE_DIR / "lifecycle.log"
ACTUATE = ROOT / "scripts/gm/gm_actuate.py"

FADING_WARNING_DAYS = 3   # roadmap: warning window >= 3 real days
HEAL_ABSORBS = 3          # sustained preservation play threshold
MARKER_ENTRY = 900112     # "Fading Nest" wilting prop (GM-5.3 in-world cue)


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
    with LOG_FILE.open("a") as fh:
        fh.write(f"{stamp} {line}\n")
    print(line)


def absorbs_since(entries: list[str], since: str) -> int:
    if not entries:
        return 0
    rows = sql(
        "SELECT COUNT(*) FROM character_morphdeck_events WHERE "
        f"event_type = 'ABSORB_SUCCESS' AND creature_entry IN ({','.join(entries)}) "
        f"AND ts >= '{since}'")
    return int(rows[0][0]) if rows else 0


def live_spawns(entries: list[str]) -> list[list[str]]:
    """[guid, id] rows for the nest's remaining world spawns."""
    if not entries:
        return []
    return sql("SELECT guid, id FROM creature WHERE id IN "
               f"({','.join(entries)})", "acore_world")


def marker_guids(map_id: str, x: str, y: str, radius: str) -> list[str]:
    """Guids of GM-5.3 wilting-prop spawns already at this nest anchor."""
    r = max(float(radius), 8.0)
    rows = sql(f"SELECT guid FROM creature WHERE id = {MARKER_ENTRY} AND "
               f"map = {int(map_id)} AND "
               f"ABS(position_x - {float(x)}) <= {r} AND "
               f"ABS(position_y - {float(y)}) <= {r}", "acore_world")
    return [row[0] for row in rows]


def removed_spawn_audit_rows(entries: list[str]) -> list[str]:
    """Audit row ids of executed, un-reverted npc_delete actions whose
    stored inverse belongs to this nest's entries (restoration input)."""
    rows = sql("SELECT id, inverse FROM morphdeck_gm_actions WHERE "
               "action = 'npc_delete' AND status = 'executed' AND "
               "reverted_by = 0 AND inverse != ''")
    hits = []
    entry_set = set(entries)
    for audit_id, inverse in rows:
        try:
            if str(json.loads(inverse).get("id")) in entry_set:
                hits.append(audit_id)
        except (ValueError, AttributeError):
            continue
    return hits


def evaluate() -> tuple[list[dict], list[str], list[str]]:
    """Returns (actuator actions, revert audit ids, reasoning notes)."""
    actions: list[dict] = []
    reverts: list[str] = []
    notes: list[str] = []
    now = dt.datetime.now()

    for nest_id, family, state, state_since, entries, map_id, x, y, z, radius in sql(
            "SELECT nest_id, family, state, state_since, entries, "
            "map, x, y, z, radius FROM morphdeck_nests ORDER BY nest_id"):
        entry_list = [e for e in entries.split(",") if e]
        in_state_days = (now - dt.datetime.fromisoformat(state_since)).days
        heals = absorbs_since(entry_list, state_since)
        markers = marker_guids(map_id, x, y, radius)

        if state == "fading":
            if heals >= HEAL_ABSORBS:
                notes.append(
                    f"RESTORE: {nest_id} ({family}) fading with {heals} "
                    f"absorbs since {state_since} (>= {HEAL_ABSORBS}) -> "
                    "heal to healthy, restore removed spawns, celebrate.")
                actions.append({"action": "nest_set_state",
                                "args": {"nest_id": nest_id, "state": "healthy"}})
                reverts += removed_spawn_audit_rows(entry_list)
                for guid in markers:
                    actions.append({"action": "npc_delete",
                                    "args": {"guid": guid}})
                actions.append({"action": "whisper", "args": {"message":
                    f"The {family.lower()} nest breathes again. The Nursery "
                    "remembers what you preserved."}})
            elif in_state_days >= FADING_WARNING_DAYS:
                spawns = live_spawns(entry_list)
                notes.append(
                    f"DEATH: {nest_id} ({family}) fading {in_state_days}d "
                    f"(>= {FADING_WARNING_DAYS}) with {heals} absorbs -> "
                    f"mark dead, remove {len(spawns)} spawn(s), announce.")
                actions.append({"action": "nest_set_state",
                                "args": {"nest_id": nest_id, "state": "dead"}})
                for guid, _entry in spawns:
                    actions.append({"action": "npc_delete",
                                    "args": {"guid": guid}})
                for guid in markers:  # wilting prop goes with the nest
                    actions.append({"action": "npc_delete",
                                    "args": {"guid": guid}})
                actions.append({"action": "announce", "args": {"message":
                    f"A silence falls: the {family.lower()} nest has faded "
                    "from the world. Their essence no longer flows."}})
            elif in_state_days == FADING_WARNING_DAYS - 1:
                notes.append(
                    f"LAST-WARNING: {nest_id} ({family}) fading "
                    f"{in_state_days}d — final cue before death window.")
                actions.append({"action": "announce", "args": {"message":
                    f"The {family.lower()} nest grows dim. One more sun and "
                    "it is lost — preserve, do not destroy."}})

            # GM-5.3 in-world cue: a wilting prop stands at the anchor of
            # every fading nest. Idempotent — placed once, swept above on
            # any exit from `fading`.
            if heals < HEAL_ABSORBS and in_state_days < FADING_WARNING_DAYS \
                    and not markers:
                notes.append(
                    f"MARKER: {nest_id} ({family}) fading with no wilt prop "
                    f"at anchor -> npc_add entry {MARKER_ENTRY}.")
                actions.append({"action": "npc_add", "args": {
                    "entry": MARKER_ENTRY, "map": int(map_id),
                    "x": float(x), "y": float(y), "z": float(z)}})

        elif state == "dead" and heals >= HEAL_ABSORBS:
            notes.append(
                f"REVIVE: {nest_id} ({family}) dead with {heals} absorbs "
                f"since {state_since} -> restore to healthy + spawns back.")
            actions.append({"action": "nest_set_state",
                            "args": {"nest_id": nest_id, "state": "healthy"}})
            reverts += removed_spawn_audit_rows(entry_list)
            for guid in markers:  # sweep any lingering wilt prop
                actions.append({"action": "npc_delete",
                                "args": {"guid": guid}})
            actions.append({"action": "whisper", "args": {"message":
                f"Against all endings, the {family.lower()} nest returns. "
                "The Nursery sings."}})

        elif state == "dead":
            # Idempotent sweep: a dead nest must have zero live spawns.
            # Retries any removal that failed at transition time (e.g.
            # SOAP grid-not-loaded) — each attempt is audited.
            spawns = live_spawns(entry_list)
            if spawns:
                notes.append(
                    f"SWEEP: {nest_id} ({family}) is dead but {len(spawns)} "
                    "spawn(s) linger -> retry removal.")
                for guid, _entry in spawns:
                    actions.append({"action": "npc_delete",
                                    "args": {"guid": guid}})

    return actions, reverts, notes


def run(date: str, live: bool) -> int:
    if ENABLED_FILE.exists() and ENABLED_FILE.read_text().strip() == "0":
        log(f"LIFECYCLE {date}: SKIPPED — kill switch active (gm.enabled=0)")
        return 0

    actions, reverts, notes = evaluate()
    for note in notes:
        log(f"LIFECYCLE {date}: {note}")
    if not actions and not reverts:
        log(f"LIFECYCLE {date}: no transitions due")
        return 0

    rc = 0
    if actions:
        BATCH_DIR.mkdir(parents=True, exist_ok=True)
        batch_file = BATCH_DIR / f"lifecycle-{date}.json"
        batch_file.write_text(json.dumps({"actions": actions}, indent=2))
        cmd = [sys.executable, str(ACTUATE), "--batch", str(batch_file)]
        if live:
            cmd.append("--live")
        proc = subprocess.run(cmd, capture_output=True, text=True)
        log(f"LIFECYCLE {date}: batch {batch_file.name} "
            f"({'LIVE' if live else 'DRY-RUN'}) ->\n{proc.stdout}{proc.stderr}")
        rc = proc.returncode

    for audit_id in reverts:
        cmd = [sys.executable, str(ACTUATE), "--revert", audit_id]
        if live:
            cmd.append("--live")
        proc = subprocess.run(cmd, capture_output=True, text=True)
        log(f"LIFECYCLE {date}: revert {audit_id} "
            f"({'LIVE' if live else 'DRY-RUN'}) -> "
            f"{(proc.stdout + proc.stderr).strip()}")

    return rc


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--date", default=dt.date.today().isoformat())
    parser.add_argument("--live", action="store_true",
                        help="execute via actuator (GM-4.1 category gate "
                             "still applies inside gm_actuate.py)")
    args = parser.parse_args()
    return run(args.date, args.live)


if __name__ == "__main__":
    sys.exit(main())
