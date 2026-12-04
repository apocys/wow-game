# WoWee MorphDeck MMORPG — PROGRESS

**Status:** `MISSION_ACTIVE — PHASE_1_IN_PROGRESS; P1.2 IMPLEMENTATION PASS / FIXED-BINARY LIVE PROOF OPEN`\
**Owner:** ApoMac\
**Product decision:** WoWee is the main game. The Godot MorphDeck project stays independent. Stormbreak is a WoWee battleground, comparable in product role to Warsong Gulch or Arathi Basin—not a separate game.\
**Implementation:** AzerothCore + custom WoWee client + `mod-morphdeck`\
**Narrative canon:** MorphDeck Gluttony / The Hunger storyline, adapted into a WoW-readable MMORPG world.

---

## 1. Product contract

The player begins as **Mote**, a slime-like organism carrying a fragment of the Hunger. Within the first ten minutes, the player earns **Human Shape**, a reversible transformation that lets Mote move through the MMORPG world as a human while retaining slime identity and MorphDeck powers.

The game keeps WoW's visual language and combat grammar:

- third-person MMORPG movement, targeting, aggro, parties and dungeons;
- native casts, global cooldown, range, line of sight, auras, interrupts and action bars;
- quests, NPC gossip, loot, inventory, maps and world travel;
- MorphDeck creatures represented first with curated WoW-native models, animations and spell VFX;
- original MorphDeck names, story, collection, absorption and spell-crafting progression.

### Non-negotiable boundaries

1. **WoWee is canonical.** Gameplay state is authoritative on AzerothCore.
2. **Godot is separate.** No runtime link, shared save, required export or code dependency.
3. **Stormbreak is isolated.** Match HP, levels, abilities, cooldowns, position and power progression are match-internal. External rewards may be cosmetic-only; character power, campaign progression and mandatory PvE advantages are forbidden. Every Stormbreak lifecycle test includes a before/after state diff by GUID.
4. **No new playable race in v1.** The underlying character remains a supported WoW race. A server-authoritative display/aura layer provides Slime and Human Shape. This avoids destabilizing character creation, equipment, animation and protocol code.
5. **MorphDeck realm rule for v1.** Every fresh character on the dedicated MorphDeck realm is Mote; no character-creation UI choice is added. A first-login server hook applies Slime Form and the MorphDeck starter spawn.
6. **No arbitrary runtime spell compiler.** Spell crafting combines approved fragments into versioned, server-validated recipes backed by native WoW spell mechanics.
7. **Absorption means preservation.** A MorphDeck creature enters a weakened/capturable state; the player absorbs it through an explicit spell or interaction. It is not presented as ordinary corpse looting.
8. **No chat-command dependency in player flows.** Commands remain QA-only.
9. **Internal release until licensing is cleared.** WoWee artifacts remain local/private, versioned and checksummed. Nothing derived from the third-party client repository or game assets is distributed externally without an explicit ownership/licensing decision.

---

## 2. Target first-hour journey

| Time | Player experience | Systems proved |
|---:|---|---|
| 0–3 min | Wake as a small slime beneath the Cradle Bloom | slime presentation, starter spawn, quest onboarding |
| 3–7 min | Weaken and absorb Purrli instead of killing it | WoW combat, capturable state, Absorb, first card/fragment |
| 7–10 min | Complete the Warden's test and earn **Human Shape** | reversible transformation, persistence, equipment-safe display |
| 10–15 min | Craft **Wind Curl** at a forge and place it on the action bar | recipe validation, fragment consumption, native spell delivery |
| 15–30 min | Complete quests across Sky Nursery and meet the first Gaunt | quest chain, original narrative, mob adaptations, collection |
| 30–45 min | Enter a short party-compatible dungeon and absorb its alpha | instance lifecycle, boss rules, party credit, rare fragment |
| 45–55 min | Refine a two-spell build and defeat the Sky-Nest Alpha | spell synergy, progression, boss encounter |
| 55–60 min | See the first island lose color and fall; unlock Stormbreak access | Act 1 promise, collection payoff, battleground discovery |

**First-hour acceptance (Phase 6 gate):** a fresh player reaches Human Shape without GM commands, crafts at least one usable action-bar spell, absorbs at least three creatures, completes one coherent story arc, and can log out/in without losing progression. Earlier phases may close only their explicitly staged subsystem acceptance; this end-to-end criterion is rerun after Phases 4 and 5 exist.

---

## 3. System architecture

### Server — `mod-morphdeck`

Owns:

- Mote identity, active form and transformation authorization;
- quest/story progression and content-specific hooks;
- weakened/capturable creature state and absorption validation;
- card, fragment, recipe and crafted-spell persistence;
- spell-crafting rules, costs, loadout restrictions and migrations;
- collection progression, rewards and audit events;
- Stormbreak queue, instance, match and cleanup state.

Use AzerothCore-native `CreatureScript`, `PlayerScript`, `SpellScript`, `AuraScript`, quest/gossip and instance hooks. Stormbreak may reuse queue/portal surfaces, but its lifecycle remains owned by `mod-morphdeck`; do not migrate it into core DBC-backed Battleground internals. Long-lived references use GUIDs, not raw pointers. Persist form flags, never raw display IDs; reapply the authorized form aura on login and map change.

### Client — WoWee

Owns presentation and requests only:

- form visuals and transformation feedback;
- MorphDeck collection screen;
- fragment inventory and forge recipe UI;
- crafted-spell tooltips, spellbook/action-bar integration;
- quest/story presentation;
- Stormbreak queue, HUD, result and return surfaces.

The client never decides capture success, recipe validity, damage, cooldowns, rewards or match results. A single versioned client↔server MorphDeck message contract covers collection, forge, crafted-spell/action-bar and Stormbreak presentation; Stormbreak bindings and crafted spells must not create parallel action-bar systems.

### Data/content

- World SQL: quests, NPCs, creature templates/spawns, loot and gossip.
- Characters-DB module SQL: cards, fragments, recipes, crafted spell loadout, active form and narrative flags, installed only through `modules/mod-morphdeck/data/sql`; module-private schema never enters core pending SQL directories.
- Curated visual mapping: MorphDeck creature → approved WoW display/animation/VFX/audio set.
- Custom WOM/WOT/WOL/WCRT assets only where WoW-native reuse cannot meet the art direction.

---

## 4. Acceptance evidence rule

A checkbox closes only with fresh evidence linked in this document:

- unit/integration test output;
- clean client/server build logs;
- SQL verification and migration rerun;
- server event logs with character/match GUID correlation;
- real framebuffer screenshots or video;
- two-client lifecycle transcript where multiplayer is claimed;
- Sentinel review at every phase gate.

A command-only or mocked flow cannot close player-facing acceptance. Evidence runners follow the existing Stormbreak discipline: assertions are pinned to committed HEAD blobs; checked implementation files must be clean; order is **commit implementation → run acceptance → commit evidence log**. Existing Stormbreak proofs are cross-linked rather than copied or rerun without reason.

---

# PHASES

## Phase 0 — Repository, scope and release baseline

**Goal:** establish a safe, reproducible foundation before adding campaign systems.

### Steps

- [x] **P0.1** Inventory server branch, client revision history, dirty files, untracked evidence/tools and ownership.
- [x] **P0.2** Split client release work from new MorphDeck campaign work; preserve unrelated local files.
- [x] **P0.3** Record exact server/client/database start procedure with secrets redacted, including the prebuilt `unit_tests` prerequisite, SQL codestyle remote-branch shim if still required, and commit-before-acceptance ordering.
- [x] **P0.4** Produce a clean arm64 client build and clean AzerothCore module build.
- [x] **P0.5** Verify auth → realm → character list → world login → player spawn.
- [x] **P0.5a** Run a transport baseline with two accounts and two simultaneous real clients: both reach the normal world, occupy one normal-world zone and see each other before any match test.
- [x] **P0.5b** Define and version the MorphDeck client↔server message contract and shared action-bar contract before collection, forge or Stormbreak UX implementation.
- [x] **P0.6** Produce an **internal/private** versioned WoWee client artifact with checksum, release notes and revision compatibility record.
- [x] **P0.7** Record client-code and bundled-asset ownership/licensing status; external publication remains blocked until explicitly cleared.

### Current Phase 0 evidence status — 2026-07-18

