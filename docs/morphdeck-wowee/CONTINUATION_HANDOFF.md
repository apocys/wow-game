# WoWee MorphDeck MMORPG — Continuation Handoff

**Prepared:** 2026-07-20  
**Repository:** `https://github.com/apocys/wow-game`  
**Working branch:** `apomac/stormbreak-arena`  
**Implementation baseline:** `16b4d36716da8891404b2002f32e7dfe16222de9`

**Handoff-introduction commit:** `89b31b8`

**Original base:** `4499dee259af866bf5b783d6d2836e9bc7c9e117`

**Sentinel handoff review:** `PASS — 0 blockers` (2026-07-20)

**Canonical progress:** `docs/morphdeck-wowee/MORPHDECK_MMO_PROGRESS.md`  
**Ordered execution plan:** `docs/morphdeck-wowee/REMAINING_EXECUTION_PLAN.json`

## 1. Resume brief

Continue the existing WoWee MorphDeck MMORPG mission. Do **not** restart or reinterpret it as a new game.

- **WoWee is the main game.**
- **Stormbreak is a WoWee battleground**, comparable in product role to Warsong Gulch or Arathi Basin.
- The separate Godot MorphDeck project stays independent. There is no runtime link, shared save, required export, or code dependency between them.
- AzerothCore plus `mod-morphdeck` is authoritative for gameplay state.
- Phase 0 is accepted. Phase 1 is active. The mission is not complete at P1.2 or P1.4 foundations.
- Preserve accepted evidence. Recompute and execute only the remaining acceptance path.
- Close Phases 1–7 with fresh evidence and Sentinel gates to produce the first private playable release candidate.
- Phase 8 is a separately gated content-scale roadmap and is excluded from the first-RC completion calculation.

## 2. Product contract

The release path is:

1. **Stormbreak battleground:** command-free entry, action-bar abilities, two authenticated human clients plus four AI, complete lifecycle, replay, reconnect/abandon, and clean return to the normal world.
2. **Mote identity:** fresh characters start in Slime Form and unlock a reversible server-owned Human Shape early in normal play.
3. **Sky Nursery opening:** a staged first-hour quest chain about the Hunger, preservation through absorption, the forge, the Ruin Belt, and Sky-Nest Alpha.
4. **Creature/absorption loop:** 12 curated launch creatures, Weakened → Absorb, exactly-once card and fragment persistence, collection presentation.
5. **WoW-native spell crafting:** forge UI and four launch recipes integrated with spellbook/action bar, cooldowns, targeting, persistence, migration, and refunds.
6. **PvE slice:** three-room Hollow Larder/Nursery, Broodmother Bunbelle, solo and two-player lifecycle, Sky-Nest Alpha payoff, discoverable optional Stormbreak access.
7. **Private RC:** final UI/keybindings, VFX/audio/accessibility, performance, install/upgrade/rollback, first-hour and Stormbreak player burns, checksummed private artifact.
8. **Post-RC scale roadmap:** five zone packs and growth toward 137 creatures plus a hidden legendary. Do not mark this complete until each pack passes its own gate.

The full PRD and phase acceptance criteria are in `MORPHDECK_MMO_PROGRESS.md`.

## 3. Non-negotiable architecture and safety rules

1. **Server authority:** match state, damage, shields, abilities, rewards, AI, storm, eliminations, and cleanup are server-owned.
2. **Isolation:** temporary Stormbreak HP, levels, abilities, cooldowns, position, Stormglass, and rewards are match-internal. They must not mutate persistent XP, currency, inventory, collection, capture, campaign progress, or economy.
3. **External rewards:** cosmetic only. Stormbreak must not grant character power, mandatory PvE advantage, or gate campaign progress.
4. **Lifecycle proof:** every Stormbreak lifecycle test includes a before/after persistent-state diff by player GUID.
5. **Human Shape:** no new playable race in v1. Use a supported WoW race with a server-authoritative display/aura transformation layer.
6. **Evidence language:** source inspection is `repository-verified`, never `runtime-passed`. Runtime completion requires fresh executable proof.
7. **No false completion:** an intermediate failure or implementation-only pass does not end the mission.
8. **Preserve unrelated changes:** never stage unrelated local files. Historically protected server-side files include `.gitignore`, `tools/wowee/bake_all_palettes.py`, and `tools/wowee/glb2wom_palette.py`.
9. **Model restriction from mission authorization:** planning, implementation, review, and fixes use `claudemax/claude-fable-5` (`fable5`) only, with no model fallback.

## 4. Current truthful status

### Accepted

