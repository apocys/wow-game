# P1.4 stage 2B-2 — Sentinel ACCEPTANCE verdict (2026-08-06)

- **Date:** 2026-08-06
- **Reviewer:** adversarial Sentinel subagent (non-human), independent read-only + build/test
  verification
- **Subject:** stage 2B-2 implementation-complete claim for the P1.4 shared-match design
  (`docs/morphdeck-wowee/p1.4-shared-match-design.md`)
- **Scope as tasked:** three commits —
  `b04df17` (refactor: move match ticks to scheduler),
  `8480a73` (feat: map-owned summons and directory owner resolution),
  `18a5156` (feat: mint a fresh match id on replay, D-1).
- **Repo:** `/Users/apocys/.openclaw/workspace/tmp/wow-game`, branch `apomac/stormbreak-arena`.
- **Provenance note (important):** during this review, HEAD moved. At the moment review began,
  HEAD was `18a5156` and `stormbreak_phase_a.cpp` showed as **modified in the working tree**
  (`git diff --stat`: +74/-33, later +81/-44). A live commit landed *during this review*:
  `657af4e fix(stormbreak): resolve map-owned summon owners without the summoner link`
  (author ApoMac, `Thu Aug 6 20:23:55 2026 +0200`). This verdict evaluates the tree as tasked
  (the three named commits) **and** records the defect this review's own investigation
  surfaced, which the author fixed in `657af4e` while the review was in progress. The working
  tree is currently clean (`git status --short` shows only the pre-existing untracked
  `tools/wowee/glb2wom_anim.py`) and `git diff --check` is clean at `657af4e`.

---

## VERDICT: PASS-WITH-NOTES

**As scoped (commits b04df17 + 8480a73 + 18a5156 alone, i.e. HEAD at review start):
this would have been a FAIL.** Commit `8480a73` shipped a live-breaking regression that the
committed unit-test suite could not detect. **As the repository stands now (through `657af4e`,
committed during this review), the regression is fixed, independently re-verified, and the
verdict is PASS-WITH-NOTES.** See BLOCKER #1 for the full timeline — I am flagging it loudly
per the review brief even though it no longer blocks, because it is exactly the class of defect
("green suite, dead game") this review exists to catch, and the fix landed only because this
review's own tracing (not the author's own testing) found it during the review window.

---

## BLOCKERS (must-fix)

### 1. [RESOLVED DURING REVIEW, flagged loudly per instructions] `8480a73` shipped rival AI that would stand completely inert in any live match — invisible to the entire unit suite

- **Where:** `modules/mod-morphdeck/src/stormbreak/stormbreak_phase_a.cpp`, every AI seam that
  resolved ownership via `summon->GetSummonerGUID()`: `RivalCastDecision` (~line 2428 pre-fix),
  `JustEngagedWith` (~1454), `MaybeRecover`/`OwningState()` (~1517-1554), `DamageTaken`
  (~1660-1661), `JustDied` (~1767-1768), `MaybeWardenPulse`, the AIDODGE record (~1888-1890),
  and the PvE-mob `JustDied` attribution path.
- **What happened:** `8480a73`'s stated purpose was to make rival/PvE summons **map-owned**
  (`player->GetMap()->SummonCreature(..., summoner = nullptr)`) so one human leaving a shared
  match can't drag the field's summons down with them. This is architecturally correct and the
  commit's design rationale is sound. But `TempSummon::GetSummonerGUID()` now returns
  `ObjectGuid::Empty` for every rival and PvE mob, and **every single AI decision path in this
  file still resolved its owning human session via `Sessions.find(summon->GetSummonerGUID())`**.
  Verified directly: `git show 8480a73 -- .../stormbreak_phase_a.cpp` — the map-owned summon
  change and the `OwnerSlotOf` directory-resolution change are both present, but **no
  `OwningHumanOf`-style replacement exists in that commit's diff**, and
  `git show HEAD:.../stormbreak_phase_a.cpp` at `18a5156` (the last of the three commits) still
  contained **16 occurrences of `summon->GetSummonerGUID()`** and **zero** occurrences of any
  ownership-fixing helper. At `18a5156` (the exact HEAD the three-commit scope produces), rival
  casts, aggro attribution, damage-taken retaliation, warden pulse, kill/death attribution, and
  disengage all early-return on a null session lookup. **In a live two-client (or even
  live-solo) match, every rival would stand still, cast nothing, never aggro, never pulse the
  Warden, and never be credited a kill or a death.** This is not a cosmetic bug — it is the
  entire gameplay loop.
