# SR-2026-07-21-012 — P1.4 shared-match design gate — Sentinel adversarial verdict

**Subject:** `docs/morphdeck-wowee/p1.4-shared-match-design.md` (design-only, no code)
**Reviewed tree:** design's stated anchor `db80090` (`modules/mod-morphdeck/src/stormbreak/`)
**Plan step:** `REMAINING_EXECUTION_PLAN.json` step 3 — "Sentinel design verdict PASS is committed before implementation."
**Method:** claim-level verification of the §1.1 code audit against the actual `db80090` blob, acceptance-coverage mapping of D1–D9 + §9 against Phase 1 P1.4–P1.7 lines, adversarial attack on FSM/queue/restore/authorization surfaces.

## 1. Code-audit verification (§1.1)

20/20 spot-checked claims verified byte-accurate against `git show db80090:...stormbreak_phase_a.cpp` (2,872 lines):

| Claim anchor | Verified |
|---|---|
| :264–265 `Sessions` map + `NextGeneration` | ✅ exact |
| :172 `struct State` mixed match/per-player fields | ✅ |
| :329/:369 `StormTick` + `player->m_Events` reschedule | ✅ |
| :373/:410 `SendRecord`/`SendHud` single-session emission | ✅ |
| :844 `EndMatch`, :926/:967 `ResultTick`, :970 `StartMatch` | ✅ |
| :1109 `ScheduleCountdown`, :1132 `Cleanup(Player*, bool)` | ✅ |
| :1702 `ToTempSummon()->GetSummonerGUID()` AI-owner resolution | ✅ |
| :1770 `CastTargets`, :2228 `RivalCastDecision` | ✅ |
| :2689 `Lifecycle` PlayerScript, :2746–2766 `Shield` (`Sessions.find(victim)` :2755) | ✅ |
| :2838 `ActionBar`, :45–51 fixed world coords map 44 | ✅ |
| `stormbreak_ledger.h` SlotCount=6 slot-generic; `morphdeck_protocol.h` per-sender guard | ✅ |

Note: line anchors are valid **only at `db80090`** (HEAD `be94fb3` drifts ~16 lines). The doc states its anchor explicitly (§1 title); acceptable.

## 2. Acceptance coverage

- P1.4 (one server-owned match, 2 humans + 4 AI, roster, authorization, reconnect, abandon, replay, cleanup/isolation): D1–D9 + §6 FSM rows cover every named surface; §9 live checklist maps 1:1 onto P1.5 (ROSTER/match-id correlation), P1.6 (disconnect matrix incl. explicit abandon), MMO-AC-07 (per-GUID isolation diff, including the forfeiter).
- Latent concurrent-solo arena collision (§1.1 last row) is *closed* by D1 rather than inherited — correct call.
- Pure models (`Ledger`/`Resolution`) untouched; wire-format additive-only (D9) — consistent with the frozen C1–C25 evidence contract.

## 3. Findings

1. **[MAJOR] Queued-waiter fitness at formation is unguarded.** D2 leaves entrant #1 free in the normal world while queued. §6.1 "Queued → Forming(H=2)" snapshots and teleports both humans, but no guard requires the waiting human to be *alive, not in combat, not in an instance/BG, not on a taxi* at formation time. A dead or mid-combat waiter teleported to map 44 breaks the countdown assumptions and the isolation invariant (snapshot captures a corpse position / combat state). **Condition:** admission-time fitness check at formation — unfit waiter is dequeued with a `QUEUE state=cancelled` record and the second entrant becomes the new waiter (or match aborts to Queued). Must appear in the gate decision table tests (§9).
2. **[MINOR] Friendly-faction `Unit::DealDamage` between players is asserted, not evidenced.** D6 claims ability damage human→human works because "bots already damage the player today" — but bots are hostile-faction creatures; two friendly-faction players is a different core path (PvP flagging, sanctuary checks, proc hooks may early-out or side-effect). **Condition:** stage-3 (§8) must include a hook-level or first-live check that `DealDamage` A→B lands with both players friendly-faction *before* the full live evidence matrix is attempted; if the core blocks it, the fallback (temporary faction/FFA flag scoped to the match) must come back through a design addendum.
3. **[MINOR] `ForEachPresentHuman` skips restored participants — late match-wide records invisible to eliminated human.** §5 skips restored/forfeited humans from fan-out; an eliminated-and-restored human receives no further ELIM/VICTORY records, so their session log cannot corroborate the match tail for P1.5 correlation. Acceptable (personal RESULT already emitted) but must be stated in the P1.5 evidence notes so the log-diff doesn't read as a defect.

No BLOCKER findings. Threading model (§1.2/inv. 10), replay-guard split (inv. 5), per-human restore idempotency (§6.2), and the (matchId, generation) closure discipline are sound and match the codebase idiom.

## 4. Verdict

**PASS with conditions.** Implementation (§8 stage 1) may begin. Conditions bind:

- (F1) queue-fitness guard + gate-table tests before stage 3 goes live;
- (F2) friendly-faction damage proof before the §9 live matrix;
- (F3) P1.5 evidence notes document the restored-participant fan-out cutoff.

— Sentinel, 2026-07-21