- **Phase 0: PASS.** Repository/build/release baseline, one-client world entry, two-client normal-world visibility, protocol contract, private artifact, and ownership boundary have accepted evidence and a Sentinel final verdict.
- **Stormbreak C1–C25 baseline:** previously accepted and must not be rebuilt from scratch.
- **P1.1 partial:** command-free Warden **Enter** and **Leave** are live-proven. Gossip **Replay** exists and is unit-covered but still needs a live run. Multiplayer queue completion is not claimed.
- **P1.2 implementation:** server-side action-bar route and two-slot loadout seed are implemented. Slot 2 is **Ember Bloom** at server commit `db80090`.
- **P1.2 key 1 live proof:** physical key `1` → protocol-v1 addon self-whisper → authoritative `Gale Arc R1` is proven. Replay and out-of-match protections are proven for that validated route.
- **P1.4 design:** `docs/morphdeck-wowee/p1.4-shared-match-design.md` defines the minimum server-owned shared-match migration.
- **P1.4 foundations:** pure challenge-queue/roster contracts and the pure match directory/ownership bookkeeping are committed at `ceda897` and `0794650`.

### Still open

- **P1.2 is not closed.** Physical key `2` has not yet been live-proven against a fixed worldserver binary containing `db80090`. Older live evidence used an empty second slot (`None R0`), so it cannot prove Ember Bloom.
- **P1.1 Replay live proof** remains open.
- **P1.3 feedback** remains open.
- **P1.4–P1.7 real multiplayer** remains open. Pure foundations are not a playable two-client match.
- **Phases 2–7** remain open.
- **Phase 8** remains roadmap-only.

### Verification already recorded for the P1.2 implementation

- `StormbreakLoadout.*`: **11/11 PASS**
- `MorphDeckProtocol.*:StormbreakGate.*:StormbreakLoadout.*`: **28/28 PASS**
- Full suite: **11,471 enumerated; 5,985 executed; 5,486 disabled; 0 failures**
- Codestyle: **Everything looks good**
- Artifact: `docs/morphdeck-wowee/evidence/morphdeck-mmo/p1-stormbreak-two-client/p1.2-actionbar/p1.2-slot2-implementation-verification.txt`
- SHA-256: `859a3b4c85279e4f91088f95bdb997889490d30e9aa0283ff5fb7fc60eb674c4`

These test counts are historical evidence. Rerun affected focused and full suites after new changes.

## 5. Recent server commits

| Commit | Meaning |
|---|---|
| `16b4d36` | Archives two-client validation attempts and the dependency-ordered remaining execution plan. Current HEAD. |
| `0794650` | P1.4 stage 2A: pure match directory and lockstep ownership bookkeeping. |
| `ceda897` | P1.4 stage 1: pure roster model and challenge-queue gate primitives. |
| `db80090` | Seeds the second Stormbreak action-bar ability, Ember Bloom. |
| `cd70d5f` | Enforces addon self-whisper transport in a pure hook-level-tested rule. |
| `596e64f` | Records P1.2 protocol-v1 route; live activation was still pending. |
| `9d3ab8f` | Implements protocol-v1 action-bar activation over private addon self-whisper. |
| `e92b447` | Adds command-free Warden gossip Replay. |
| `d37bc63` | Adds runtime-summoned arena Warden for direct gossip Leave. |
| `ea29e44` | Adds command-free Warden entry. |
| `ba795bc` | Adds the versioned shared protocol contract. |

Relevant client history includes `5105fff8` for action-bar activation and `cdd81ac2` for keeping addon self-whisper payloads out of packet-builder debug logs. The local WoWee checkout historically contained unrelated dirty/untracked files; inspect it before any client commit and stage only task-owned paths.

## 6. Exact continuation order

`REMAINING_EXECUTION_PLAN.json` is canonical. Its dependency order is summarized below.

### Step 1 — Close the P1.2 fixed-binary live delta

Rebuild/recreate the worldserver from a binary proven to contain `db80090` or later. With a real WoWee client and physical input:

- Enter a live Stormbreak match.
- Prove the loadout exposes slot 2 as Ember Bloom.
- Press physical key `2`.
- Correlate the client action with exactly one server-authoritative Ember Bloom cast.
- Capture replayed-request rejection and out-of-match inertness.
- Verify zero `MDP:` leakage in visible chat and relevant logs.
- Rerun focused/full tests and codestyle.
- Obtain a fresh Sentinel P1.2 verdict.

Do not accept evidence from the pre-`db80090` image.

### Step 2 — Finish the remaining single-client Phase 1 surfaces

- Live-run command-free Warden Replay.
- Prove replay creates a fresh match ID and does not duplicate result/reward state.
- Implement functional dash, cast, cooldown, and state feedback.
- Keep premium VFX/audio/accessibility polish for Phase 7.