- **Why the unit suite missed it:** `StormbreakRoster.*` and `StormbreakAbility.*` are pure
  model tests; none of them instantiate a `Creature`, call `GetSummonerGUID()`, or exercise the
  `RivalAI` `ScriptedAI` hooks. The 8480a73 diff added two new roster tests
  (`DirectoryResolvesRivalOwnerSlotAcrossHumanSessions`,
  `RenewedMatchDropsRivalOwnersButKeepsHumans`) that correctly pin the **directory's**
  `ParticipantOf`/`Renew` behavior, but neither test — nor any other in the suite — exercises
  the actual creature-to-session resolution seam that broke. All 6,035 unit tests at `8480a73`
  passed green while the feature was dead on arrival. This is a textbook instance of "a green
  suite is not evidence for a seam that only executes in a live match."
- **Resolution:** while this review was in progress, a follow-up commit `657af4e
  fix(stormbreak): resolve map-owned summon owners without the summoner link` was authored
  (20:23:55, i.e. after this review's investigation had already traced and flagged the
  `OwningHumanOf`-vs-`GetSummonerGUID` mismatch via background shell inspection). It adds
  `OwningHumanOf(Creature const*)` — resolves creature → match (via `MatchDirectory
  .FindByParticipant`) → the match's human participant, falling back to a legacy session scan
  for un-enrolled creatures — and migrates all nine affected call sites off
  `GetSummonerGUID()`. Independently re-verified in this review (see Test Output below): build
  succeeds, `StormbreakRoster.*` is now 41/41 (+2 regression tests:
  `DirectoryResolvesOwningHumanForMapOwnedSummons`, `EitherHumanHostsTheSharedMatchCreatures`),
  full suite 11544/6058/0 failed, codestyle clean, `git diff --check` clean.
- **Residual concern:** the two new regression tests pin the **directory's** creature→human
  resolution (pure model), not the actual `RivalAI` hook wiring in a running `Creature`/`AI()`
  context. This is the same category of gap that caused the original miss — pure tests cannot
  see AI hooks. **This defect class can only be conclusively closed by the P1.5 two-client
  runtime gate** (rival casts observed, ELIM/KILL records observed, Warden pulse observed).
  Do not treat the 41/41 pass as proof rivals move in a live match — it proves the ownership
  *lookup* is correct, not that the *AI loop* calls it correctly end-to-end. Recommend the P1.5
  live-evidence checklist explicitly captures at least one rival-initiated ability cast log line
  and one rival-attributed KILL/ELIM line as an acceptance artifact, specifically because this
  defect class exists.

**No other blockers found.**

---

## NOTES (should-fix, non-blocking)

### N-1. Task prompt's claimed baseline numbers (Roster 39/39, 11542/6056/0) are the PRE-FIX numbers, not current
The review brief's "claimed" figures match the `18a5156` state (before `657af4e`). The
currently-observed, freshly re-run numbers are **Roster 41/41**, **Ability 21/21**, **full suite
11544 enumerated / 6058 passed / 0 failed**, matching `657af4e`'s own progress-doc entry
verbatim. This is not a defect, just a note that the acceptance-review scope silently grew by
one commit mid-review; document reviewers should be aware stage "2B-2 implementation-complete"
as currently understood in the repo includes `657af4e`, not just the three originally-named
commits.

### N-2. `MORPHDECK_MMO_PROGRESS.md` status-entry wording is honest but dense
The newest status entry (for `657af4e`) is transparent about the defect and its cause — good,
this is exactly the "lesson recorded" discipline the project claims to value. No overstated
runtime-proof language found; every entry correctly says "repository-verified, NOT
runtime-passed." No fix needed, just confirming the doc-wording check came back clean.

