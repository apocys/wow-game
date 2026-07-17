#!/usr/bin/env python3
"""Stormbreak Arena — AC-13 automated acceptance suite (C22).

Runs the 25 acceptance assertions from STORMBREAK_PROGRESS.md §AC-13 and prints
the final success token (exit 0) only when every assertion passes; any failure is
reported loudly per assertion and the process exits nonzero. The token appears
nowhere in failing output.

Reuse-first by design: this runner asserts through the components the mission has
already proven, never a parallel implementation —

  * UNIT  — deterministic Google Test cases over the pure Stormbreak model headers
            (modules/mod-morphdeck/src/stormbreak/*.h). All are pure math: no world,
            no clock, no RNG, so every run is bit-identical.
  * LIVE  — fixed-string checks against live capture logs (real WoWee client /
            world_entry_probe sessions from cycles C10–C21), read from the
            git-committed HEAD blob (`git show HEAD:<path>`), never the working
            tree. Missing or uncommitted evidence is refused, and a working-tree
            copy that differs from the committed blob is refused too — a doctored
            log cannot satisfy an assertion.
  * PIN   — compile-time/data contract pins: exact literals that must be present in
            committed source/SQL (e.g. the Gale Arc damage table, the rival template's
            damage arithmetic), read from the HEAD blob under the same rules as LIVE.
            These catch silent constant drift.

Honesty contract: each assertion lists NOTE lines distinguishing what is automated
here from what remains a manual/live-client requirement (AC-14). The final OK token
covers the automated AC-13 surface only — it is NOT the mission's Definition of Done.

Usage:
  python scripts/morphdeck-wowee/stormbreak_acceptance.py [--unit-tests PATH]

  --unit-tests  path to the built Google Test binary
                (default: build/src/test/unit_tests, relative to the repo root)
"""

import argparse
import os
import re
import subprocess
import sys

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))

EV = "docs/morphdeck-wowee/evidence"
SRC = "modules/mod-morphdeck/src/stormbreak"
SQL_PHASE_A = "data/sql/updates/pending_db_world/2026_07_14_00_stormbreak_phase_a.sql"
SQL_PHASE_C = "data/sql/updates/pending_db_world/2026_07_15_00_stormbreak_phase_c_pve.sql"
SQL_C23_ROSTER = "data/sql/updates/pending_db_world/2026_07_17_00_stormbreak_c23_roster.sql"

# Committed live captures the assertions read (cycle that produced each in the name).
C10_EMBER = f"{EV}/stormbreak-phase-a/phase4-c10-ember-runtime.log"
C11_DEW_ROOT = f"{EV}/stormbreak-phase-a/phase4-c11-dew-root-runtime.log"
C13_PARITY = f"{EV}/stormbreak-phase-a/phase4-c13-ai-parity-runtime.log"
C18_LIVE_A2 = f"{EV}/stormbreak-phase-e/quality-remainder/phase5-c18-live-chat-received-a2.log"
C19_STORM = f"{EV}/stormbreak-phase-e/storm-production/phase5-c19-live-storm-run-a.log"
C19_RESUME = f"{EV}/stormbreak-phase-e/storm-production/phase5-c19-live-storm-reconnect-resume.log"
C20_VICTORY = f"{EV}/stormbreak-phase-e/match-resolution/phase5-c20-live-player-combat-victory-raw.log"
C20_DEFEAT = f"{EV}/stormbreak-phase-e/match-resolution/phase5-c20-live-player-combat-defeat-raw.log"
C20_NOINPUT = f"{EV}/stormbreak-phase-e/match-resolution/phase5-c20-live-noinput-autonomous-termination-raw.log"
C20_STALE = f"{EV}/stormbreak-phase-e/match-resolution/phase5-c20-stale-session-cleanup.log"
C21_RETAL = f"{EV}/stormbreak-phase-e/ac09-remainder/phase5-c21-live-retaliation-player-raw.log"
C23_LIVE = f"{EV}/stormbreak-phase-e/c23-profiles-roster/phase5-c23-live-roster-profiles-raw.log"