### Step 3 — Reconcile the P1.4 design gate

The design document exists and stage 1/2A code was committed with commit messages claiming a Sentinel design PASS, but a dedicated committed design-verdict artifact is not obvious at current HEAD. Before more shared-match runtime code:

- Review `p1.4-shared-match-design.md` against current `ceda897`/`0794650` foundations.
- Add or locate the explicit Sentinel design verdict artifact.
- Update the design status from `DESIGN — Sentinel gate required` only when that artifact is committed.
- Record any divergence between design and implementation.

### Step 4 — Implement and live-prove P1.4–P1.7

Build the shared match around one server-owned six-contestant roster:

- Two distinct authenticated human GUIDs plus four AI.
- Both real clients correlate the same match ID, generation, roster, and events.
- Ready → countdown → fight → elimination → result → replay → return.
- Human A can affect human B only through authorized server ability paths.
- Per-participant replay guards and ownership remain isolated.
- Disconnect/reconnect and explicit abandon do not destroy the other player's valid state.
- Replay creates a new match ID.
- Both GUID before/after diffs prove normal-world restoration and no persistent power/economy leakage.
- Obtain full Phase 1 Sentinel PASS.

### Steps 5–10 — Phases 2–7 and private RC

Execute the JSON plan without skipping gates:

- Step 5: Phase 2 Slime/Human identity.
- Step 6: staged Phase 3 Sky Nursery quest chain.
- Step 7: Phase 4 twelve-creature absorption and collection vertical slice.
- Step 8: Phase 5 four-recipe spell-crafting vertical slice, then final Phase 3 rerun.
- Step 9: Phase 6 dungeon, alpha, party lifecycle, and complete fresh-account first-hour burn.
- Step 10: Phase 7 polish, accessibility, performance, clean install/upgrade/rollback, rendered player burn, checksummed private release artifact, and final Sentinel PASS.

## 7. P1.4 architecture already agreed

Use `p1.4-shared-match-design.md` as the implementation contract. Core choices:

- One physical arena and at most one live match in v1.
- Separate **practice** and **challenge** Warden routes. Practice forms 1 human + 5 AI immediately. Challenge queues two humans, then forms 2 humans + 4 AI.
- One shared match model; solo is the one-human form of the same model.
- Match-owned timers and map-owned summons, not an anchor human's event queue or summons.
- Humans occupy low roster slots in admission order; AI fill the remaining slots.
- Match-wide records fan out to both clients; personal records stay private.
- Protocol-v1 activation framing remains additive and compatible.
- Per-human return snapshots, cooldowns, shield, loadout, and activation replay watermark.
- Replay for a two-human match means re-queue, never forced rematch.
- Every scheduled callback is guarded by `(matchId, generation)` and resolves GUIDs at use time.

The pure foundations are in:

- `modules/mod-morphdeck/src/stormbreak/stormbreak_roster.h`
- `modules/mod-morphdeck/src/stormbreak/stormbreak_gate.h`
- Stage-2A `Roster::Directory` integration in `modules/mod-morphdeck/src/stormbreak/stormbreak_phase_a.cpp`
- `modules/mod-morphdeck/tests/StormbreakRosterTest.cpp`
- `modules/mod-morphdeck/tests/StormbreakGateTest.cpp`

Do not infer runtime completion from these pure models and bookkeeping seams.

## 8. Canonical document map

Share the entire repository branch if possible. At minimum, give the receiving system these files:

| File | Purpose |
|---|---|
| `docs/morphdeck-wowee/CONTINUATION_HANDOFF.md` | This concise resume document. |
| `docs/morphdeck-wowee/MORPHDECK_MMO_PROGRESS.md` | Canonical PRD, phases, acceptance criteria, and current mission state. |
| `docs/morphdeck-wowee/REMAINING_EXECUTION_PLAN.json` | Machine-readable dependency-ordered continuation plan. |
| `docs/morphdeck-wowee/ACCEPTANCE.md` | Definition of done and evidence standards. |
| `docs/morphdeck-wowee/EVIDENCE_LEDGER.md` | Evidence status ledger. Validate rows against newer focused evidence before relying on stale labels. |
| `docs/morphdeck-wowee/DECISIONS.md` | Product and architecture decision log. |
| `docs/morphdeck-wowee/RISK_REGISTER.md` | Open risks and mitigations. |
| `docs/morphdeck-wowee/SENTINEL_REVIEWS.md` | Review history. |
| `docs/morphdeck-wowee/p1.4-shared-match-design.md` | Shared two-human match design contract. |
| `docs/morphdeck-wowee/STORMBREAK_PROGRESS.md` | Earlier detailed Stormbreak execution/evidence history. |
| `docs/morphdeck-wowee/STORMBREAK_ARENA_ANALYSIS.md` | Arena analysis and product framing. |
| `docs/morphdeck-wowee/STORMBREAK_IMPLEMENTATION_NOTE.md` | Implementation notes. |
| `docs/morphdeck-wowee/evidence/morphdeck-mmo/` | Runtime, build, test, screenshot, hash, and Sentinel artifacts. |