### N-3. `Cleanup`/`ReplayStormbreak`/`StartMatch` degrade gracefully on directory desync, but retry logic in `EnterStormbreak`-equivalent (line ~2536-2550) is a bit deep to audit at a glance
The enroll-refused retry-once-then-hard-fail path (design NB-6 response) is correct but nested
three levels deep with two near-duplicate `LOG_ERROR` + `Enroll` blocks. Low risk, but a helper
(`EnrollOrRecover`) would reduce duplication and the chance a future edit updates one branch and
not the other.

### N-4. `OwningHumanOf`'s legacy session-scan fallback silently masks future directory-enrollment bugs
If a rival's directory enrollment is ever refused (already logged elsewhere) but the session
array (`state.bots`) still holds the GUID, `OwningHumanOf` will find it via the fallback scan
and the AI will keep working — which is good for resilience, but it means a directory-enrollment
regression would show only in logs (`LOG_ERROR ... enroll refused`), never in AI behavior. Since
this review's central finding is "a defect that is invisible until a live match" — this masking
is a second-order instance of the same risk pattern. Recommend a periodic/debug consistency
assertion (directory participant count == session bots tracked count) rather than relying solely
on the fallback to paper over drift.

---

## Per-claim findings

**1. D-1 closed (fresh generation AND fresh MatchId on Replay).** **CONFIRMED.**
`Roster::Directory::Replay(matchId, generation)` (`stormbreak_roster.h`) closes the old match
and opens a fresh one via `Open(generation)` (which mints via `_nextId++`), carries only human
participants across at their existing slots, drops non-humans (their summons already despawned
by the `ReplayStormbreak` caller before the directory call), and returns `nullptr` when
`matchId` is unknown. `StartMatch` (`stormbreak_phase_a.cpp:1134`) hard-fails via `Cleanup`
when `MatchOf(guid)` is null, so a desync from an unknown-match Replay still hard-fails rather
than silently proceeding — matches design §6.1/§9. Pinned by four new tests:
`ReplayMintsFreshMatchIdAndGeneration`, `ReplayLeavesEveryStaleCaptureUnableToHold`,
`ReplayOnUnknownMatchIsRefusedNotSilentlyOpened`, `ReplayCarriesBothHumansOfASharedMatch` — all
genuinely exercise the Directory API rather than restate the guard logic. The REPLAY log line
(`stormbreak_phase_a.cpp:2646` `priorMatchKey = MatchLogKey(player->GetGUID(), priorGeneration)`)
is captured **before** the `MatchDirectory.Replay` swap, consistent with N-1 (capture-before-
mutate) from the prior review. **Claim verified.**

**2. Stale deferred work can only drop, never mutate a renewed/replayed successor.** **CONFIRMED**,
traced exhaustively. Every `MatchScheduler`-driven callback (`StormTick` :474,
`StormPhaseAdvance` :967, `EndMatch` :996 + its nested 3s cleanup closure :1030-1039,
`ResultTick` :1086, `RootsnareRestoreTick` :2301, plus the countdown driver) opens with
`Roster::DecideDeferredAction(MatchDirectory.GuardHolds(matchId, generation)) ==
Roster::DeferredAction::Drop` and returns before touching any mutable state. `GuardHolds`
(`stormbreak_roster.h`) requires exact `(id, generation)` equality against the *live* match, so
a Replay's id+generation bump invalidates old captures on both axes simultaneously (stronger
than the pre-D-1 `Renew`, which only bumped generation). The nested `EndMatch` cleanup closure
re-checks the guard a second time independently of its outer capture, closing the "captured once,
fires twice" gap. No Directory-mutating call site (`Open`, `Enroll`, `Renew`, `Replay`, `Close`)
is reachable from any of these deferred callbacks without first passing its own guard check.
**Claim verified.**