# live/pin check tuples: (relative path, fixed string, op, count) with op in {"min", "eq"}.
ASSERTIONS = [
    {
        "id": 1,
        "title": "Match creates one player slot and five named AI slots",
        "unit": [
            "StormbreakLedgerOwner.RegistrationMarksValidOwners",
            "StormbreakResolution.PlacementSequenceCountsDownToTheCrown",
            "StormbreakAbility.RivalNamesRosterContract",
            "StormbreakAbility.RivalEntriesRosterContract",
        ],
        "live": [
            (C18_LIVE_A2, "rivals=5|normals=12|elites=2|caches=5", "min", 1),
            (C20_VICTORY, "phase=POPULATION", "eq", 1),
            # C23 (AC-10): the five names as the LIVE CLIENT resolves them — the probe sends the
            # exact CMSG_CREATURE_QUERY the real client's per-entry name cache uses, and the
            # server answers each roster entry with its canonical name.
            (C23_LIVE, "CREATURE QUERY entry=900100 name='Brin'", "eq", 1),
            (C23_LIVE, "CREATURE QUERY entry=900107 name='Cinder'", "eq", 1),
            (C23_LIVE, "CREATURE QUERY entry=900108 name='Luma'", "eq", 1),
            (C23_LIVE, "CREATURE QUERY entry=900109 name='Moss'", "eq", 1),
            (C23_LIVE, "CREATURE QUERY entry=900110 name='Vale'", "eq", 1),
            # C23: one live spawn per roster entry at the shared 100-HP vitals — five DISTINCT
            # template entries in one match is what makes the five names client-visible.
            (C23_LIVE, "ROSTER CREATE entry=900100 hp=100", "eq", 1),
            (C23_LIVE, "ROSTER CREATE entry=900107 hp=100", "eq", 1),
            (C23_LIVE, "ROSTER CREATE entry=900108 hp=100", "eq", 1),
            (C23_LIVE, "ROSTER CREATE entry=900109 hp=100", "eq", 1),
            (C23_LIVE, "ROSTER CREATE entry=900110 hp=100", "eq", 1),
        ],
        "pin": [
            # C23 roster SQL: the four clone rows carry the shared rival vitals/melee fragments
            # byte-identically to the phase-A 'Brin' row (assertion 5 pins the phase-A side).
            # The modifier marker is the full VALUES fragment so the header commentary's own
            # mentions of 0.980392 don't count.
            (SQL_C23_ROSTER, "0.980392, 1, 1, 0, 0, 0, 1, 0, 0, 'stormbreak_rival'", "eq", 4),
            (SQL_C23_ROSTER, ", 30, 1, 0, 2.0, 2000, 2000,", "eq", 4),
            (SQL_C23_ROSTER, "'stormbreak_rival'", "min", 4),
        ],
        "notes": [
            "Named roster is server-authoritative AND client-visible (C23): Protocol::RivalNames"
            " and Protocol::RivalEntries are unit-pinned index-paired rosters; each slot summons"
            " its own template entry whose SQL name is the canonical name, so the client's"
            " per-entry query cache resolves Brin/Cinder/Luma/Moss/Vale live. SetName stays as"
            " the server-side belt for records/emotes/logs.",
        ],
    },
    {
        "id": 2,
        "title": "Countdown transitions exactly once",
        "live": [
            (C19_STORM, "phase=FIGHT", "eq", 1),
            (C20_VICTORY, "phase=FIGHT", "eq", 1),
            (C20_DEFEAT, "phase=FIGHT", "eq", 1),
            (C20_NOINPUT, "phase=FIGHT", "eq", 1),
        ],
        "pin": [
            (f"{SRC}/stormbreak_phase_a.cpp", "if (!IsCurrent(guid, generation))", "min", 1),
        ],
        "notes": [
            "Exactly one FIGHT per single-match capture is the machine-checkable countdown→match"
            " transition; the generation guard (IsCurrent) is the once-only authority. The 3-2-1"
            " numerals ride SendAreaTriggerMessage — visible in the C15/C16 framebuffers, not"
            " decodable by the headless probe.",
        ],
    },
    {
        "id": 3,
        "title": "Invalid entrant is rejected",
        "live": [
            (C20_STALE, "Stormbreak: not inside.", "min", 1),
            (C20_STALE, "reason=reconnect", "eq", 1),
        ],
        "pin": [
            (f"{SRC}/stormbreak_phase_a.cpp",
             '{ "enter", HandleEnter, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },',
             "eq", 1),
        ],
        "notes": [
            "Asserted: an out-of-match request is rejected safely (live), a stale arena session is"
            " audited and forfeited on reconnect (live), and a non-player/console session can never"
            " enter (compile-time contract). The fuller AC-03 invalid-entry matrix remains open"
            " under AC-03.",
        ],
    },
    {
        "id": 4,
        "title": "Duplicate entry is idempotent",
        "live": [
            (C19_RESUME, "Stormbreak: already inside.", "eq", 1),
            (C19_RESUME, "phase=FIGHT", "eq", 0),
            (C19_RESUME, "phase=SHRINK", "min", 1),
        ],
        "notes": [
            "A second `.stormbreak enter` mid-match is rejected without creating a second match:"
            " no new FIGHT is emitted and the ORIGINAL match's storm chain keeps flowing to the"
            " resumed session.",
        ],
    },
    {
        "id": 5,
        "title": "Basic attack damage/cooldown is authoritative",
        "live": [
            (C21_RETAL, "dmg=8", "min", 1),
            # C23 (AC-09): the PvE pack's corrected target profiles read live at spawn — every
            # Gustling-profile Marauder is EXACTLY 38 HP and every Craggleam-profile Warden
            # EXACTLY 110 HP (12 normals + 2 elites per match population).
            (C23_LIVE, "ROSTER CREATE entry=900103 hp=38", "eq", 12),
            (C23_LIVE, "ROSTER CREATE entry=900104 hp=110", "eq", 2),
        ],
        "pin": [
            (SQL_PHASE_A, "0.980392", "min", 1),
            (SQL_PHASE_A, ", 30, 1, 0, 2.0, 2000, 2000,", "eq", 1),
            # C23: the corrected pack HealthModifiers — ceil(102 * 0.372549) = 38 and
            # ceil(102 * 1.078431) = 110 under the classlevelstats BaseHealth <= 1 fallback
            # (the same live-proven arithmetic as the rival's 0.980392 -> 100).
            (SQL_PHASE_C, "0.372549", "min", 1),
            (SQL_PHASE_C, "1.078431", "min", 1),
        ],
        "notes": [
            "The rival's melee profile is entirely server data: DamageModifier 2.0 at the native"
            " 2000 ms swing gives 10.63–13.37, avg 12.0 per swing (arithmetic in the SQL header) —"
            " AC-05's 12-damage/0.55 s target adapted onto native combat cadence as the criterion"
            " allows (evidence-backed tuning, C20). The live dmg= stream is server-dealt; no"
            " client-side damage input exists. C23 closes the C20 pack-HP finding the same way:"
            " the AC-09 profiles are pure server data, live-read at spawn as exactly 38/110.",
        ],
    },
    {
        "id": 6,
        "title": "Shield absorbs before HP",
        "unit": [
            "StormbreakAbility.ShieldAbsorbArithmetic",
            "StormbreakAbility.DewguardAbsorbRankTable",
        ],
        "live": [
            (C13_PARITY, "phase=ABSORB", "min", 1),
        ],
    },
    {
        "id": 7,
        "title": "Same elimination cannot decrement twice",
        "unit": [
            "StormbreakResolution.DuplicateEliminationNeverDecrementsTwice",
        ],
        "live": [
            (C20_VICTORY, "phase=ELIM", "eq", 5),
        ],
        "notes": [
            "Five rivals, exactly five ELIM records in the live sweep — placements count down"
            " strictly once per slot.",
        ],
    },
    {
        "id": 8,
        "title": "XP thresholds and level cap are correct",
        "unit": [
            "StormbreakProgression.XpThresholdsAdvanceOneLevelAtATime",
            "StormbreakProgression.XpBelowThresholdDoesNotLevel",
            "StormbreakProgression.LargeGrantStopsAtLevelCap",
            "StormbreakProgression.XpSaturatesAtCeiling",
        ],
    },
    {
        "id": 9,
        "title": "Mending Mote caps at max HP",
        "unit": [
            "StormbreakCappedHeal.HealBelowMaxAddsAmount",
            "StormbreakCappedHeal.HealClampsToMax",
            "StormbreakCappedHeal.HealNeverWrapsPastCeiling",
        ],
        "live": [
            (C18_LIVE_A2, "phase=MOTE", "min", 1),
        ],
        "notes": [
            "The committed capture includes target=bot mote heals — the cap works for AI through"
            " the same CappedHeal authority.",
        ],
    },
    {
        "id": 10,
        "title": "Stormglass resets",
        "unit": [
            "StormbreakLedgerReset.ResetInvalidatesOutstandingTokensAndClearsTallies",
            "StormbreakLedgerClaim.StormglassSaturatesAtCeiling",
        ],
    },
    {
        "id": 11,
        "title": "Ability slot replacement is deterministic",
        "unit": [
            "StormbreakLoadout.ReplacementIsDeterministicAcrossRuns",
            "StormbreakLoadout.FullBoardNewFamilyReplacesLowestRank",
            "StormbreakLoadout.ReplacementTieBreaksByLowestIndex",
            "StormbreakAbility.EmberReplacesWeakestNotGaleArc",
        ],
    },
    {
        "id": 12,
        "title": "Rank caps at three",
        "unit": [
            "StormbreakLoadout.RankCapsAtThree",
        ],
    },
    {
        "id": 13,
        "title": "Gale Arc behavior matches server constants",
        "unit": [
            "StormbreakLoadout.GaleArcSeedMatchesRuntime",
            "StormbreakAbility.CooldownMsPerFamily",
        ],
        "pin": [
            (f"{SRC}/stormbreak_phase_a.cpp", "GaleArcDamageByRank = {{ 24, 36, 48 }}", "eq", 1),
            (f"{SRC}/stormbreak_phase_a.cpp", "GaleArcRange = 8.0f", "eq", 1),
            (f"{SRC}/stormbreak_phase_a.cpp", "GaleArcKnockback = 4.0f", "eq", 1),
        ],
    },
    {
        "id": 14,
        "title": "Ember Bloom burn duration/ticks clean up",
        "unit": [
            "StormbreakAbility.BurnTotalsMatchAc07",
            "StormbreakAbility.EffectFitsInsideCooldown",
        ],
        "live": [
            (C10_EMBER, "phase=BURN", "min", 3),
        ],
    },
    {
        "id": 15,
        "title": "Dewguard expires and cleans up",
        "unit": [
            "StormbreakAbility.DewguardAbsorbRankTable",
            "StormbreakAbility.EffectFitsInsideCooldown",
        ],
        "live": [
            (C11_DEW_ROOT, "phase=DEWEND", "min", 1),
        ],
    },
    {
        "id": 16,
        "title": "Rootsnare slow expires and cleans up",
        "unit": [
            "StormbreakAbility.RootsnareDurationRankTable",
            "StormbreakAbility.TeardownRestoresNormalRunSpeedUnconditionally",
        ],
        "live": [
            (C11_DEW_ROOT, "phase=ROOTEND", "min", 1),
        ],
    },
    {
        "id": 17,
        "title": "Reward ownership rejects invalid owners",
        "unit": [
            "StormbreakLedgerClaim.InvalidOwnerRejectedWithNoMutation",
            "StormbreakLedgerOwner.OutOfRangeSlotIsNeverValidOrRegistrable",
            "StormbreakAttribution.UnownedSlotIsRejectedByLedgerAsInvalidOwner",
        ],
    },
    {
        "id": 18,
        "title": "Cache/reward retry does not duplicate",
        "unit": [
            "StormbreakLedgerClaim.DuplicateTokenNeverPaysTwice",
            "StormbreakLedgerClaim.RepeatedClaimsOfSameTokenGrantOnlyOnce",
            "StormbreakReward.RolledRewardClaimsExactlyOnce",
            "StormbreakReward.RollIsDeterministicPerSeedAndToken",
        ],
    },
    {
        "id": 19,
        "title": "Inside contestant takes no storm damage",
        "unit": [
            "StormbreakStorm.DamageTableAndEscalation",
            "StormbreakStorm.LandmarkFootprintsStayInsideAPhase",
        ],
        "notes": [
            "Grace deals nothing anywhere; shrink phases never bite inside the ring; exactly ON"
            " the boundary is inside (strict dist² > r²) — all unit-pinned against the shipped"
            " production constants (no test override exists by design).",
        ],
    },
    {
        "id": 20,
        "title": "Outside contestant takes configured storm damage",
        "unit": [
            "StormbreakStorm.DamageTableAndEscalation",
        ],
        "live": [
            (C19_STORM, "dmg=756", "min", 1),
        ],
        "notes": [
            "dmg=756 is exactly 2% of the rivals' 37,800 max — the phase-1 table value,"
            " server-dealt (AISTORM stream). The player-side burn was live-proven in C18"
            " (15 ticks + outside-danger frames); the probe cannot decode the player's"
            " area-trigger line, so the rival stream is the machine-checkable one.",
        ],
    },
    {
        "id": 21,
        "title": "AI escape has priority outside safety",
        "unit": [
            "StormbreakStorm.EscapePriorityOutranksEverything",
            "StormbreakStorm.EscapeTargetLandsInsideTheRing",
        ],
        "live": [
            (C19_STORM, "phase=AIESCAPE", "min", 1),
        ],
    },
    {
        "id": 22,
        "title": "No-input match terminates",
        "unit": [
            "StormbreakStorm.DamageTableAndEscalation",
        ],
        "live": [
            (C20_NOINPUT, "phase=VICTORY", "min", 1),
            (C20_NOINPUT, "phase=RESULT", "eq", 1),
            (C19_STORM, "phase=BREAK", "eq", 1),
        ],
        "notes": [
            "Both termination drivers observed live end-to-end: combat (the 26 s zero-input match)"
            " and storm (the C19 sudden break whose escalation out-paced full rival regen)."
            " The break's ≤5-tick lethality from full health is unit-pinned.",
        ],
    },
    {
        "id": 23,
        "title": "Victory/defeat/result settles once",
        "unit": [
            "StormbreakResolution.CrownExactlyOnceAndOnlySoleSurvivor",
            "StormbreakResolution.PlayerDefeatPlacementAtMomentOfDeath",
            "StormbreakResolution.KillerCreditRules",
        ],
        "live": [
            (C20_VICTORY, "phase=RESULT", "eq", 1),
            (C20_DEFEAT, "phase=RESULT", "eq", 1),
        ],
    },
    {
        "id": 24,
        "title": "Replay creates clean state",
        "unit": [
            "StormbreakAttribution.ReplayInvalidatesPreReplayKillAttribution",
            "StormbreakAttribution.FutureGenerationClaimForAttributedOwnerPaysNothing",
            "StormbreakLedgerClaim.StaleGenerationTokenRejected",
        ],
    },
    {
        "id": 25,
        "title": "Return/logout/disconnect/restart cleanup leaves no temporary state",
        "unit": [
            "StormbreakReconnect.OnArenaMapIsStranded",
            "StormbreakReconnect.OffArenaMapIsNotStranded",
            "StormbreakAbility.TeardownRestoresNormalRunSpeedUnconditionally",
        ],
        "live": [
            (C20_STALE, "reason=reconnect", "eq", 1),
        ],
        "notes": [
            "Match state is memory-only by design, so a worldserver restart clears it by"
            " construction; the live-proven path is the stranded-session forfeit+eject on the"
            " first login after that state loss. Return/logout route through the same Cleanup"
            " (unconditional speed restore is unit-pinned).",
        ],
    },
]

