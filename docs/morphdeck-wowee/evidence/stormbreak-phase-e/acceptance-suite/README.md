# Phase E — C22: AC-13 automated acceptance suite

**Cycle:** C22, 2026-07-17.
**Deliverable:** the 25-assertion `STORMBREAK_ACCEPTANCE_OK` runner AC-13 requires —
`scripts/morphdeck-wowee/stormbreak_acceptance.py`. It did not exist before this cycle;
every assertion it makes is built from components earlier cycles already proved.

## What the runner is

One deterministic Python script (stdlib only) that walks the 25 AC-13 assertions from
`STORMBREAK_PROGRESS.md` in order, fails loudly per assertion, and prints
`STORMBREAK_ACCEPTANCE_OK` (exit 0) only when all 25 pass. Any failure lists the exact
check that broke and exits 1 — and the token appears nowhere in failing output, so a
caller may safely gate on `grep`.

Each assertion is composed from up to three check classes — reuse-first, never a parallel
implementation:

| Class | What it runs | Why it is deterministic |
|---|---|---|
| `UNIT` | Google Test cases over the pure Stormbreak model headers (`modules/mod-morphdeck/src/stormbreak/*.h`), one `--gtest_filter` invocation per assertion | Every referenced test is pure math — no world, no clock, no RNG. The runner also requires the ran-test COUNT to equal the requested count, so a renamed/deleted test fails instead of silently matching nothing |
| `LIVE` | Fixed-string count checks against live capture logs from cycles C10–C21, **read from the committed HEAD blob** (`git show HEAD:<path>`), never the working tree | Committed content is the only content the check ever sees. Refused outright: a missing file, a path with no HEAD blob (untracked/uncommitted), and a working-tree copy whose blob OID (`git hash-object`, clean filters applied) differs from `HEAD:<path>` — so a doctored, untracked, or deleted log can never satisfy an assertion; it fails the suite |
| `PIN` | Exact-literal presence checks in source/SQL (e.g. the Gale Arc damage table, the rival template's damage arithmetic), same committed-HEAD-blob semantics as `LIVE` | Compile-time/data contracts; catches silent constant drift between the docs and the shipped values, and refuses working-tree edits to the pinned files |

Honesty contract: each assertion prints `NOTE` lines that distinguish what is automated
from what remains manual/live-client scope, and the suite ends with an explicit
"MANUAL / LIVE-CLIENT REQUIREMENTS" section (AC-14 framebuffer/lifecycle/performance,
accessibility, push parity). `STORMBREAK_ACCEPTANCE_OK` attests the AC-13 automated
surface only — it is one necessary gate of §13's Definition of Done, not the whole of it.

## How to run

```bash
cd build && make unit_tests -j        # once, or after any module/test change
python3 scripts/morphdeck-wowee/stormbreak_acceptance.py
# optional: --unit-tests <path> if the binary is elsewhere
```

## The one functional change this cycle (assertion 1's "named" clause)

All five rivals previously shared the SQL template name `Brin`; "five named AI slots" had
no authority to assert against. Additive fix, no C19–C21 semantics touched:

- `stormbreak_protocol.h`: `Protocol::RivalNames` — the canonical roster
  `{ Brin, Cinder, Luma, Moss, Vale }`, one name per ledger slot 1..5.
- `stormbreak_phase_a.cpp` (`StartMatch`): each summoned rival gets its slot's name via
  `SetName`; a `static_assert` ties the roster size to `RivalCount`.
- New unit pin `StormbreakAbility.RivalNamesRosterContract` (U26): exactly five, all
  distinct, all non-empty, pinned by name.

**Honest residue:** the server-side name is authoritative (records/emotes/logs), but the
WoWee client resolves creature names per-ENTRY through its query cache, so live frames
still display the template name for all five until the roster gets per-slot template
entries. AC-10's "Exactly Brin, Cinder, Luma, Moss, Vale spawn" box therefore stays open
at the display level; the `SetName` wiring itself is source+unit-proven but not
live-verified this cycle (no worldserver rebuild/live run was in C22 scope).

## Files

| File | What it proves |
|---|---|
| `phase5-c22-acceptance-run.log` | The full 25/25 run ending `STORMBREAK_ACCEPTANCE_OK`, exit 0 (regenerated after the sentinel fix). A second run was byte-identical (determinism check, this cycle's terminal) |
| `phase5-c22-sentinel-fix-adversarial.log` | The sentinel-fix adversarial runs: doctored tracked LIVE log and doctored tracked PIN source each exit 1 with zero token occurrences; fabricated/untracked/missing evidence refusals at check level |
| `phase5-c22-ctest.log` | `unit_tests --gtest_filter=Stormbreak*` — **87/87** (86 prior + U26 roster contract) |
| `phase5-c22-unit-tests-build.log` | Incremental `make unit_tests` exit 0 — includes recompiling `stormbreak_phase_a.cpp` (the `SetName` change) into the `modules` library the test binary links |
| `phase5-c22-verify-outputs.log` | `verify_outputs.py` exit 0 — demo/Purrli artifact surface untouched by C22 |

## Defects the suite's failure modes were mutation-tested against

The runner's loud-failure claim was verified by four throwaway mutations at C22, each run
to a nonzero exit before deletion:

1. **Renamed unit test** in an assertion → `expected 3 tests to run, 2 ran (filter
   matched a missing/renamed test)` — the count guard catches gtest's silent
   zero-match behaviour. Exit 1.
2. **Impossible evidence count** (`phase=ELIM` ==6 where the committed log holds 5) →
   LIVE FAIL with the actual count. Exit 1.
3. **Missing evidence file** → `LIVE evidence missing`. Exit 1.
4. **Existing but uncommitted evidence file** (an untracked phase-a log) →
   `LIVE evidence not committed at HEAD (refused)`. Exit 1.

## C22 sentinel fix (same cycle, post-review)

Sentinel review found two blockers in the runner as first committed; both fixed:

- **B1 — working-tree content was trusted.** LIVE/PIN checks read the working-tree file
  and only verified the *path* was tracked, so editing a tracked log could alter what the
  checks saw. Now every checked path is counted in its **committed HEAD blob**
  (`git show HEAD:<path>`), and a working-tree copy whose blob OID differs from
  `HEAD:<path>` is refused as doctored (OIDs compared with git's clean filters applied,
  so eol normalization neither masks nor fakes a difference). Adversarially verified in
  `phase5-c22-sentinel-fix-adversarial.log`: doctoring a tracked LIVE log (fabricated
  expected content appended) and a tracked PIN source each drove the full suite to exit 1
  with an explicit `differs from committed HEAD blob (refused)` failure, and a fabricated
  marker present only in the working tree can never satisfy a check.
- **B2 — the success token leaked into failing output.** The MANUAL/LIVE-CLIENT scope
  section printed on every run contained the literal token, so a failing run's output
  still contained it. The token now exists in exactly one print statement (the final
  success line): failing runs contain zero occurrences (verified on both doctored runs),
  and the passing log contains it exactly once, as its last line.

## Gates (this cycle)

- Acceptance suite: **25/25**, `STORMBREAK_ACCEPTANCE_OK`, exit 0, two runs byte-identical
  (re-verified after the sentinel fix).
- `unit_tests --gtest_filter=Stormbreak*`: **87/87**.
- `codestyle-cpp.py`: "Everything looks good".
- `git diff --check`: clean.
- `codestyle-sql.py`: still not runnable in this sandbox (needs `git fetch origin master`,
  no reachable remote — unchanged since C17); C22 adds/edits no SQL.
- `verify_outputs.py`: exit 0 (existing demo/Purrli behaviour preserved).

## C23 update — assertions 1 and 5 extended (AC-09 profiles + AC-10 roster)

C23 closes the two residues the C22 suite recorded, and the suite now asserts them:

- **Assertion 1** gains U27 (`RivalEntriesRosterContract` — per-slot entries pinned by
  value, 1:1 name pairing, all-distinct), five LIVE `CREATURE QUERY entry=… name='…'`
  resolutions (the exact per-entry packet the real client's name cache sends) and five
  LIVE distinct-entry `ROSTER CREATE … hp=100` spawns from the committed C23 capture,
  plus PINs that the four roster-SQL clone rows carry the phase-A rival's vitals/melee
  fragments byte-identically (`0.980392` ×4, shared stat fragment ×4). Its note no longer
  claims the on-screen roster is open.
- **Assertion 5** gains the corrected AC-09 pack-modifier PINs (`0.372549`, `1.078431` —
  ceil(102·m) = 38/110 under the classlevelstats fallback) and LIVE spawn-exact counts
  `ROSTER CREATE entry=900103 hp=38` ×12 / `entry=900104 hp=110` ×2.

Evidence source: `../c23-profiles-roster/phase5-c23-live-roster-profiles-raw.log`
(committed-HEAD-blob rules unchanged). The C23 25/25 run log:
`phase5-c23-acceptance-run.log`.