**3. Rival summons are map-owned, TEMPSUMMON_MANUAL_DESPAWN actually in force, phase inherited,
single despawn authority.** **CONFIRMED**, with the caveat that BLOCKER #1 shows "map-owned" was
shipped correctly at the object-lifecycle level while breaking the AI-ownership level in the
same commit — two different meanings of "ownership" that the commit conflated in review, not in
code. Verified: `player->GetMap()->SummonCreature(...)` (not `player->SummonCreature`) is used
for rivals (`stormbreak_phase_a.cpp:1189`), confirming `summoner = nullptr`, so
`TempSummon::m_summonerGUID` stays `ObjectGuid::Empty` (`TemporarySummon.cpp:27-34`). Traced
`Map::SummonCreature` (`Object.cpp:2237`): it does NOT apply `SetTempSummonType` — that's the
`WorldObject::SummonCreature` overload's job (`Object.cpp:2444-2455`), which the map-owned path
bypasses entirely — so the explicit `bot->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN)` call
immediately after `SummonCreature` (`stormbreak_phase_a.cpp:1191`) is **necessary, not
redundant**, and is present. Traced `TempSummon::InitStats` (`TemporarySummon.cpp:200-213`):
confirmed it rewrites a duration-0 `TEMPSUMMON_MANUAL_DESPAWN` to `TEMPSUMMON_DEAD_DESPAWN` —
but `InitStats` runs *inside* `Map::SummonCreature` **before** the module's explicit
`SetTempSummonType` call runs on the returned pointer, so the module's post-summon
`SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN)` correctly overwrites whatever `InitStats` set,
landing on `TEMPSUMMON_MANUAL_DESPAWN` for real. Confirmed `TempSummon::Update`
(`TemporarySummon.cpp:75-77`): `TEMPSUMMON_MANUAL_DESPAWN` is a no-op case in the switch — the
object never self-despawns on a timer or on death via the normal update loop, only via an
explicit `UnSummon()`/`DespawnOrUnsummon()` call. `SetPhaseMask(player->GetPhaseMask(), true)`
is present (:1192), correctly compensating for `Map::SummonCreature`'s `phase =
PHASEMASK_NORMAL` default when `summoner == nullptr` (`Object.cpp:2287-2288`). Despawn-authority
audit: grepped every `DespawnOrUnsummon()` call site in the file — all are inside `Cleanup`
(the single teardown authority, called from logout, leave, match-end 3s delay, reconnect-stale-
session recovery) or `ReplayStormbreak` (which itself is a "teardown the finished match" path,
functionally equivalent to Cleanup for the old match). No leak path found where a rival, PvE
mob, wisp, cache, mote, boundary marker, or gate Warden could outlive its match without one of
these two paths running. `Cleanup` uses `ObjectAccessor::GetCreature` (not the possibly-stale
GUID directly) so an already-despawned/vanished summon is silently skipped rather than crashing
or double-despawning. **Claim verified**, contingent on BLOCKER #1's AI-ownership defect being
understood as a separate axis from object-lifecycle ownership (which was correct throughout).

**4. OwnerSlotOf via directory correct for H=2, byte-identical for H=1.** **CONFIRMED** at the
model level. `OwnerSlotOf` (`stormbreak_phase_a.cpp:308`) checks
`MatchDirectory.ParticipantOf(guid)` first, accepting only non-human participants (explicitly
guards `if (!participant->human)`), falling back to the legacy `state.bots[i]` scan. Rivals
enroll at `Roster::BotSlot(1, i) == i + 1` (`stormbreak_phase_a.cpp:1204`), so for H=1 the
directory answer is identical to the legacy scan answer by construction — confirmed by
`SoloDirectoryLifecycleIsEquivalentToTheLegacySession` test. For H=2, `EitherHumanHostsThe
SharedMatchCreatures` test (added in the `657af4e` fix, but exercising `8480a73`'s directory
design) explicitly proves a shared match's rival resolves to *either* human's GUID as the host
and never to a human enrolled in an unrelated concurrent match. A human GUID passed to
`OwnerSlotOf` cannot resolve as a rival slot: `ParticipantOf` returns a `Participant` with
`human = true` for a human GUID, and the explicit `if (!participant->human)` guard skips it,
falling through to the bot-array scan which by construction never contains a human GUID —
correctly returns `Ledger::InvalidSlot`. **Claim verified.** Genuinely H=2 exercised only in
directory-model tests, not a live two-human match — flagged per the review brief's "no runtime
claims" instruction; this is repository-verified only.

**5. Single `match=M<id>:<gen>` grep key; REPLAY/CLEANUP capture key before mutation.**
**CONFIRMED.** `MatchLogKey(guid, generation)` (`stormbreak_phase_a.cpp:377-382`) resolves
`Roster::MatchKey(match->id, generation)` (format `"M<id>:<generation>"`) while the GUID is
still enrolled, falling back to a legacy `guid:generation` form only once the GUID has left the
directory (e.g. a FORFEIT logged after the session already closed — see NB-1 below, this
fallback is the mechanism that keeps FORFEIT greppable even without the M-key). Verified
capture-before-mutate at both flagged sites: `Cleanup` (:1413 `matchLogKey` captured, THEN
`MatchDirectory.Close` at :1416) and `ReplayStormbreak` (:2646 `priorMatchKey` captured, THEN
`MatchDirectory.Replay` at :2661-2663, with the REPLAY log line additionally reporting
`next_match=<id>` so old and new matches are both traceable from one line). **Claim verified.**
Every other `LogMatch`/`LOG_INFO("morphdeck.stormbreak", ...)` call site I sampled
(StormTick/ELIM/RESULT/ENTER/CLEANUP/REPLAY) routes through `LogMatch` or reuses an already-
captured key rather than re-deriving one post-mutation.

---

## Status of the four prior NBs (from `sentinel-design-verdict-20260720.md`)

1. **FORFEIT missing from §5 record inventory — STILL OPEN (doc-only).** Confirmed: `grep -n
   FORFEIT docs/morphdeck-wowee/p1.4-shared-match-design.md` finds it in §6.1 (:255) and §6.2
   (:266) but the §5 "New additive records" list (:219-233 in the current file) still does not
   mention FORFEIT explicitly. The code (`stormbreak_phase_a.cpp:3016-3018`,
   `SBREC|v=1|phase=FORFEIT|reason=reconnect`) implements it correctly and consistently with
   §6.1/§6.2. This is a documentation gap only — recommend a one-line §5 addition before P1.4
   is declared fully closed, but it is not a code blocker.
2. **bots[5] vs aiCount bounding — still addressed, unchanged.** Not touched by any of the three
   scoped commits; `RivalCount = 5` and `std::array<ObjectGuid, RivalCount>` remain consistent.
3. **rewardSeed 64-bit shift — still addressed, unchanged.** `RewardSeed` in
   `stormbreak_roster.h` still shifts `uint64{matchId}` before the XOR; untouched by this scope.
4. **Eliminated-human SBREC stream ends at personal RESULT — still open by design, unchanged.**
   Not addressed or regressed by this scope; still an accepted, documented limitation.

No new NBs are being added beyond the NOTES above (N-1..N-4) and the resolved BLOCKER #1.

---

## Independent verification — exact commands and output

Build:
```
cd build && make unit_tests -j8
```
Result: clean build, no warnings surfaced in captured output, `[100%] Built target unit_tests`.

Targeted suite:
```
./src/test/unit_tests --gtest_filter='StormbreakRoster.*:StormbreakAbility.*' 2>&1 | grep -v '^profiling:'
```
Result (tail):
```
[----------] 21 tests from StormbreakAbility (0 ms total)
[----------] 41 tests from StormbreakRoster
...all OK...
[----------] 41 tests from StormbreakRoster (0 ms total)
[==========] 62 tests from 2 test suites ran. (0 ms total)
[  PASSED  ] 62 tests.
```
→ **StormbreakRoster 41/41, StormbreakAbility 21/21** (not the task-brief's claimed "39/39" —
that figure was the `18a5156`, pre-fix count; 41/41 is current and includes the two new
`657af4e` regression tests).

Full suite:
```
./src/test/unit_tests 2>&1 | grep -v '^profiling:' > /tmp/full_test_run.log
grep -E '\[==========\]|\[  PASSED  \]|\[  FAILED  \]' /tmp/full_test_run.log
grep -c '\[  FAILED  \]' /tmp/full_test_run.log
```
Result:
```
[==========] 11544 tests from 102 test suites ran. (572 ms total)
[  PASSED  ] 6058 tests.
```
FAILED count: **0**.
→ **11544 enumerated / 6058 passed / 0 failed** — matches `657af4e`'s own progress-doc claim
exactly; does NOT match the task brief's stale "11542/6056" figures (those are the pre-fix
`18a5156` numbers).

Codestyle:
```
python3 apps/codestyle/codestyle-cpp.py
```
Result:
```
Multiple blank lines check : Passed
Trailing whitespace check : Passed
GetCounter() check : Passed
Misc codestyle check : Passed
GetTypeId() check : Passed
NpcFlagHelpers check : Passed
ItemFlagHelpers check : Passed
ItemTemplateFlagHelpers check : Passed

