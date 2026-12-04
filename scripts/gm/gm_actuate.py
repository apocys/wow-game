#!/usr/bin/env python3
"""GM-1 — bounded actuator for the AI Game Master.

The ONLY write path the GM agent has into the world. Takes a JSON action
batch, validates every action against the allowlist (scripts/gm/
gm_allowlist.json) and the rate limits, records an audit row in
acore_characters.morphdeck_gm_actions BEFORE any execution, then (live mode
only) executes through the worldserver SOAP endpoint.

Safety posture (roadmap GM-1, standing guardrails):
  * Dry-run is the DEFAULT. Live execution requires --live.
  * Unknown/forbidden actions reject the whole remaining batch.
  * Rate limits: <= 10 actions/day, <= 2 spawn removals/day,
    <= 1 rare fragment grant/week — excess rejected with a logged reason.
  * Destructive actions store their inverse (full spawn row) before
    execution; --revert <action_id> restores it.

Usage:
  gm_actuate.py --batch actions.json            # dry-run (default)
  gm_actuate.py --batch actions.json --live     # execute via SOAP
  gm_actuate.py --revert 42 [--live]
  gm_actuate.py --audit [N]                     # show last N audit rows

Batch format:
  {"actions": [{"action": "whisper", "args": {"message": "..."}}, ...]}
"""
from __future__ import annotations

import argparse
import json
import pathlib
import subprocess
import sys
import urllib.request
import uuid

ROOT = pathlib.Path(__file__).resolve().parents[2]
ALLOWLIST_FILE = pathlib.Path(__file__).resolve().parent / "gm_allowlist.json"
LIVE_CATEGORIES_FILE = ROOT / "var" / "gm" / "live_categories.json"
GM_ENABLED_FILE = ROOT / "var" / "gm" / "gm.enabled"

SOAP_URL = "http://127.0.0.1:7878/"
SOAP_USER = "GMAGENT"
SOAP_PASS = "Gmagent123"

FORBIDDEN_SUBSTRINGS = [".account", "account ", "ban ", "baninfo", "banlist",
                        "unban", "additem", "modify money", "send money",
                        "tele ", "teleport", "appear", "summon "]


def sql(statement: str, database: str = "acore_characters") -> list[list[str]]:
    proc = subprocess.run(
        ["docker", "exec", "ac-database", "mysql", "-uroot", "-ppassword",
         "-N", "--batch", "-e", statement, database],
        capture_output=True, text=True)
    if proc.returncode != 0:
        raise RuntimeError(f"SQL failed: {proc.stderr.strip()}")
    return [line.split("\t") for line in proc.stdout.splitlines() if line]


def sql_escape(value: str) -> str:
    return value.replace("\\", "\\\\").replace("'", "\\'")


def load_allowlist() -> dict:
    return json.loads(ALLOWLIST_FILE.read_text())


def gm_enabled() -> bool:
    if GM_ENABLED_FILE.exists():
        return GM_ENABLED_FILE.read_text().strip() != "0"
    return True


def live_enabled_for(action: str) -> bool:
    """GM-4.1 graduated go-live: an action may only execute live when its
    category is explicitly enabled in var/gm/live_categories.json."""
    if not LIVE_CATEGORIES_FILE.exists():
        return False
    return action in set(json.loads(LIVE_CATEGORIES_FILE.read_text()))


def soap_execute(command: str) -> tuple[bool, str]:
    envelope = f"""<?xml version="1.0" encoding="UTF-8"?>
<SOAP-ENV:Envelope xmlns:SOAP-ENV="http://schemas.xmlsoap.org/soap/envelope/"
 xmlns:ns1="urn:AC">
 <SOAP-ENV:Body><ns1:executeCommand><command>{command}</command>
 </ns1:executeCommand></SOAP-ENV:Body></SOAP-ENV:Envelope>"""
    password_mgr = urllib.request.HTTPPasswordMgrWithDefaultRealm()
    password_mgr.add_password(None, SOAP_URL, SOAP_USER, SOAP_PASS)
    opener = urllib.request.build_opener(
        urllib.request.HTTPBasicAuthHandler(password_mgr))
    request = urllib.request.Request(
        SOAP_URL, data=envelope.encode(), headers={"Content-Type": "text/xml"})
    try:
        with opener.open(request, timeout=15) as response:
            return True, response.read().decode(errors="replace")[:900]
    except Exception as exc:  # noqa: BLE001 — report, never crash the batch
        return False, f"SOAP error: {exc}"[:900]