| Step | Status | Evidence / next proof |
|---|---|---|
| P0.1 | PASS | `p0-baseline/repository-inventory.txt` pins server `62115d0` and client inventory baseline `9ffd254`; `clean-worktrees.txt` proves isolated detached worktrees were clean at creation. `repository-ownership-classification-20260718.md` classifies every observed modified/untracked path as MorphDeck P0-owned, committed mission fix, pre-existing preserve or operational preserve. Client spline parser fix is separately committed at `02bd19f`; unrelated client parity/expansion/UI changes, parity captures, backup, server Stormbreak evidence/tools and operational state remain excluded and untouched. |
| P0.2 | PASS (baseline) | Clean detached release/build worktrees now exist at both pinned commits without modifying the dirty checkouts; future campaign/release implementation still uses separate named branches. |
| P0.3 | PASS (docs) | `p0-baseline/procedures-and-release-boundary.md` records redacted startup/build/test prerequisites, SQL-codestyle handling and committed-HEAD acceptance order. |
| P0.4 | PASS | Fresh isolated builds passed at pinned revisions: WoWee `9ffd254d36b69576c6a584ded597ffcb6f313544` produced arm64 `wowee` + `wowee_editor` and 32/32 CTest PASS; AzerothCore `62115d0594d4224df98f2a1fcde266dad903f1e4` produced arm64 `worldserver`, `authserver` and `unit_tests`. Server suite: 5968 tests PASS, exit 0. Evidence: `p0-baseline/client-arm64-*`, `server-module-macos-r2*.log`. |
| P0.5 | PASS | Fresh live client reached `SMSG_LOGIN_VERIFY_WORLD` with `state=IN_WORLD`, maintained established auth/world sockets, and wrote a 1280×720 in-client Vulkan framebuffer capture showing the player, terrain and full HUD. PNG SHA-256: `76cdac46e244face47ecbeb6d976f5e82a525327cf9d4270b8c437af6cc6978e`; near-black pixels only 0.006151. Evidence: `p0-baseline/p0.5-one-client-world-entry-20260717.txt`, `p0.7-one-client-world-entry-internal-20260717-192735.png`. The earlier all-black external PNG was a macOS capture-path failure, not a renderer failure. No credentials or `login.cfg` values were read. |
| P0.5a | PASS | At `2026-07-18T01:50:29Z`, two distinct clients (PIDs `95559` and `38051`) simultaneously held established world sockets; client B independently logged `SMSG_LOGIN_VERIFY_WORLD state=IN_WORLD`. `two-clients-in-world-after-spline-fix.png` shows both separate windows rendering non-black world frames concurrently with the counterpart avatar visible in the shared scene; `client-b-in-world-after-spline-fix.png` independently confirms client B's rendered in-world state. The sanitized post-fix log check reports no WotLK spline parse failures or lost `UPDATE_OBJECT` blocks. Sentinel verdict: PASS. Evidence: `phase0-spline-fix/two-client-runtime-proof.txt`, `two-clients-in-world-after-spline-fix.png`, `client-b-in-world-after-spline-fix.png`, `post-fix-log-check.txt`, `sentinel-p0.5a-verdict-20260718.md`. No credentials or `login.cfg` values were inspected. |
| P0.5b | PASS | `modules/mod-morphdeck/src/morphdeck_protocol.h` defines protocol v1 and one shared action-bar route for crafted spells and Stormbreak abilities. `MorphDeckProtocol.*` ran 4/4 PASS, including a deterministic encode/decode round trip and rejection of version drift, unknown messages and invalid slots. Evidence: `p0-baseline/morphdeck-protocol-reconfigure.log`, `morphdeck-protocol-build.log`. |
| P0.6 | PASS | Private macOS arm64 artifact created at `~/Documents/WoWee-private-releases/wowee-macos-arm64-p0-20260717-client-9ffd254-server-62115d0.zip` (66,676,835 bytes; 239 files; SHA-256 `80ea17eaeb37effcef2e4077d0831b6300bd8e897e88eb6e966ceb6f79a54d58`). It records client `9ffd254d36b69576c6a584ded597ffcb6f313544`, server `62115d0594d4224df98f2a1fcde266dad903f1e4`, release notes, dependencies and protocol v1 compatibility. Named archive/member, payload-content and Mach-O private-path scans returned zero matches; internal and archive checksums PASS. Evidence: `p0-baseline/private-release-artifact.txt`, `private-release-scan.log`. No external upload occurred. |
| P0.7 | PASS (docs) | GPLv2 server, MIT client software, and all-rights-reserved Kelsi Davis audio boundary recorded; external publication remains blocked. |

### Acceptance

- [x] Worktrees are classified; no unknown file is deleted, overwritten or silently committed.
- [x] Fresh build succeeds from documented revisions.
- [x] Client reaches `SMSG_LOGIN_VERIFY_WORLD` and renders the player in-world.
- [x] Internal artifact contains no credential, local login config or private path, verified by named archive-member, payload-content and Mach-O private-path scans with zero matches.
- [x] Internal client revision and server-compatible revision are recorded; no external upload or third-party push occurred.
- [x] Two simultaneous real clients pass the normal-world transport baseline.
- [x] Versioned MorphDeck message/action-bar contract exists and has one dummy round-trip probe.

**Gate:** no campaign implementation until client/server baseline is reproducible.\
**Evidence:** `evidence/morphdeck-mmo/p0-baseline/` (`README.md`, `repository-inventory.txt`, `procedures-and-release-boundary.md`)\
**Sentinel:** Final Phase 0 PASS received 2026-07-18. Phase 0 closed; Phase 1 may begin. Evidence: `evidence/morphdeck-mmo/p0-baseline/sentinel-phase0-final-verdict-20260718.md`.

---

## Phase 1 — Stormbreak as a real WoWee battleground

**Goal:** close only the player-facing delta left after `STORMBREAK_PROGRESS.md` C1–C25, without rebuilding already accepted match logic. Existing proofs under `evidence/stormbreak-phase-a/`, `stormbreak-phase-e/` and `stormbreak-phase-f/` remain canonical and are mapped below.

### Existing-proof reconciliation

| Step | Existing proof | Remaining delta |
|---|---|---|
| lifecycle, six-contestant match, result/replay/cleanup | C1–C25 and 25/25 acceptance | re-verify only after player-surface changes |
| disconnect/reconnect | existing C8 runtime evidence | add second-human correlation and explicit abandon path |
| live client + bot combat | C24 live-proven | replace one-human-plus-bots proof with two authenticated human clients + four AI |
| world discoverability | not covered | new portal/NPC/queue surface |
| command-free abilities | not fully covered | new shared action-bar bindings |

### Steps

- [ ] **P1.1** Add world portal/NPC, queue/join surface and server authorization.
  - *Status 2026-07-18:* Warden gatekeeper NPC (entry 900111) live-proven for command-free gossip **Enter** and **Leave** (server d37bc63, `evidence/morphdeck-mmo/p1-stormbreak-two-client/p1.1-warden/`). Command-free gossip **Replay** added to the same in-arena Warden surface via the shared `ReplayStormbreak` transition (extracted verbatim from the accepted `.stormbreak replay` body; Gate contract extended with `Request::Replay`/`Verdict::ReplayOk`, pinned by `StormbreakGate.*` 7/7, full unit suite 5,979 passed / 0 failed). Gossip Replay is unit-covered but not yet live-run; multi-player queue semantics remain open pending P1.4 (single-player sessions are the current server model).
  - *Status 2026-08-07 (command-free Replay LIVE — P1.1 transition surface closed):* the missing piece was client-side, not server-side: `world_entry_probe` had no gossip transport, so every prior Replay proof fell back to `.stormbreak replay`. Added `--gossip-seq "MS=ENTRY:LABEL;..."` (WoWee `4bc6aae2`) — resolves the creature's live GUID from the update stream, sends `CMSG_GOSSIP_HELLO`, parses `SMSG_GOSSIP_MESSAGE`, and answers with `CMSG_GOSSIP_SELECT_OPTION` using the **server's own** menu/option ids (latches dropped on `SMSG_NEW_WORLD`, since the Warden exists both as a map-0 spawn and a per-match arena summon). Live capture (server `18edf26`): Enter selected from the 1-option out-of-match menu → `NEW_WORLD map=44` → `ROSTER match=M2`; then the arena Warden's 2-option menu (`Leave`/`Replay`) → Replay → `ROSTER match=M3` with a distinct reward seed → `RESULT placement=1 time_ms=22001` → `NEW_WORLD map=0`. Evidence: `p1.1-warden/p1.1-command-free-gossip-README.md`, `p1.1-gossip-command-free-enter-replay-20260807.log`. **Bug this caught:** Storm Wisp (900102), designed as a fragile passive pickup, shipped level 80 / faction 14 / default aggro AI and live one-shot the arena (429 dmg on elites, 364 on a player with 136 max hp), deciding every match at `time_ms~1000` before the player could act — fresh matches included. Fixed to level 5 + `NullCreatureAI` + `CANNOT_ENTER_COMBAT` (still attackable/killable for `ConsumeDeadWisps`); post-fix matches run 22–26 s with the player surviving. Replay also now full-heals the player (session model reset hp, but defeat settles from the real Unit). Unit suite 6,058 passed / 0 failed.