Everything looks good
```
→ **Codestyle clean**, confirmed.

`git diff --check` (whitespace-error scan across the full working tree): clean, exit 0.

**No changes were committed by this review.**

---

## Addendum (author self-audit, 2026-08-06 21:10) — covers `9e178e0`, which post-dates this verdict

**Attribution:** everything above this heading is the review subagent's own text, recorded
verbatim and unedited. This addendum is by the author (ApoMac) and is explicitly **not** an
independent review — it is recorded here so the verdict file matches the tree it sits in.

The verdict above was written against `657af4e`. One further commit has since landed:
`9e178e0 fix(stormbreak): resolve the tracking human for multi-human matches`. It is a
direct response to the verdict's own H>=2 caveat under per-claim finding 4.

**What it changes.** `OwningHumanOf` previously returned the **first** human participant of the
match. But all eight call sites use the returned GUID for **two** purposes at once: as the
`Sessions` key whose `State`/`bots` they then index, *and* as the `ChatHandler` target for the
SBREC line. Those two coincide only while a match holds one human. Today they always do — the
sole human enroll site is `HumanSlot(1, 0)` in the entry path, so no second human is ever
enrolled — so the seam was correct in practice and the verdict's PASS is not undermined. But it
would have become a wrong-client / wrong-ledger defect the moment the shared-match join path
lands, and, exactly per this verdict's central theme, it would only ever have surfaced in a live
two-client run. `9e178e0` makes a single-human match keep the O(1) first-human answer
(byte-identical to both the previous behaviour and the pre-`8480a73` summoner answer), while a
multi-human match resolves through the session that actually **tracks** the creature, falling
back to the first enrolled human.

**Author re-verification at `9e178e0`/`cdb59fa`:** completeness re-grepped across the whole
module — the only surviving `GetCharmerOrOwner*` uses are `stormbreak_phase_a.cpp:1535`, `:1583`,
`:1624` and `morphdeck_creatures.cpp:128`, all on the **attacker/killer** side (crediting a
pet/charm's damage or kill to its owning player), which is the intended attribution rule and not
the severed summoner link; zero `GetSummonerGUID`/`GetSummonerUnit`/`ToTempSummon` remain on any
code path. All 8 `OwningHumanOf` call sites audited individually and every one uses the result as
both a `Sessions` key and a chat target, so the tracking-session rule is the correct one and is
applied uniformly. Full unit binary **11,544 enumerated / 6,058 passed / 0 failed**;
`StormbreakRoster.*:StormbreakAbility.*` **62/62**; codestyle "Everything looks good";
`git diff --check` clean. Additionally — and this is a check the unit binary never performs — the
**`worldserver` target builds and links clean** with the fixed module (`AddStormbreakPhaseAScripts`
present, 297 Stormbreak symbols in the binary), confirming these seams compile into the real
server and not merely into the test harness.

**Unchanged by this addendum:** the verdict's residual concern stands in full. Directory-model
tests prove the ownership *lookup*; they cannot prove the `RivalAI` hooks *call* it correctly in
a running map context. P1.5's two-client runtime remains the only gate that can close this
defect class, and its evidence checklist should capture at least one rival-initiated cast and one
rival-attributed KILL/ELIM line, per BLOCKER #1's recommendation.

---

## Would Steve Jobs ship this?

Not at `18a5156` alone — a live match with completely inert rivals is a broken product, full
stop, and it would have shipped invisibly behind a green test suite. At the current tree
(`657af4e`) — yes, with the explicit caveat that this entire defect class (AI hooks that only
execute in a running `Creature`/map context) is structurally invisible to the pure-model unit
suite this project leans on, and P1.5's live two-client run is the only remaining gate that can
prove rivals actually act. Ship the code; do not ship the *claim* that unit-green means
runtime-correct for this subsystem. The fact that this review's own tracing — not a test, not
the author's own audit — is what surfaced BLOCKER #1 is itself the strongest evidence for
keeping an adversarial, non-self-reported review step before any future "implementation-complete"
declaration on this module.