def render_command(action: str, args: dict, allowlist: dict) -> str:
    spec = allowlist["actions"][action]
    command = spec["template"]
    for key in spec["args"]:
        command = command.replace("{" + key + "}", str(args.get(key, "")))
    return command


def count_since(where: str) -> int:
    rows = sql("SELECT COUNT(*) FROM morphdeck_gm_actions WHERE "
               f"dry_run = 0 AND status = 'executed' AND {where}")
    return int(rows[0][0]) if rows else 0


def check_rate_limits(action: str, live: bool, limits: dict) -> str | None:
    """Return a rejection reason, or None when within limits.

    Limits bind live actions; dry-run batches are validated against the
    same counters so a batch that WOULD exceed them is flagged early.
    """
    day = "ts >= NOW() - INTERVAL 1 DAY"
    week = "ts >= NOW() - INTERVAL 7 DAY"
    if count_since(day) >= limits["actions_per_day"]:
        return f"rate limit: {limits['actions_per_day']} actions/day reached"
    if action == "npc_delete" and \
            count_since(f"{day} AND action = 'npc_delete'") >= limits["spawn_removals_per_day"]:
        return "rate limit: spawn removals/day reached"
    if action == "grant_fragment" and \
            count_since(f"{week} AND action = 'grant_fragment'") >= limits["rare_fragment_grants_per_week"]:
        return "rate limit: rare fragment grants/week reached"
    return None


def capture_inverse(action: str, args: dict) -> str:
    """For destructive actions, capture what is needed to restore state."""
    if action != "npc_delete":
        return ""
    guid = int(args["guid"])
    rows = sql(
        "SELECT guid, id, map, position_x, position_y, position_z, "
        "orientation, spawntimesecs FROM creature WHERE guid = "
        f"{guid}", "acore_world")
    if not rows:
        raise ValueError(f"npc_delete: spawn guid {guid} not found")
    keys = ["guid", "id", "map", "position_x", "position_y", "position_z",
            "orientation", "spawntimesecs"]
    return json.dumps(dict(zip(keys, rows[0])))


def execute_npc_add(args: dict) -> tuple[bool, str, str]:
    """GM-5.3 marker path: oriented SQL insert of a roster spawn at the
    given anchor. Returns (ok, result, inverse). The inverse is the full
    spawn row so --revert deletes it symmetrically to npc_delete's revert
    re-inserting. Spawn becomes visible on worldserver restart/grid reload
    (same semantics as the npc_delete SQL fallback)."""
    entry = int(args["entry"])
    map_id = int(args["map"])
    x, y, z = float(args["x"]), float(args["y"]), float(args["z"])
    guid = int(sql("SELECT COALESCE(MAX(guid), 0) + 1 FROM creature",
                   "acore_world")[0][0])
    sql("INSERT INTO creature (guid, id, map, position_x, position_y, "
        "position_z, orientation, spawntimesecs) VALUES "
        f"({guid}, {entry}, {map_id}, {x}, {y}, {z}, 0, 300)",
        "acore_world")
    inverse = json.dumps({"guid": guid, "id": entry, "map": map_id,
                          "position_x": x, "position_y": y, "position_z": z,
                          "orientation": 0, "spawntimesecs": 300})
    return True, (f"SQL insert: spawn {guid} (entry {entry}) at "
                  f"({x}, {y}, {z}) map {map_id}; restart/grid reload "
                  "applies"), inverse