MANUAL_SCOPE = """\
MANUAL / LIVE-CLIENT REQUIREMENTS — deliberately NOT asserted by this suite (AC-14 owns them):
  * Real-client framebuffer captures and their visual inspection (HUD, boundary, landmarks).
  * The manual full-lifecycle pass (entry→combat→growth→storm→result→replay→return→reconnect).
  * Performance evidence (world tick, client frame rate, payload, DB, AI decision cost).
  * Accessibility baseline, audio cues, and demo-world/Purrli regression (verify_outputs.py).
  * Push/HEAD parity and the AC-15 documentation/provenance contract.
The final success token therefore attests the AC-13 automated surface only — it is a
necessary gate for the mission's Definition of Done, never a substitute for it."""


def run_gtest(binary, tests):
    """Run the given gtest cases in one deterministic invocation; return (ok, detail)."""
    gtest_filter = ":".join(tests)
    proc = subprocess.run(
        [binary, f"--gtest_filter={gtest_filter}", "--gtest_color=no"],
        capture_output=True, text=True, cwd=REPO_ROOT,
    )
    passed = re.search(r"\[  PASSED  \] (\d+) test", proc.stdout)
    count = int(passed.group(1)) if passed else 0
    if proc.returncode != 0:
        failed = [line.strip() for line in proc.stdout.splitlines() if "[  FAILED  ]" in line]
        return False, f"gtest exit {proc.returncode}; {' | '.join(failed) or 'no output'}"
    if count != len(tests):
        return False, (f"expected {len(tests)} tests to run, {count} ran"
                       " (filter matched a missing/renamed test)")
    return True, f"{count}/{len(tests)} passed"