Avoid using root `progress.md` as canonical. It contains older status wording. Also do not rely on a root `goal-state.json`; it was missing/stale in the current checkout. The files above supersede both.

## 9. Bootstrap commands for the receiving system

```bash
git clone https://github.com/apocys/wow-game
cd wow-game
git checkout apomac/stormbreak-arena
git rev-parse HEAD
# The checked-out branch must contain handoff commit 89b31b8 or a descendant.
git merge-base --is-ancestor 89b31b8 HEAD

git status --short --branch
sed -n '1,240p' docs/morphdeck-wowee/CONTINUATION_HANDOFF.md
sed -n '1,520p' docs/morphdeck-wowee/MORPHDECK_MMO_PROGRESS.md
cat docs/morphdeck-wowee/REMAINING_EXECUTION_PLAN.json
sed -n '1,420p' docs/morphdeck-wowee/p1.4-shared-match-design.md
```

If the feature branch is not available remotely, transfer a bundle rather than copying loose files:

```bash
git bundle create wowee-stormbreak-handoff.bundle apomac/stormbreak-arena
# Receiver:
git clone wowee-stormbreak-handoff.bundle wow-game
git -C wow-game checkout apomac/stormbreak-arena
```

Before implementation:

```bash
git status --short --branch
git log --oneline -15
find . -name AGENTS.md -o -name CLAUDE.md
```

Read the nearest repository instructions before modifying code. Do not overwrite or stage pre-existing unrelated changes.

## 10. Evidence protocol for every next acceptance item

For each criterion:

1. Commit task-owned implementation first when acceptance requires commit-pinned evidence.
2. Record exact build/test commands, exit code, environment, commit, and artifact path.
3. Hash immutable evidence where appropriate.
4. Use a real client/server runtime for `runtime-passed` claims.
5. Capture both positive and adversarial negatives: duplicate, replay, stale generation, invalid owner, out-of-match, disconnect, relog, cleanup.
6. For multiplayer, capture both client/session logs and the same server match ID/generation.
7. Capture per-GUID before/after persistent-state diffs.
8. Update canonical progress, evidence ledger, decisions, and risk register.
9. Run Sentinel review. A phase closes only after fresh evidence and Sentinel PASS.

## 11. First prompt to give the other system

```text
Continue the WoWee MorphDeck MMORPG mission from the existing branch. Start by reading:
1) docs/morphdeck-wowee/CONTINUATION_HANDOFF.md
2) docs/morphdeck-wowee/MORPHDECK_MMO_PROGRESS.md
3) docs/morphdeck-wowee/REMAINING_EXECUTION_PLAN.json
4) docs/morphdeck-wowee/p1.4-shared-match-design.md

Repository: https://github.com/apocys/wow-game
Branch: apomac/stormbreak-arena
Required handoff ancestor: 89b31b8

Preserve accepted Phase 0 and Stormbreak evidence. Do not restart. First reconcile the explicit P1.4 Sentinel design-verdict artifact, then close the P1.2 fixed-binary physical-key-2 Ember Bloom proof. Continue the dependency-ordered plan through a private Phase 7 release candidate. Do not claim multiplayer until two distinct real clients share one server-owned match. Label source inspection repository-verified, not runtime-passed. Stormbreak state stays match-internal and external rewards stay cosmetic-only. Every lifecycle test needs a GUID before/after persistent-state diff. Use fable5 only for this mission, no model fallback.
```

## 12. Handoff caveats

- Current server worktree was clean when this handoff was prepared.
- `apomac/stormbreak-arena` is published at `origin` and contains handoff commit `89b31b8`; future continuation commits may advance HEAD.
- The separate local WoWee checkout was ahead of its upstream and contained unrelated modified/untracked files. Treat client commit IDs as provenance, not proof that a clean remote branch is available.
- The P1.2 evidence summary named `p1.2-SUMMARY.md` says PASS for the original key-1 route, but the canonical PRD correctly keeps the overall P1.2 criterion open until key 2 is proven on the fixed binary. The canonical PRD wins.
- A commit message says the P1.4 design received Sentinel PASS, but a dedicated committed verdict artifact was not obvious during handoff inspection. Reconcile this before extending the runtime implementation.
