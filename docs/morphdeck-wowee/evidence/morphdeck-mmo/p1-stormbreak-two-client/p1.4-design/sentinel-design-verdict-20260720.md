# P1.4 shared-match design — Sentinel design-gate verdict (2026-07-20)

- **Date:** 2026-07-20
- **Reviewer:** adversarial Sentinel-style subagent (non-human), independent read-only review
- **Subject:** `docs/morphdeck-wowee/p1.4-shared-match-design.md`
- **Reviewed against:** MORPHDECK_MMO_PROGRESS.md Phase 1 acceptance lines and the committed
  P1.4 foundations (`ceda897` stage 1, `0794650` stage 2A) at HEAD `be94fb3`
- **Provenance:** this artifact is a session-record reconstruction. The review ran on
  2026-07-20 in a session whose repository writes were blocked; the verdict text below was
  recorded verbatim at review time and is committed here unchanged in the first writable
  session. All claims are repository-verified (source inspection), not runtime-passed.
- **Closes:** CONTINUATION_HANDOFF.md Step 3 / caveat §12 — the committed design-verdict
  artifact required before further shared-match runtime code.

---

## Verbatim verdict

**Verdict: PASS** — implementation-ready design gate holds; **0 blockers**. Foundations
(ceda897, 0794650) match the design with one semantic divergence that must be reconciled at the
stage-2B replay migration (safe today because nothing gameplay-reads the directory yet).

**Design-vs-implementation divergence (must reconcile before the replay-site migration, not
before other stage-2B work):**

- **D-1: Replay keeps the same MatchId.** Design §6.1 (p1.4-shared-match-design.md:253) and
  acceptance §9 (:327) require practice Replay to mint "fresh generation **and fresh MatchId**",
  but `Roster::Directory::Renew` (stormbreak_roster.h:186-201) retains the id and only bumps
  generation, and phase_a.cpp:2415-2416 calls it at the Replay site. Not a safety hole —
  rewards/results are generation-scoped and `GuardHolds` gates on (id, generation) — but as-is
  it fails the §9 "fresh MatchId" acceptance line and the `match=M<id>` correlation promise.
  Fix is trivial (Close+Open+re-enroll at replay, or amend the design text).

**Status of the four previously flagged NBs:**

1. **FORFEIT missing from §5 inventory — still open.** FORFEIT appears in §6.1 (:252) and §6.2
   (:263) but not the §5 record inventory (:219-233). Doc-only.
2. **bots[5] vs aiCount bounding — addressed.** `AiCount`/`BotSlot` (stormbreak_roster.h:33-49)
   bound aiCount to {4,5} and reject out-of-range botIndex with `InvalidSlot`; the design's
   `array<ObjectGuid,5>` (:145) is a max-capacity buffer, fine.
3. **rewardSeed 64-bit shift — addressed.** `RewardSeed` (stormbreak_roster.h:94-97) shifts
   `uint64{matchId}`; pinned by tests per ceda897.
4. **Eliminated-human SBREC stream ends at personal RESULT — still open by design.** §5 fan-out
   "skips restored/forfeited" (:216) means an eliminated human's log lacks the match's final
   outcome; P1.5 correlation still works via match id + slot. Acceptable, but worth an explicit
   line in §9 evidence expectations.

**New non-blocking notes (independent):**

- **NB-5: Restored-human membership ambiguity.** Design never states when an
  eliminated-and-restored human leaves `PlayerMatch`. Until match cleanup they'd read as
  "inside" at the Gate (AlreadyInside on re-entry) and remain storm/shield-hook resolvable;
  D1's ArenaBusy masks the UX, and `StormTick`/`Shield` generalizations must explicitly skip
  `restored` participants — implied by the flag but not stated as an invariant.
- **NB-6: Enroll return ignored.** phase_a.cpp:1032-1033 and :2322 discard `Enroll`'s bool; a
  refused enroll (stale index entry) would silently desynchronize directory from Sessions, and
  Cleanup's `MatchOf(player)` (:1213) would then leak the directory entry. Fine while inert;
  stage 2B should assert or log.
- **NB-7: P1.7 acceptance line "cosmetic-only external reward classification"
  (MORPHDECK_MMO_PROGRESS.md:183) has no corresponding §9 checklist item — the isolation bullet
  (:329-330) covers position/HP/speed/auras/XP but not reward classification re-verification.

**Adversarial probes — sound:** authorization (D6: frames ride sender's own session, no target
GUID; humans cross only via `CastAbility`) holds; replay-guard is per-participant watermark
(invariant 5); reconnect/abandon lifecycle is total in §6.1 including Forming-abort and
forfeit-by-logout with C8 relog eject; cleanup isolation (invariants 8-9) plus
`Directory::Close` unindexing all participants is coherent; timers/summons are match-owned
(D4, TaskScheduler + map-owned summons); protocol change is strictly additive (QUEUE/ROSTER,
unknown-phase-ignored); `DecideChallenge` precedence (stormbreak_gate.h:147-162) is total and
blocks duplicate-GUID self-match via the `queued` check; §8 staging (pure → H=1 mechanical with
byte-identical stream bar → H=2 → evidence) is sound and stage 2A honors it — the directory is
genuinely lockstep-only.

Progress-doc coverage: P1.4/P1.5/P1.6 acceptance lines (:180-182) are each fully mapped in
§§2, 5, 6, 9; P1.7 (:183) covered except NB-7.