def git_out(*argv):
    """Run a git command in the repo root; return stdout bytes, or None on nonzero exit."""
    proc = subprocess.run(["git", *argv], capture_output=True, cwd=REPO_ROOT)
    return proc.stdout if proc.returncode == 0 else None


def head_blob(path):
    """Return (oid, content) of path's HEAD blob, or None if HEAD has no such blob."""
    oid = git_out("rev-parse", f"HEAD:{path}")
    if oid is None:
        return None
    content = git_out("show", f"HEAD:{path}")
    return (oid.strip(), content)


def worktree_oid(path):
    """Blob OID the working-tree file would commit as (clean filters applied)."""
    oid = git_out("hash-object", "--", path)
    return oid.strip() if oid is not None else None


def check_marker(kind, path, marker, op, expected, blob_cache):
    """Return (ok, detail) for one LIVE/PIN fixed-string check.

    Content is counted in the git-committed HEAD blob, never the working tree.
    Refused outright: a path missing from the working tree, a path with no HEAD
    blob (untracked/uncommitted), or a working-tree copy whose content differs
    from the committed blob (doctored evidence). The doctoring comparison uses
    blob OIDs with git's own clean filters applied, so eol normalization does
    not mask or fake a difference."""
    full = os.path.join(REPO_ROOT, path)
    if not os.path.isfile(full):
        return False, f"{kind} evidence missing: {path}"
    if path not in blob_cache:
        blob_cache[path] = head_blob(path)
    if blob_cache[path] is None:
        return False, f"{kind} evidence not committed at HEAD (refused): {path}"
    oid, blob = blob_cache[path]
    if worktree_oid(path) != oid:
        return False, f"{kind} evidence differs from committed HEAD blob (refused): {path}"
    n = blob.count(marker.encode("utf-8"))
    ok = n >= expected if op == "min" else n == expected
    want = f">={expected}" if op == "min" else f"=={expected}"
    return ok, f"'{marker}' x{n} (need {want}) in HEAD:{path}"


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "--unit-tests",
        default=os.path.join("build", "src", "test", "unit_tests"),
        help="path to the built Google Test binary (default: build/src/test/unit_tests)",
    )
    args = parser.parse_args()

    binary = args.unit_tests
    if not os.path.isabs(binary):
        binary = os.path.join(REPO_ROOT, binary)
    if not (os.path.isfile(binary) and os.access(binary, os.X_OK)):
        print(f"FATAL: unit_tests binary not found/executable: {binary}")
        print("Build it first: cmake -DBUILD_TESTING=ON .. && make unit_tests")
        return 2

    print("Stormbreak Arena — AC-13 automated acceptance suite (25 assertions)")
    print(f"unit tests: {binary}")
    print("evidence:   committed HEAD blobs only (git show HEAD:<path>; working-tree"
          " edits to checked paths are refused)")
    print()

    blob_cache = {}
    failures = []
    for spec in ASSERTIONS:
        checks = []
        ok = True
        tests = spec.get("unit", [])
        if tests:
            unit_ok, detail = run_gtest(binary, tests)
            ok &= unit_ok
            checks.append(("UNIT", unit_ok, f"{detail}: {', '.join(t.split('.', 1)[1] for t in tests)}"))
        for path, marker, op, expected in spec.get("live", []):
            live_ok, detail = check_marker("LIVE", path, marker, op, expected, blob_cache)
            ok &= live_ok
            checks.append(("LIVE", live_ok, detail))
        for path, marker, op, expected in spec.get("pin", []):
            pin_ok, detail = check_marker("PIN", path, marker, op, expected, blob_cache)
            ok &= pin_ok
            checks.append(("PIN", pin_ok, detail))

        verdict = "PASS" if ok else "FAIL"
        print(f"[A{spec['id']:02d}] {verdict}  {spec['title']}")
        for kind, check_ok, detail in checks:
            mark = "ok " if check_ok else "FAIL"
            print(f"      {kind:4s} {mark} {detail}")
        for note in spec.get("notes", []):
            print(f"      NOTE {note}")
        if not ok:
            failures.append(f"A{spec['id']:02d} {spec['title']}")
        print()

    print(MANUAL_SCOPE)
    print()
    if failures:
        print(f"{len(ASSERTIONS) - len(failures)}/{len(ASSERTIONS)} assertions passed; FAILED:")
        for failure in failures:
            print(f"  {failure}")
        return 1
    print(f"{len(ASSERTIONS)}/{len(ASSERTIONS)} assertions passed")
    print("STORMBREAK_ACCEPTANCE_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