- [ ] **P1.2** Use the Phase 0 shared action-bar contract to replace player-facing chat abilities with dedicated bindings.
  - *Status 2026-07-18:* WoWee client commit `398e1d0c` (WoWee repo) lands the native binding surface: rebindable `TARGET_NEXT_FRIENDLY` (G, plus Ctrl+Tab friendly PLAYER+NPC cycle with Shift reverse) and `INTERACT_WITH_TARGET` (T) sharing the right-click interact semantics through one dispatch adapter (`target_input_dispatch.hpp`, `friendly_target_cycle.hpp`). Runtime and tests consume the identical adapter; focused tests 61 assertions / 21 cases, suite 34/34, Sentinel re-review PASS.
  - *Status 2026-07-18 (later):* protocol-v1 action-bar activation route implemented end-to-end. Server 9d3ab8f: `morphdeck_protocol.h` gains `MDP:w0..w5` text framing (pure re-encoding — `DecodeText` defers all semantics to the single `Decode`/`IsValid` gate), `ActionBarActivation` builder, and `IsNewerRequest` replay-guard predicate; `stormbreak_phase_a.cpp` extracts `ActivateAbilitySlot` (verbatim C12/C13 `HandleAbility` body — `.stormbreak ability` now delegates) and adds the `ActionBar` PlayerScript on `PLAYERHOOK_CAN_PLAYER_USE_PRIVATE_CHAT`, consuming sender==receiver LANG_ADDON self-whisper frames pre-echo (zero visible chat), replay-guarded via `State::lastActivationRequest`, dispatching through the same `CastAbility` authority as command and rival AI. Client (WoWee `5105fff8`): `activationLine` framing helper, `sendAddonSelfWhisper` transport (WHISPER+LANG_ADDON to self, no echo/history/log), keys 1/2 mapped while a match is live (consumed vs. normal spell bar). Tests: `MorphDeckProtocol*` 7/7 (round-trip, malformed/semantic rejection, replay guard), full unit suite 5,982 passed / 0 failed; client focused 143 assertions / 21 cases, ctest 34/34; `worldserver` + `wowee` builds green. Live in-match activation via the new route NOT yet run — that is the remaining P1.2 acceptance step.
- [ ] **P1.3** Add functional dash/cast/state feedback; premium VFX/audio/accessibility polish remains Phase 7.
  - *Status 2026-07-18:* client-side target/interact feedback routes shipped in `398e1d0c` (loot/gossip/attack/game-object routing incl. spirit-healer exception). Dash/cast feedback for Stormbreak abilities remains open.
  - *Status 2026-08-07 (cast/state feedback LIVE on the non-chat HUD seam):* the server already routed every transient ability message through `SendHud` → `SendAreaTriggerMessage` (`SMSG_AREA_TRIGGER_MESSAGE` `0x2B8`) instead of chat, so the mode is playable with the chat window closed — but nothing proved it reached a client, because `world_entry_probe` decoded chat and ignored `0x2B8`; every prior capture could only show the SBREC **chat mirror**, which proves nothing about the HUD. Added a `0x2B8` decoder to the probe (prints `HUD: <text>`). Live-proven across three complete matches (`p1.3-feedback/`, server `afdfb3c8f6a1+`): **match state** (`Stormbreak — 3/2/1`, `FIGHT!`, `Loadout: Gale Arc R1 / Ember Bloom R1`, `Rival down — N remain`, `You win!`, `Placement 1 — 1 eliminations, 0 creatures`); **cast feedback on both action-bar slots** driven by protocol-v1 `MDP` frames with no chat command — key 1 → `Gale Arc — no target`, key 2 → `Ember Bloom R1 — 18`, i.e. a hit reports family+rank+damage and a whiff reports *why*; and **cooldown state under refusal** — repeated key-2 presses yield `Ember Bloom — 6.0s / 5.0s / 4.0s / 3.0s / 2.0s` decrementing against the `EmberBloomCooldownMs = 7000` authority, followed by `Ember Bloom ready` when the `ScheduleReadyCue` closure lands. Input validation also reports through the HUD (`Slot must be 0 or 1`). **Scope note:** the P1.3 wording says "dash", but Stormbreak's shipped vocabulary is Gale Arc / Ember Bloom / Dewguard / Rootsnare — there is no dash ability; the movement-feedback counterpart that exists is Rootsnare's slow + restore (`ROOT`/`ROOTEND`). No dash surface is claimed. Premium VFX/audio/accessibility remains Phase 7.
  - *Note:* two-client acceptance (P1.4–P1.6) NOT claimed — no evidence yet.