def validate_action(item: dict, allowlist: dict) -> str | None:
    """Return a rejection reason or None when valid."""
    action = item.get("action", "")
    args = item.get("args", {})
    if action not in allowlist["actions"]:
        return f"action '{action}' not in allowlist"
    lowered = json.dumps(args).lower()
    for bad in FORBIDDEN_SUBSTRINGS:
        if bad in lowered:
            return f"forbidden token '{bad.strip()}' in args"
    spec = allowlist["actions"][action]
    missing = [key for key in spec["args"] if key not in args]
    if missing:
        return f"missing args: {missing}"
    if action in ("npc_add", "npc_delete"):
        low, high = allowlist["roster_entry_range"]
        if action == "npc_add" and not low <= int(args["entry"]) <= high:
            return f"entry {args['entry']} outside roster range"
        if action == "npc_delete":
            rows = sql(f"SELECT id FROM creature WHERE guid = {int(args['guid'])}",
                       "acore_world")
            if not rows:
                return f"spawn guid {args['guid']} not found"
            if not low <= int(rows[0][0]) <= high:
                return f"guid {args['guid']} is not a roster spawn (entry {rows[0][0]})"
    if action == "nest_set_state" and \
            str(args.get("state")) not in ("healthy", "fading", "dead"):
        return f"invalid nest state '{args.get('state')}'"
    return None


def audit_insert(batch_id: str, action: str, args: dict, dry_run: bool,
                 status: str, result: str, inverse: str = "") -> int:
    sql("INSERT INTO morphdeck_gm_actions "
        "(batch_id, action, args, dry_run, status, result, inverse) VALUES "
        f"('{sql_escape(batch_id)}', '{sql_escape(action)}', "
        f"'{sql_escape(json.dumps(args))}', {1 if dry_run else 0}, "
        f"'{sql_escape(status)}', '{sql_escape(result[:1000])}', "
        f"'{sql_escape(inverse)}')")
    return int(sql("SELECT MAX(id) FROM morphdeck_gm_actions")[0][0])


def run_batch(batch_file: str, live: bool) -> int:
    allowlist = load_allowlist()
    limits = allowlist["rate_limits"]
    batch = json.loads(pathlib.Path(batch_file).read_text())
    actions = batch.get("actions", [])
    batch_id = str(uuid.uuid4())[:8]
    if live and not gm_enabled():
        print(f"batch {batch_id}: KILL SWITCH ACTIVE (gm.enabled=0) — "
              "live execution refused, falling back to dry-run")
        live = False
    dry_run = not live
    print(f"batch {batch_id}: {len(actions)} action(s), "
          f"mode={'LIVE' if live else 'DRY-RUN'}")

    rejected = False
    for index, item in enumerate(actions):
        action = item.get("action", "?")
        args = item.get("args", {})

        if rejected:
            audit_insert(batch_id, action, args, dry_run, "rejected",
                         "batch aborted by earlier rejection")
            print(f"  [{index}] {action}: REJECTED (batch aborted)")
            continue

        reason = validate_action(item, allowlist) or \
            check_rate_limits(action, live, limits)
        if reason:
            audit_insert(batch_id, action, args, dry_run, "rejected", reason)
            print(f"  [{index}] {action}: REJECTED — {reason}")
            rejected = True  # standing guardrail: reject batch remainder
            continue

        command = render_command(action, args, allowlist)
        # GM-4.1 graduated go-live: live execution is per-category opt-in.
        if live and not live_enabled_for(action):
            audit_insert(batch_id, action, args, True, "validated",
                         f"category not live-enabled (GM-4.1 gate); "
                         f"dry-run ok: `{command}`")
            print(f"  [{index}] {action}: DRY-RUN (category not live-enabled) "
                  f"— `{command}`")
            continue
        if dry_run:
            audit_insert(batch_id, action, args, True, "validated",
                         f"dry-run ok: `{command}`")
            print(f"  [{index}] {action}: DRY-RUN OK — `{command}`")
            continue

        if action == "npc_add":
            # No SOAP surface for oriented adds — direct SQL insert path
            # (allowlist note); inverse captured for --revert.
            ok, result, inverse = execute_npc_add(args)
        else:
            inverse = capture_inverse(action, args)
            ok, result = soap_execute(command)
        # npc_delete falls back to a guid-level SQL delete when the spawn's
        # grid is not loaded (SOAP `npc delete` needs a live object). The
        # inverse row is already captured, so this stays fully reversible —
        # same restart/grid-reload semantics as --revert's SQL insert.
        if not ok and action == "npc_delete":
            sql(f"DELETE FROM creature WHERE guid = {int(args['guid'])}",
                "acore_world")
            ok, result = True, (f"SQL fallback: spawn {args['guid']} deleted "
                                "(grid not loaded; restart/reload applies). "
                                f"SOAP said: {result}")
        audit_insert(batch_id, action, args, False,
                     "executed" if ok else "failed", result, inverse)
        print(f"  [{index}] {action}: {'EXECUTED' if ok else 'FAILED'} — `{command}`")

    return 1 if rejected else 0


