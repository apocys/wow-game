# P1.2 — Stormbreak Action-Bar Live Evidence Package — FINAL

Date: 2026-07-18 · Client: WoWee (macOS arm64, real GUI; now cleanly terminated) · Server: ac-worldserver (docker)
Player: Morphhero, GUID Player Low:1 · Arena map 44 · Protocol: MorphDeck v1 addon self-whisper (`MDP:` framing)
Status history: earlier session-lock BLOCKED record (p1.2-session-lock-blocker.txt) is RESOLVED and audit-only.

## Verdict: PASS — with one named limitation (below)

### Proven (runtime, live client, server-authoritative)
1. **Live match pipeline** — real client submitted `.stormbreak enter`; worldserver ledger shows
   multiple full generations incl. gen1: `ENTER → FIGHT reward_seed=4294967297 → ELIM×5 →
   RESULT outcome=VICTORY placement=1 time_ms=190264 → CLEANUP session_erased=1` and four+
   VICTORY results across the session (`p1.2-server-match1-slice.log`, `p1.2-server-cast-match-slice.log`).
2. **Physical key 1 → authoritative Gale Arc cast (match gen3)** — raw key code 18 →
   `activationLine(slot=0, ++requestId)` → `sendAddonSelfWhisper` (WHISPER+LANG_ADDON, self,
   logPayload=false) → server chat hook → `ClassifyActionBarFrame` → `ActivateAbilitySlot` →
   `CastGaleArc`. Server-only strings observed on client: `Stormbreak: Gale Arc (rank 1)`,
   HUD `Gale Arc R1 — 24` (p1.2-28/29). The client has no local emitter for these strings —
   this is wire-level proof of server-side accept, not animation.
3. **Zero `MDP:` payload leakage** — count 0 in: server docker logs (full history), client
   `build/bin/logs/wowee.log`, client stdout capture `/tmp/wowee-run.log`, and all ~30
   screenshots (SAY bubbles, chat tabs, whisper tab). See `p1.2-mdp-leak-audit.txt`.
4. **Deterministic replay & out-of-match proofs** — production `MorphDeckProtocolTest.cpp`
   compiled against the real `morphdeck_protocol.h`: **10/10 OK** (`p1.2-protocol-unit-tests.txt`),
   including `ReplayGuardAcceptsOnlyStrictlyNewerRequests` and
   `HookReplayCannotRecastAndOutOfMatchRemembersNothing`. Live corroboration: out-of-match
   key-1 probe (p1.2-47) → no activation, no spell, no MDP.

### Named limitation (honest scope)
- **Ember Bloom (key 2 / slot 1) was never observed casting at runtime.** Slot 1 is empty at
  match start by design (`SeedGaleArc` seeds slot 0 only), so key 2 exercises the same transport
  seam but is silently rejected server-side (frame consumed, no cast, no error, no side effects —
  confirmed in match-4/6/7 frames via neutral transcription). A live Ember Bloom cast would
  require earning the ability mid-match and was NOT captured; slot-1 activation acceptance is
  therefore proven only at the deterministic-test level (same `ActivateAbilitySlot` code path),
  not at the live-GUI level.
- Per-cast server LOG lines do not exist by design (ability feedback is client-directed
  PSendSysMessage/HUD; server logs only `match=` lifecycle). Cast proof therefore rests on
  server-originated chat strings + ledger slices + code-path verification.

### Incidents (audit trail, all handled)
Session lock (resolved; see blocker file) · focus theft ×2 (stray keys cleared unsent) · client
crash ~21:59 (relaunched) · image-model outages and one hallucinated hunt-mirror answer
(rejected; neutral-prompt re-verification used).

### Files
`p1.2-SUMMARY.md` · `p1.2-live-run-timeline.txt` · `p1.2-server-match1-slice.log` ·
`p1.2-server-cast-match-slice.log` · `p1.2-mdp-leak-audit.txt` · `p1.2-protocol-unit-tests.txt` ·
`p1.2-session-lock-blocker.txt` (resolved incident) · `p1.2-*.png` · `p1.2-SHA256SUMS.txt`

Client terminated cleanly at package time; caffeinate guard released.