- [ ] **P1.4** Support two authenticated human clients in one match; fill remaining contestant slots with four AI for the six-contestant contract.
  - *Status 2026-07-20 (repository-verified, NOT runtime-passed):* design gate closed — `p1.4-shared-match-design.md` has a committed Sentinel PASS verdict (0 blockers, divergence D-1: Replay must mint a fresh MatchId, reconciles at the replay-site migration; see `evidence/morphdeck-mmo/p1-stormbreak-two-client/p1.4-design/sentinel-design-verdict-20260720.md`, SR-2026-07-20-012). Staged implementation per design §8: **stage 1** (`ceda897`) pure roster model + challenge-queue gate primitives; **stage 2A** (`0794650`) pure `Roster::Directory` + lockstep phase_a ownership bookkeeping (no gameplay reads); **stage 2B-core** (this commit) first gameplay reads of the directory — `StartMatch` hard-fails a session with no directory match, `reward_seed` minted from `Roster::RewardSeed(matchId, generation)`, server log lines keyed by GUID-free `Roster::MatchKey` ("M<id>:<gen>") when the directory knows the GUID, refused `Enroll` loudly logged (design NB-6), and the additive `ROSTER` wire record (protocol vocabulary 28→29) emitted at match start with match id, own slot, and the actual slot→kind:name layout. Solo SBREC stream unchanged except the additive ROSTER record and the new reward_seed value. Tests: `StormbreakRoster.*:StormbreakAbility.*` 46/46, full unit suite 11,500 enumerated / 6,014 passed / 0 failed, codestyle clean. Remaining for 2B: TaskScheduler timer migration, map-owned summons/owner resolution, D-1 replay fresh-MatchId; two-client runtime NOT claimed.
  - *Status 2026-07-20 (stage 2B-2 first slice, repository-verified, NOT runtime-passed):* the 2B-core acceptance review's notes N-1/N-2/N-3/N-5 resolved (SR-2026-07-20-013; N-4 resolved by that entry itself): the CLEANUP log line now captures its `MatchKey` prefix before `Directory::Close`, so every lifecycle line of a match greps under one `match=M<id>:<gen>` key (N-1); `Roster::RosterRecord` takes explicit-slot entries, so a partially-summoned field states its REAL ledger slots on the wire instead of compacting (N-2); ROSTER is emitted before FIGHT, matching design §5/§7 formation order (N-3 — was after FIGHT; rival summons now precede the FIGHT record inside `StartMatch`, and an all-summons-failed match aborts before any FIGHT record is sent); a refused human `Enroll` at enter now recovers by closing the stale match and retrying once, with the unrecoverable path closing the fresh match so nothing leaks and `StartMatch` hard-fails the desync (N-5). First match-owned timer seam migrated per design §8 stage 2: the countdown chain moved off `player->m_Events` onto a module `TaskScheduler` pumped by a new `MatchPump` WorldScript (`OnUpdate`), cues gated by `MatchDirectory.GuardHolds(matchId, generation)` — the directory guard's first gameplay read; a replay whose session has no directory match now schedules under match id 0 and hard-fails at match start instead of silently proceeding (stage-2A review NB(4)). Tests: `StormbreakRoster.*:StormbreakAbility.*` 48/48 (+2: real-slot gaps pin, stale-index recovery pin), full unit suite 11,502 enumerated / 6,016 passed / 0 failed, codestyle clean. Remaining for 2B-2: in-match tick chains (storm/result/ability closures) onto MatchScheduler, map-owned summons/owner resolution, D-1 replay fresh-MatchId; two-client runtime NOT claimed.
  - *Status 2026-07-20 (stage 2B-2 arrival/cleanup gate, Sentinel PASS, NOT runtime-passed):* match-owned countdown cues now wait for a connected, in-world player on `ArenaMap`; timeout is exactly bounded at probe 30 using `TaskContext::GetRepeatCounter()`. Disconnect/timeout performs loud owned cleanup, while stale-generation callbacks are drop-only and cannot erase a renewed successor session/match. `COUNTDOWN_ABORT`/`COUNTDOWN_DROP` separate teardown from stale-work diagnostics. Sentinel SR-2026-07-20-014 PASS at `afacf15`; 31/31 StormbreakRoster tests and full unit binary 6,031 passed / 0 failed.
  - *Status 2026-07-20 (stage 2B-2 in-match timer slice, repository-verified, NOT runtime-passed):* `StormTick`, `StormPhaseAdvance`, `ResultTick`, `EndMatch` (including delayed cleanup), and `RootsnareRestoreTick` now run on module `MatchScheduler`, carrying captured `matchId+generation`. Every callback applies the pure deferred-action guard before runtime mutation; stale work is drop-only and cannot close or mutate a renewed successor. Focused pure tests pin run/drop policy and successor preservation. Fresh verification: `StormbreakRoster.*` 33/33, `StormbreakAbility.*` 21/21, full unit binary 11,519 enumerated / 6,033 passed / 0 failed, `git diff --check` clean. Remaining 2B work: map-owned summons/owner resolution and D-1 replay fresh-MatchId; two-client runtime NOT claimed.
  - *Status 2026-08-06 (stage 2B-2 map-owned summons/owner-resolution slice, repository-verified, NOT runtime-passed):* rival summons moved off `player->SummonCreature` onto `player->GetMap()->SummonCreature(..., summoner = nullptr)`, so the field belongs to the MATCH rather than to whichever human triggered the start — one human leaving can no longer drag the shared summons down with them, and the match cleanup path stays the single despawn authority. The player-path's two post-Map steps are replayed explicitly to keep behaviour byte-identical: `SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN)` (the map overload does NOT apply it, and `InitStats` rewrites a duration-0 manual summon to `TEMPSUMMON_DEAD_DESPAWN`, which would have self-despawned rivals on death and silently broken the GUID-keyed ELIM/reward lookups) and `SetPhaseMask(player->GetPhaseMask(), true)` (a summonerless map summon otherwise lands in `PHASEMASK_NORMAL` instead of inheriting the summoner's phase). `OwnerSlotOf` now resolves through `MatchDirectory.ParticipantOf` first, accepting only non-human participants, and falls back to the session `bots` scan: the session array is session-scoped and can only ever name its own human's rivals, so in a two-human match the other side's session would have attributed every rival action to `Ledger::InvalidSlot`. Rivals enroll at `Roster::BotSlot(1, i) == i + 1`, so the H=1 practice runtime resolves the identical slots and the solo SBREC stream is unchanged. Fresh verification: `StormbreakRoster.*` 35/35 (+2: cross-session rival owner resolution, renew drops rival owners but keeps humans), `StormbreakAbility.*` 21/21, full unit binary 11,521 enumerated / 6,035 passed / 0 failed, cpp codestyle "Everything looks good", `git diff --check` clean. Remaining 2B work: D-1 replay fresh-MatchId; two-client runtime NOT claimed.
  - *Status 2026-08-06 (stage 2B-2 D-1 replay fresh-MatchId slice, repository-verified, NOT runtime-passed):* the Sentinel design divergence **D-1 is now closed**. Practice Replay mints a fresh generation AND a fresh MatchId per design §6.1/§9: new `Roster::Directory::Replay(matchId, generation)` closes the finished match and opens a successor, carrying the humans across at their existing slots and dropping every non-human (whose summons the replay body already despawned). Close-before-reopen is deliberate — it frees the humans' index entries so the re-enroll cannot be refused by the stale index. `Replay` on an unknown match returns nullptr, so a desynchronized session keeps match id 0, no guard holds, and `StartMatch` still hard-fails instead of proceeding on invented ownership (stage-2A review NB(4) preserved). The safety contract strengthens rather than weakens: a capture taken under the old pair now mismatches on BOTH id and generation, so stale deferred work remains drop-only and cannot touch the successor. The REPLAY log line now captures the FINISHED match's key BEFORE the directory swap (`MatchLogKey` resolves the id by GUID, so post-swap it would have paired the NEW id with the prior generation and emitted a key belonging to no real match) and additionally reports `next_match=<id>`, so the two practice runs are separately greppable and the hand-off is explicit — the same capture-before-mutate rule the CLEANUP line follows (N-1). Fresh verification: `StormbreakRoster.*` 39/39 (+4: fresh-id/fresh-gen pin, stale-capture-cannot-hold pin, unknown-match refusal pin, H=2 both-humans-carried pin), `StormbreakAbility.*` 21/21, full unit binary 11,542 enumerated / 6,056 passed / 0 failed, cpp codestyle "Everything looks good", `git diff --check` clean. With this slice stage 2B-2's implementation checklist is complete (tick-chain migration, map-owned summons/owner resolution, D-1); two-client runtime still NOT claimed — P1.5 remains the runtime gate.
  - *Status 2026-08-06 (stage 2B-2 acceptance review — CRITICAL defect found in 8480a73 and fixed, repository-verified, NOT runtime-passed):* the adversarial acceptance review of the three 2B-2 commits caught a **critical regression introduced by the map-owned-summons slice (`8480a73`) that the unit suite could not see**. Making the rivals map-owned (`summoner = nullptr`) deliberately cut the summoner link, but EVERY rival/PvE AI path still resolved its owning session through `summon->GetSummonerGUID()` — which is now `ObjectGuid::Empty`. Affected seams: `RivalCastDecision` (all ability casts), `JustEngagedWith` (AGGRO records), `DamageTaken` (player-retaliation strike-back), `JustDied` (PvE + rival kill attribution, i.e. rewards and ELIM credit), `MaybeRecover` (RECOVER/disengage), `MaybeWardenPulse` (warden telegraph + pulse damage), the AIDODGE record, and `OwningState()`. Every one would have early-returned: **the rivals would have stood completely inert in a live match while all 6,056 unit tests still passed green** — the defect was invisible to pure model tests and would only have surfaced at the P1.5 two-client runtime gate. Fix: a single new authority `OwningHumanOf(Creature const*)` resolves creature -> owning human via the directory (`FindByParticipant` -> the match's human participant), with a legacy session-scan fallback so a creature the directory never enrolled still resolves instead of silently going inert; all nine call sites migrated off `GetSummonerGUID`. For H=1 it returns exactly the summoner the old call returned, so the solo SBREC stream stays byte-identical. Two regression tests pin the directory half of the contract (every rival resolves back to its match's human; a shared H=2 match resolves from either side and never cross-wires to another match's human). Fresh verification: `StormbreakRoster.*` 41/41 (+2), `StormbreakAbility.*` 21/21, full unit binary 11,544 enumerated / 6,058 passed / 0 failed, cpp codestyle "Everything looks good", `git diff --check` clean. **Lesson recorded:** a green unit suite is not evidence for seams that only execute in a live match; changing object ownership requires auditing every consumer of the ownership link, and the review that catches it must be adversarial.
  - *Status 2026-08-06 (stage 2B-2 H>=2 hardening of the owner seam, repository-verified, NOT runtime-passed):* self-audit of the `657af4e` fix under the H=2 question. `OwningHumanOf` returned the **first** human participant of the match, but its callers use that human for **two different purposes**: the SBREC chat target AND the `State` whose `bots` array they index. Those coincide only while a match has one human. Today they always do — the sole enroll site is `HumanSlot(1, 0)` at entry, so no second human is ever enrolled and the seam was correct in practice — but it would have become a wrong-client/wrong-ledger defect the moment the shared-match join path lands, and it would only ever have shown up in a live two-client run. Hardened at `9e178e0`: a match with a single human keeps the O(1) first-human answer (byte-identical to the previous behaviour and to the pre-`8480a73` summoner answer), while a multi-human match resolves through the session that actually **tracks** the creature and only then falls back to the first enrolled human. Fresh verification: full unit binary 11,544 enumerated / 6,058 passed / 0 failed, cpp codestyle "Everything looks good", `git diff --check` clean. **Review-process gap, recorded honestly:** two consecutive acceptance reviews of stage 2B-2 ended mid-investigation without issuing a PASS/FAIL verdict (the first did surface the critical `GetSummonerGUID` regression before stopping). Stage 2B-2 therefore carries **no formal acceptance PASS**; the findings above come from the first review plus a direct self-audit. This gap is carried explicitly into P1.5 rather than being papered over, and P1.5's two-client runtime remains the only thing that can prove the rival AI actually executes.
  - *Status 2026-08-06 (stage 2B-2 acceptance verdict recovered — the gap above is now CLOSED):* the acceptance review had in fact written a complete verdict to `docs/morphdeck-wowee/evidence/morphdeck-mmo/p1-stormbreak-two-client/p1.4-design/sentinel-acceptance-verdict-2b2-20260806.md` before its run ended without announcing it; the earlier "no formal PASS" entry above reflected that reporting failure, not a missing review. **Verdict: PASS-WITH-NOTES** — explicitly *"as scoped (b04df17 + 8480a73 + 18a5156 alone) this would have been a FAIL"*, passing only because `657af4e` landed during the review window. It records the inert-rival regression as BLOCKER #1 (resolved), four non-blocking notes (N-1 stale baseline figures, N-2 doc wording clean, N-3 nested enroll-retry duplication, N-4 the fallback scan can mask a future directory-enrollment regression), and independently confirms D-1 fresh-MatchId, the drop-only behaviour of every stale deferred callback, `TEMPSUMMON_MANUAL_DESPAWN` genuinely in force under the map-owned path, and single-despawn-authority with no leak path. Its residual concern is retained in full: directory-model tests prove the ownership *lookup*, never that the `RivalAI` hooks call it correctly in a live map context. An author addendum appended to that same file covers `9e178e0` (which post-dates the verdict) and is marked as self-audit, not independent review. **Process lesson recorded:** three consecutive review runs ended without surfacing a verdict, and two of those were reported as "no verdict" when a written one already existed on disk — check the evidence directory before concluding a review produced nothing.
  - *Status 2026-08-07 (stage 2B-2 acceptance notes N-3/N-4 closed, repository-verified, NOT runtime-passed):* the two remaining non-blocking notes of the acceptance verdict are now addressed, so nothing of that review is left open except its residual concern (live-map hook behaviour), which only a two-client runtime can settle. **N-4 was the substantive one:** `OwningHumanOf`'s session-scan fallback keeps a rival resolvable when its directory enrollment was refused, so the AI never goes inert — correct resilience, but it also *masks* an enrollment regression: every rival keeps behaving normally while the directory quietly loses them, and the only trace is a `LOG_ERROR` at summon time that nothing re-checks. Given that this very review's central finding was a defect invisible until a live match, the masking is a second-order instance of the same risk pattern. Added the pure `Roster::MeasureDrift(match, tracked) -> Drift{tracked, missing, misslotted}`: the session's `bots` array (where the array index **is** the ledger slot, which is exactly what `OwnerSlotOf` reads back) and the directory's participant list are two ledgers of the same field, so they are now *measured against each other* instead of assumed consistent. `StartMatch` reports it once, at the point the field is fully formed, as a match-keyed `DRIFT tracked=N missing=N misslotted=N` line — **the clean case is stated too**, so a future regression is a change in a printed number rather than the absence of a line nobody was watching. A dirty measurement additionally logs *which* mode: not-enrolled vs. enrolled-at-the-wrong-slot, which are different failures (the latter makes `OwnerSlotOf` return a real-but-incorrect slot and silently misattribute eliminations and rewards). Observability only — no gameplay read/write, no wire change. **N-3:** the three-deep enroll-refused retry at the entry site is extracted to `EnrollHumanOrRecover`, so the two near-duplicate `LOG_ERROR` + `Enroll` blocks live in one place and a future edit cannot update one branch and miss the other; behaviour is unchanged from the 2B-core N-5 response. (N-1 and N-2 needed no code: N-1 was stale baseline figures, N-2 came back clean.) Tests: 4 new drift pins — clean baseline, the exact masked-regression scenario N-4 warns about, wrong-slot vs. missing separation, and unsummoned gaps + unknown-match — with `StormbreakRoster.*:StormbreakAbility.*` 66/66, full unit binary 11,548 enumerated / 6,062 passed / 0 failed, `git diff --check` clean (`dd93421`). Two-client runtime still NOT claimed.

- [ ] **P1.5** Test ready/countdown/fight/elimination/result/replay/return with both clients and correlate the same match GUID/events across both session logs.
- [ ] **P1.6** Reuse and cross-link C8 disconnect/reconnect proof, then add a two-human rerun and explicit abandon path.
  - *Status 2026-08-07 (abandon path CLOSED; two-human rerun still blocked on the matchmaking decision):* the abandon path was taken first because it is the only P1.6 part needing no matchmaking call from Kira. Driven entirely through the Warden's command-free gossip option **"Leave the Stormbreak."** — no `.stormbreak` command in the tested route. **It immediately found a real teardown-contract violation that every prior P1.7 run had missed:** entering at 136 hp, fighting, then abandoning returned the player to the exact entry point with run speed restored (`RUNSPEED 7`) but with the arena's damage still on them — and since `Cleanup` runs *before* the return teleport, the wounded state was **persisted to the character row** (`hp=126` in the open world). Root cause: teardown was strictly weaker than replay. `RestorePlayerLife` full-heals only the **dead** player (`ResurrectPlayer(1.0f)` behind an `IsAlive` guard), so a player walking out *alive-but-wounded* was never touched; the replay seam already solved exactly this case with `RestorePlayerHealth` and `Cleanup` simply never got it. The damage comes from arena-only sources (storm ticks, rivals, Warden pulse), so it is match state leaking into normal MMORPG play. **Why P1.7 never caught it:** every earlier teardown run ended in VICTORY, and the win path leaves the player full — abandon is the only exit where a wounded living player leaves the arena. Fixed by giving `Cleanup` the same restore as replay; verified live on a rebuilt worldserver with the identical scenario, demonstrably wounded at the moment of abandon (`PLAYER HP 118`) and the row back to `hp=136` at the entry point. Full suite 6058 passed / 0 failed, Stormbreak 141/141, worldserver build clean (commit `82f18e6`, evidence `p1.6-abandon/`). *Honest limit:* the restore is evidenced by the **persisted character row**, not a client read-back — no post-teardown health push appears in the probe stream, the same `UNIT_FIELD_MAXHEALTH` blindness already recorded in P1.7. **Still open in P1.6:** the two-human rerun and the C8 cross-link, both gated on the matchmaking decision (auto vs on-invite).
- [x] **P1.7** Re-verify that all temporary state is removed and normal-world position/stats are restored, including cosmetic-only external reward classification.
  - *Status 2026-08-07 — FULLY CLOSED as of 08:55 (run-speed + position + HP restore all PROVEN LIVE client-side; reward classification audited):* the last two open items were closed later the same day — (a) **HP**: the P1.6 abandon path exposed that teardown restored *less* than replay did (`RestorePlayerLife` full-heals only the DEAD player), so a player leaving alive-but-wounded carried arena damage into the open world and had it persisted; fixed in `82f18e6`, and the client-side max-health blindness that forced every HP claim to lean on the character row was itself a probe bug, fixed in probe `48d06d1f` — the client now reads `136/136 → 124/136 wounded → 136/136 restored` end to end. (b) **Reward classification**: audited to zero — no `GiveXP`/`ModifyMoney`/`AddItem`/`SendMail`/quest or skill APIs anywhere in mod-morphdeck, and no `CharacterDatabase`/`WorldDatabase` writes from the Stormbreak subsystem, so Stormbreak rewards cannot touch external progression. A follow-up sweep for other player-unit mutations of the same class found only health and run speed (no auras, no `CastSpell`, no display/faction/power changes on the player), so the teardown contract's surface is now fully enumerated and each item is proven restored. Original status follows. The most fragile part of the teardown contract is run speed — a rival Rootsnare drives the player's `MOVE_RUN` to `RootsnareSlowRate` (0.55x) and the deferred restore closure is generation/ended/session-guarded, so it deliberately **no-ops at teardown**; a snare still live at match end would strand the player below normal speed in the open world if the runtime trusted that closure. The code restores unconditionally (`RestorePlayerRunSpeed`), but reading code is not proof, so the probe now decodes `SMSG_FORCE_RUN_SPEED_CHANGE` (`0xE2`, filtered to the probe's own GUID). Live capture (`p1.7-teardown/`, server `afdfb3c8f6a1+`): baseline is `7.0` and `3.85` is exactly `7.0 * 0.55`. Two snares apply and expire normally (`RUNSPEED 3.85` → `ROOTEND restored=1` → `RUNSPEED 7`), then a third applies and the match ends while it is **still live** — `RUNSPEED 3.85` with **no matching `ROOTEND`** — and the player is still pushed back to `RUNSPEED 7` before `NEW_WORLD map=0`. That is the exact case the guarded closure cannot handle, so the unconditional restore is proven at runtime rather than asserted. Position restore lands in the same line: return to `-8945.5,-127,83.53 / 4.35245`, byte-identical to the pre-match `VERIFY_WORLD PASS`. Server cleanup for both matches reports full despawn: `session_erased=1 restore=1 bots=5/5 wisps=3/3 pve=12/12/10/10 caches=5/5 gate=1/1 boundary=24`. A second run adds the **HP restore** read: the probe previously tracked only the current *target*'s health, so the player's own `UNIT_FIELD_HEALTH` was never read back — now printed as `PLAYER HP`. Capture shows `136` (arena full) → `118/108/86/78/70/66` under damage → `104` (mote heal) → `You win!` → **`136` restored** → `NEW_WORLD map=0`, so `RestorePlayerLife` is confirmed against the client's own view and `136` matches the server's `real_maxhp=136`. *Probe limitation stated rather than hidden:* `UNIT_FIELD_MAXHEALTH` (index 32) never appears in those blocks, so the log reads `PLAYER HP <n>/0` — the `/0` is a **missing field, not a zero max**; max-health restore remains inferred from server-side `real_maxhp`. **RESOLVED 2026-08-07 (probe `48d06d1f`):** this was a probe bug, not a protocol gap — the probe read its own `UNIT_FIELD_MAXHEALTH` only in the `VALUES` branch, but an unchanged field is never sent as a `VALUES` delta, so max health only ever arrives in the player's own **CREATE** block (login, and after each teleport/`SMSG_NEW_WORLD`), which the probe never inspected for self. The single value the teardown contract needed was structurally unobservable. Self health/max is now reported from both branches and the client reads real values end to end: `136/136` login → `124/136` wounded in-match → `136/136` after the return teleport (`p1.6-abandon/p1.6-abandon-client-maxhealth-20260807.log`). Max-health restore is no longer inferred; the older P1.7 logs predate the fix and still show `/0`. A third run covers the **mid-match disconnect**, the worst teardown path: the socket is closed at 16s **while a Rootsnare is live** (`RUNSPEED 3.85` + two `SBREC ROOT slow_rate=0.55`). The server tears the match down anyway — `match=M4:4 CLEANUP session_erased=1 restore=1 bots=5/5 wisps=3/3 pve=6/6 caches=5/5 gate=1/1 boundary=24`; note `pve=6/6` rather than `10/10`, i.e. the counter reports N/N against what had actually spawned by the cut, so cleanup is computed rather than a hardcoded expectation. Reconnecting shows `CHAR name='Morphhero' map=0 pos=-8945.5,-127,83.53` **in the character list itself**, so the restore was persisted to the DB and not merely applied to a live session, followed by `VERIFY_WORLD PASS` at the same coordinates and 20s in-world with no `RUNSPEED 3.85` push and no arena HUD traffic. *Honest reading of that negative:* absence of a speed push is consistent with "restored" but is not a positive read of the value (the server only sends `0xE2` on change); the positive run-speed proof remains the match-end capture. The **external-reward classification** is now audited too (`p1.7-reward-classification-audit-20260807.txt`). It is a negative claim, so it is evidenced by absence: (1) zero call sites anywhere in `mod-morphdeck` for `GiveXP`/`GiveLevel`/`ModifyMoney`/`SetMoney`/`AddItem`/`StoreNewItem`/`LearnSpell`/`SetSkill`/`ModifyHonorPoints`/`SetArenaPoints`/`SendMail`/`AddQuest`/`RewardQuest`; (2) zero `CharacterDatabase`/`WorldDatabase` writes from `src/stormbreak/` — meaningful because the module *does* use `CharacterDatabase` elsewhere for MorphDeck nests/state, so the tool is available and unused here by choice. Stormbreak's `xp`/`stormglass` are therefore **match-local ledger values only**: `RewardTable::Roll` feeds `Ledger::Claim`, which mutates an in-memory `Ledger::Session` that dies with the match; they are internal currency, not the character's real XP or money, and no item is ever created. That is strictly stronger than "cosmetic-only" — no external reward is granted at all today — but the guarantee is *structural* (no call sites), not enforced by a test, so it must be rerun if a cosmetic grant is ever added. **Worldserver-restart persistence is now CLOSED too** (`p1.7-worldserver-restart-README.md`, `p1.7-worldserver-crash-midmatch-20260807.log`, `p1.7-relog-after-restart-eject-20260807.log`). This is strictly harder than a client disconnect: on a disconnect the server is alive and `OnPlayerLogout` runs `Cleanup`, whereas on a crash **nothing runs** — no logout hook, no `RestorePlayerRunSpeed`/`RestorePlayerLife`, no teleport — and since sessions are memory-only the whole match is annihilated. *The first two attempts proved nothing and that is recorded rather than hidden:* `kill -9` leaves the character row at its **last periodic save**, which still said `map=0`, so the restart looked clean only because the dangerous state had never reached the DB — a crash test that does not first persist the stranded state is not a crash test. Forcing `.save` while on map 44 (`DB after .save: Morphhero map=44 pos=-266.667,-266.667,101`) and *then* SIGKILLing leaves the real thing: `map=44 ... hp=136 online=1, binds=1 instances=1` — stranded, and still flagged online because no teardown ever ran. After a genuinely fresh restart (empty `Sessions`, the match gone forever) the relog capture is the full `OnPlayerLogin` contract: `CHAR ... map=44` → `VERIFY_WORLD PASS map=44` (the player **really lands on the arena map** first) → `SBREC|phase=FORFEIT|reason=reconnect` → `HUD: Stormbreak — match forfeit (reconnect).` → `NEW_WORLD PASS map=0 pos=-8949.95,-132.493,83.5312`. So the eject is a real in-world correction, not a character-list rewrite, and the player is *told* rather than silently moved; the FORFEIT is a fresh generation-0 snapshot, not a replay of the dead match. It persists to the DB (`map=0 ... online=0`, `ghost_auras=0`), leaving the character immediately re-enterable — the same failure mode `45f878c` fixed for the defeat path. *Honest caveat:* this proves the case where the crash-time save put the character on map 44; if the last save was still on map 0 the player was never stranded and the eject path is not needed. Two environment bugs were found and fixed en route: `stormbreak_qa_reset.sh` killed on `apps/worldserver` while the server runs as `./worldserver -c ...`, so **the pattern never matched** — it printed `stopped` with the server still up, cleaned the DB in the exact order its own header forbids, failed to bind port 8085, and still exited `0`; now matched on `[w]orldserver -c` and verified against the actual LISTEN port. And the QA account's SRP6 verifier had stopped matching the documented `STORM123` (`Auth.log`: `tried to login with invalid password`), which surfaced as a misleading `AUTH FAIL`; regenerated the salt/verifier for the same documented credential. **Still open:** client-side max-health observation only.

### Acceptance

- [ ] Two separate accounts and two real WoWee clients enter the same match—no second-player server mock.
- [ ] Both clients see a consistent roster, countdown, combat events, storm state and final result.
- [ ] A can damage/eliminate B only through authorized match actions; stale or duplicate requests are rejected.
- [ ] Replay creates a fresh match ID and no reward/result duplication.
- [x] Return, logout, disconnect and restart leave no Stormbreak aura, HP, cooldown, position or temporary progression in normal MMORPG play. *(return + logout + disconnect: `p1.7-teardown/`; restart/crash: `p1.7-worldserver-restart-README.md`)*
- [ ] Portal/NPC and gameplay require no GM/chat command.

**Clarification:** yes—the required test is a real two-player match simulation. For deterministic QA, inputs may be scripted, but both players must traverse the full auth/client/world path.\
**Evidence:** existing canonical proofs stay under `evidence/stormbreak-phase-a/`, `stormbreak-phase-e/` and `stormbreak-phase-f/`; only the delta is added under `evidence/morphdeck-mmo/p1-stormbreak-two-client/`.\
**Gate:** merge Stormbreak PR only after this pass and Sentinel approval.

---

## Phase 2 — Mote identity: Slime → Human Shape

**Goal:** make the protagonist fantasy real without creating a fragile custom race.

### Steps

- [ ] **P2.1** Define the supported underlying race/class baseline and slime display mapping.
- [ ] **P2.2** On first login, spawn every fresh character on the dedicated MorphDeck realm at the starter location and apply Slime Form server-side with correct scale, movement, selection and nameplate; do not modify character creation UI.
- [ ] **P2.3** Implement server-owned `Human Shape` as a learned transformation spell/aura.
- [ ] **P2.4** Grant Human Shape through a minimal early quest implemented in this phase; Phase 3 later expands the narrative chain. Measure from first world-spawn to server-recorded spell-learn event on N≥3 fresh-account runs, median ≤10 minutes.
- [ ] **P2.5** Define form rules for combat, mount, swimming, death, resurrection, equipment display, logout and zoning.
- [ ] **P2.6** Add explicit Slime ↔ Human toggle feedback and persistence.

### Acceptance

- [ ] Fresh character appears as slime to self and another client.
- [ ] Human Shape is earned through normal play within ten minutes and appears in spellbook/action bar.
- [ ] Toggle is server-authoritative, has readable feedback and cannot be spoofed by the client.
- [ ] Human form supports normal WoW combat, gear, quests and social play.
- [ ] Death/resurrection, map transfer and relog restore the intended form flag and reapply its aura without persisting or corrupting raw display IDs.
- [ ] MorphDeck powers remain usable under the explicitly documented form rules.

**Evidence:** `evidence/morphdeck-mmo/p2-mote-human/`\
**Gate:** identity must feel stable before broad quest content is authored; frozen slime display/scale is also an explicit prerequisite for Phases 3 and 4.\
**Sentinel:** required.

---

## Phase 3 — Sky Nursery narrative and quest foundation

**Goal:** deliver the canonical Gluttony/Hunger opening as a WoW-native quest experience.

### Steps

- [ ] **P3.1** Adapt Act 1 into a WoWee quest chain: awakening, first taste, Warden test, fading nests, first forge, Ruin Belt, Sky-Nest Alpha. Use the Phase 2 minimal Human Shape quest plus temporary server-owned absorption/forge quest objectives until Phases 4–5 replace them; full chain closure is rerun after Phase 5.
- [ ] **P3.2** Build NPC roles and dialogue around Mote, the Hunger, the Gaunt and preservation-through-absorption.
- [ ] **P3.3** Use existing WoW-readable zones/assets first; add custom set dressing only where necessary.
- [ ] **P3.4** Add quest markers, objectives, party credit, failure recovery and relog persistence.
- [ ] **P3.5** End the slice with the first island losing color/falling and the Act 2 hook.

### Acceptance

- [ ] Fresh character completes the ordered chain without GM commands or manual DB edits.
- [ ] Quest objectives cannot double-credit, skip prerequisites or lose progress on relog.
- [ ] Party members receive correct independent credit.
- [ ] Dialogue clearly establishes: Mote preserves what it absorbs; the Hunger erases what it consumes.
- [ ] One recorded fresh-account run completes in 40–75 minutes, with a per-quest timing budget; the full combat/crafting chain is rerun after Phase 5.

**Evidence:** `evidence/morphdeck-mmo/p3-sky-nursery-quests/`\
**Gate:** N≥2 fresh players answer a three-question comprehension check (Mote's goal, preservation vs. Hunger, next objective) with ≥80% aggregate correctness; named playtest sign-off is recorded. Phase 3 receives a staged pass before Phases 4–5 and a full closure rerun afterward.\
**Sentinel:** required.

---

## Phase 4 — MorphDeck creatures and absorption loop

**Goal:** make original MorphDeck mobs play naturally inside WoW combat.

### Steps

- [ ] **P4.1** Create a versioned creature registry: MorphDeck ID, name, family, WoW display, scale, animation set, combat kit, card and fragment drops.
- [ ] **P4.2** Ship the first 12 Sky Nursery creatures with curated WoW-native visuals.
- [ ] **P4.3** Add server AI, aggro, leash, respawn, elite and party-scaling rules.
- [ ] **P4.4** Implement `Weakened` at a validated health/encounter threshold and the explicit `Absorb` action, including readable failure UX for death-before-absorb, interruption, invalid owner and expired weakened state.
- [ ] **P4.5** Persist cards and fragments exactly once; add anti-farm/idempotency rules plus a duplicate/replay injection probe derived from the Stormbreak probe tooling.
- [ ] **P4.6** Add collection presentation, silhouettes, discovered lore and absorbed-state feedback.

### Acceptance

- [ ] Twelve distinct creatures are identifiable by silhouette, name and combat behavior.
- [ ] Normal damage alone cannot silently grant a card; Absorb requires a valid weakened target.
- [ ] Two players competing/assisting on one target receive deterministic, documented credit.
- [ ] Duplicate packets, repeated death hooks and relog cannot duplicate cards or fragments.
- [ ] Collection survives logout/restart and displays the same truth on client and server.

**Evidence:** `evidence/morphdeck-mmo/p4-creatures-absorb/`\
**Gate:** N≥3 fresh-player 10-minute fight → weaken → absorb → inspect-card runs; ≥2/3 complete without intervention and rate clarity/control ≥4/5 in a recorded two-question check before roster scale.\
**Sentinel:** required.

---

## Phase 5 — WoW-native spell crafting

**Goal:** craft personal combat abilities from creature fragments without bypassing WoW combat rules.

### Recipe model

A recipe combines approved components, for example:

- **Core/verb:** bolt, leap, guard, snare, pulse;
- **essence/family:** wind, pollen, dew, root, ember;
- **modifier:** range, area, duration, power, mobility.

The server resolves the combination against a versioned whitelist and grants a predefined spell implementation. Crafted abilities use native target validation, GCD, cooldown, resource cost, range, LOS, aura and combat-log behavior.

### Steps

- [ ] **P5.0** Extend the existing WCRT/catalog pipeline and Phase 0 action-bar/message contracts; prove one dummy predefined crafted spell renders tooltip/icon/cast/cooldown end to end before authoring recipes.
- [ ] **P5.1** Define fragment taxonomy, recipe schema, balance budget and invalid-combination rules.
- [ ] **P5.2** Build forge NPC/UI with preview, cost, confirmation and audit record.
- [ ] **P5.3** Implement four launch recipes: Wind Curl, Pollen Pounce, Cozy Dew Guard and Sky Hop Dash.
- [ ] **P5.4** Integrate crafted spells into spellbook/action bar, tooltips and cooldown UI.
- [ ] **P5.5** Persist known recipes and equipped crafted-spell loadout.
- [ ] **P5.6** Add recipe versioning/refund/migration behavior for balance changes.

### Acceptance

- [ ] Valid recipe consumes exact fragments once and grants the exact spell once.
- [ ] Invalid, insufficient, replayed and concurrent craft requests fail safely without item loss.
- [ ] Crafted spell works through normal WoW targeting, GCD, range, LOS, resource and cooldown rules.
- [ ] Another client sees casts, auras, movement and impacts consistently.
- [ ] Spell survives relog/restart and can be placed on the action bar.
- [ ] Balance change can migrate/refund a recipe without corrupting the character.

**Evidence:** `evidence/morphdeck-mmo/p5-spell-crafting/`\
**Gate:** document two loadouts using different mechanics—not only coefficient changes—that both clear the same encounter in fresh combat logs; Sentinel confirms the choice is legible.\
**Sentinel:** required.

---

## Phase 6 — Dungeon, alpha and multiplayer PvE slice

**Goal:** prove MorphDeck systems under party and boss conditions.

### Steps

- [ ] **P6.1** Build Hollow Larder/Nursery as a 3-room, solo-first, party-compatible instance.
- [ ] **P6.2** Add deliberate absorb-order mechanic and Broodmother Bunbelle encounter.
- [ ] **P6.3** Add alpha capture authorization, party rewards and rare fragment.
- [ ] **P6.4** Test solo, two-player party, wipe/reset, disconnect/rejoin and repeated runs.
- [ ] **P6.5** Complete Sky-Nest Alpha world encounter and Act 1 payoff.
- [ ] **P6.6** At the 55–60 minute Act 1 payoff, unlock discoverable Stormbreak access through the canonical Warden/portal surface; do not auto-queue the player, grant power, or make PvP participation a campaign prerequisite.

### Acceptance

- [ ] Solo and two-player party can complete the instance without commands.
- [ ] Encounter resets cleanly after wipe and never duplicates boss/card rewards.
- [ ] Party quest, fragment and collection credit follow documented eligibility rules.
- [ ] Disconnect/rejoin restores correct instance and quest state or safely returns the player.
- [ ] Alpha absorption reads as rescue/preservation, not ordinary corpse loot.
- [ ] The recorded first-hour burn reaches the Stormbreak discovery/unlock beat within 55–60 minutes while campaign continuation remains independent of PvP participation.

**Evidence:** `evidence/morphdeck-mmo/p6-pve-slice/`\
**Gate:** complete fresh-account first-hour playtest passes end to end.\
**Sentinel:** required.

---

## Phase 7 — Player-facing polish and accessibility

**Goal:** remove prototype friction and reach a coherent premium MMORPG slice.

### Steps

- [ ] **P7.1** Replace debug/chat surfaces with final UI and keybindings.
- [ ] **P7.2** Add form, absorb, craft, card, quest and battleground VFX/audio feedback.
- [ ] **P7.3** Add color-independent warnings, readable text scaling, remappable inputs and reduced-flash options.
- [ ] **P7.4** Profile client/server frame time, network traffic and six-contestant/party load.
- [ ] **P7.5** Run clean install, fresh account, upgrade/migration and rollback tests.

### Acceptance

- [ ] Core first-hour and Stormbreak flows require no console/chat command.
- [ ] Critical state is readable without relying on color alone.
- [ ] No credential, private path or QA-only control ships in the player build.
- [ ] Performance stays within the measured release budget on target Mac hardware.
- [ ] Fresh install and upgrade from prior release both complete successfully.

**Evidence:** `evidence/morphdeck-mmo/p7-polish-release/`\
**Gate:** release candidate requires Sentinel PASS and a recorded player burn.

---

## Phase 8 — Content scale roadmap

**Goal:** expand only after the first-hour vertical slice is fun and technically stable.

### Steps

- [ ] **P8.1** Ruin Belt and the Feast Court/appeasement arc.
- [ ] **P8.2** Bramblewine Reach and indulgence arc.
- [ ] **P8.3** Simmering Shelves and industry arc.
- [ ] **P8.4** Saltglass Steppes and preservation arc.
- [ ] **P8.5** Swallowed Sky, Tongueless Throat and Last Feast finale.
- [ ] **P8.6** Scale registry toward 137 creatures + hidden legendary while preserving per-creature quality.
- [ ] **P8.7** Add repeatable dungeons, social progression and optional **cosmetic-only external** battleground rewards; match power/rewards remain internal and PvP never gates campaign progress.

### Scale acceptance

- [ ] Every zone ships with a complete narrative arc, creature set, spell-fragment choices, dungeon/boss proof and regression suite.
- [ ] No batch of creatures ships without readable silhouette, distinct behavior and collection value.
- [ ] PvE story completion never requires Stormbreak participation.
- [ ] Stormbreak produces no external character power or campaign progression; any external reward is cosmetic-only and included in the GUID-correlated before/after state diff.

**Evidence:** one versioned pack per zone under `evidence/morphdeck-mmo/p8-content-packs/`.\
**Gate:** each zone pack receives its own acceptance rerun and Sentinel PASS; unchecked Phase 8 scope never enters first release-candidate completion math.

---

## 5. Cross-phase acceptance matrix

| ID | Contract | Closure proof |
|---|---|---|
| MMO-AC-01 | WoWee is the only canonical runtime | architecture review + no Godot dependency in builds |
| MMO-AC-02 | Fresh player starts as slime | two-client visual proof + new-character test |
| MMO-AC-03 | Human Shape earned ≤10 min | N≥3 fresh-account runs; timer from first world-spawn to server learn event; median ≤10 min + persistence test |
| MMO-AC-04 | MorphDeck absorption is authoritative/idempotent | unit tests + live duplicate/relog probes |
| MMO-AC-05 | Spell crafting uses WoW combat grammar | combat log + two-client cast evidence |
| MMO-AC-06 | Campaign persists across logout/restart | DB assertions + relog/restart video/log |
| MMO-AC-07 | Stormbreak is isolated battleground state | GUID-correlated before/after diff classifying match-internal, cosmetic-only external and forbidden power/campaign fields |
| MMO-AC-08 | Real two-human-client Stormbreak works | two accounts, two clients, same match ID and correlated event logs |
| MMO-AC-09 | No player-facing command dependency | clean first-hour and battleground burn |
| MMO-AC-10 | Original story remains coherent in WoW visuals | N≥2 fresh players; three-question comprehension check; ≥80% aggregate |
| MMO-AC-11 | Internal release is reproducible, credential-safe and not externally distributed | clean build, named artifact scan, checksum, revision record and ownership boundary |
| MMO-AC-12 | Every phase passes Sentinel | linked review verdict before promotion |

---

## 6. Primary risks and chosen mitigations

1. **Custom-race instability** → supported base race + server-authoritative display/aura forms first.
2. **Spell-system explosion** → finite recipe grammar, whitelisted implementations and versioned balance budgets.
3. **WoW assets making creatures feel generic** → curated silhouette/scale/VFX/behavior mapping; custom assets only for high-value failures.
4. **Capture race conditions in parties** → GUID-based ownership/eligibility and exactly-once DB transactions.
5. **Campaign and Stormbreak state leakage** → separate state models, snapshot/restore contract and before/after persistence diffs.
6. **Client branch/release fragility** → Phase 0 release hygiene before new feature work.
7. **Story feeling pasted onto Azeroth** → make Sky Nursery an authored MorphDeck region using WoW visual grammar, not a renamed stock quest chain.
8. **137-creature scope outrunning quality** → prove 12-creature slice; expand by reviewed zone packs only.

---

## 7. Sentinel plan gate

- **2026-07-17 — PASS (`sentinel-wowee-mmo-plan-r4`)**: all prior blockers R1–R8 resolved; no regressions found. The review confirmed Stormbreak proof reconciliation, internal-only artifact/licensing boundaries, Phase 2–5 dependency staging, reward isolation, measurable gates, the Human Shape timer, MorphDeck realm identity and the versioned client↔server/action-bar contract.
- **2026-07-18 — adaptation resolved:** the 55–60 minute Stormbreak discovery/access beat is now pinned to **P6.6** and its Phase 6 acceptance. It unlocks the existing Warden/portal surface without auto-queue, external power, or PvP-gated campaign progression.

## 8. Mission execution state — 2026-07-20

**This mission is active and is not complete at P1.2.** The canonical dependency-ordered remaining-work plan is `REMAINING_EXECUTION_PLAN.json`. It preserves all accepted Phase 0 and C1–C25 evidence, closes Phases 1–7 before the private release candidate, and keeps unchecked Phase 8 content outside RC completion math.

### Current verified checkpoint

- Phase 0: **PASS**.
- P1.2 implementation: **PASS** at server commit `db80090` (two-slot seed including slot 2 **Ember Bloom**).
- Focused verification: `StormbreakLoadout.*` **11/11 PASS**; `MorphDeckProtocol.*:StormbreakGate.*:StormbreakLoadout.*` **28/28 PASS**.
- Full suite: **11471 enumerated; 5985 executed; 5486 disabled; 0 failures**. Codestyle: **Everything looks good**.
- Evidence: `evidence/morphdeck-mmo/p1-stormbreak-two-client/p1.2-actionbar/p1.2-slot2-implementation-verification.txt` SHA-256 `859a3b4c85279e4f91088f95bdb997889490d30e9aa0283ff5fb7fc60eb674c4`.
- Live fixed-binary proof: **PASS (2026-08-07, `7a6d5b2`)**. The Docker blocker is resolved by not needing Docker: the worldserver now runs **native from source**, and `git merge-base --is-ancestor db80090 HEAD` succeeds, so the running binary already contains the two-slot seed. (Superseded context: the old image `acore/ac-wotlk-worldserver:master` `ef20275cfa5c` predated `db80090` and its rebuild failed with `DeadlineExceeded: context deadline exceeded` — `p1.2-slot2-image-rebuild.log` SHA-256 `ba8e5a99550e6de85c969aa978577105e6eb78b39e038f3ad46a3ac821b87f03`.) Physical key `2` → authoritative **Ember Bloom** captured live, with three corroborating facts in the same run: the player-form record `SBREC|v=1|phase=EMBER|rank=1|burst=18|targets=1|radius=30` (**no** `owner=` field — rival casts always carry `owner=bot|slot=N`), a second key-2 press **refused** by the server's own cooldown (the server arbitrates, not the client), and key `1` driving the distinct **Gale Arc** hit. The activation travels the real client wire `MDP:1:31:<requestId>:0:<slot>:2` over the private addon self-whisper (`CHAT_MSG_WHISPER` + `LANG_ADDON`, target self) — **not** the `.stormbreak ability` chat shortcut — so it exercises the server's decode + replay-guard + dispatch chain; it required teaching the probe `--key-seq` (WoWee `7e598ae5`). Evidence: `p1.2-actionbar/p1.2-physical-key2-emberbloom-20260807.log` SHA-256 `f887ca30801e8c2fd38f3eb77233ddefba7de808508c8625955bc466b8365c3b`.

### Active lanes

1. ~~Rebuild/recreate the worldserver at `db80090`, then capture physical key `2` → authoritative Ember Bloom~~ **DONE 2026-08-07 (`7a6d5b2`)** — see the checkpoint above. _Still open from this lane:_ the explicit **replay** (duplicate/stale `requestId` dropped) and **out-of-match** (`Stormbreak: not inside.`) negative proofs deserve their own dedicated capture; both paths were observed incidentally (a late frame answered `not inside`, and the cooldown refusal exercised the same guard family) but neither has a purpose-built log yet.
2. Produce and Sentinel-review `p1.4-shared-match-design.md` before any two-human shared-match implementation.
3. After the P1.2 and design gates, execute the remainder of `REMAINING_EXECUTION_PLAN.json` continuously through the private Phase 7 release candidate.
4. Phase 8 remains a separately gated content-scale roadmap; it is not falsely marked complete and does not block the first release candidate.