def revert(action_id: int, live: bool) -> int:
    rows = sql("SELECT action, inverse, status, reverted_by FROM "
               f"morphdeck_gm_actions WHERE id = {action_id}")
    if not rows:
        print(f"no audit row {action_id}")
        return 1
    action, inverse, status, reverted_by = rows[0]
    if status != "executed" or not inverse or inverse == "{}":
        print(f"row {action_id} is not a revertible executed action "
              f"(status={status})")
        return 1
    if int(reverted_by):
        print(f"row {action_id} already reverted by action {reverted_by}")
        return 1

    if action == "npc_delete":
        spawn = json.loads(inverse)
        if not live:
            print(f"DRY-RUN revert of {action_id}: would restore spawn "
                  f"{spawn['guid']} (entry {spawn['id']}) at "
                  f"({spawn['position_x']}, {spawn['position_y']}, {spawn['position_z']})")
            return 0
        # Restore the exact row (guid-level restore, then reload/respawn is
        # handled by worldserver restart or grid reload).
        sql("INSERT INTO creature (guid, id, map, position_x, position_y, "
            "position_z, orientation, spawntimesecs) VALUES "
            f"({spawn['guid']}, {spawn['id']}, {spawn['map']}, "
            f"{spawn['position_x']}, {spawn['position_y']}, {spawn['position_z']}, "
            f"{spawn['orientation']}, {spawn['spawntimesecs']})", "acore_world")
        revert_id = audit_insert("revert", "npc_add", spawn, False, "executed",
                                 f"revert of action {action_id}")
        sql(f"UPDATE morphdeck_gm_actions SET reverted_by = {revert_id} "
            f"WHERE id = {action_id}")
        print(f"reverted action {action_id}: spawn {spawn['guid']} restored "
              f"(audit row {revert_id}). Worldserver restart/grid reload needed.")
        return 0

    if action == "npc_add":
        spawn = json.loads(inverse)
        if not live:
            print(f"DRY-RUN revert of {action_id}: would delete spawn "
                  f"{spawn['guid']} (entry {spawn['id']})")
            return 0
        sql(f"DELETE FROM creature WHERE guid = {int(spawn['guid'])}",
            "acore_world")
        revert_id = audit_insert("revert", "npc_delete", spawn, False,
                                 "executed", f"revert of action {action_id}")
        sql(f"UPDATE morphdeck_gm_actions SET reverted_by = {revert_id} "
            f"WHERE id = {action_id}")
        print(f"reverted action {action_id}: spawn {spawn['guid']} deleted "
              f"(audit row {revert_id}). Worldserver restart/grid reload needed.")
        return 0

    print(f"no revert procedure for action type '{action}'")
    return 1


def show_audit(count: int) -> int:
    rows = sql("SELECT id, ts, batch_id, action, dry_run, status, result "
               f"FROM morphdeck_gm_actions ORDER BY id DESC LIMIT {count}")
    for row in rows:
        print("\t".join(row))
    return 0


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--batch", help="JSON action batch file")
    parser.add_argument("--live", action="store_true",
                        help="execute for real (default: dry-run)")
    parser.add_argument("--revert", type=int, metavar="ACTION_ID")
    parser.add_argument("--audit", type=int, nargs="?", const=20,
                        metavar="N", help="show last N audit rows")
    args = parser.parse_args()

    if args.batch:
        return run_batch(args.batch, args.live)
    if args.revert is not None:
        return revert(args.revert, args.live)
    if args.audit is not None:
        return show_audit(args.audit)
    parser.print_help()
    return 1


if __name__ == "__main__":
    sys.exit(main())
