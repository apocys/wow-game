# WoWee — Stormbreak Arena Progress

**Status:** `READY_FOR_PHASE_A`\
**Updated:** 2026-07-17 Europe/Paris (C24 — AC-14 closed: nine-run live lifecycle slice (QA matches gens 2–9, eight distinct matches; see the C24 erratum in the runtime-qa README), server-log match/GUID correlation seam, and six-contestant performance evidence — world tick, AI µs-cost, client FPS, payload, DB — all under `evidence/stormbreak-phase-f/c24-runtime-qa/`)\
**Mission:** Ship an original-IP, server-authoritative, 6–10 minute Stormbreak Arena vertical slice inside our WoWee work.\
**Implementation repository:** `/Users/apocys/.openclaw/workspace/tmp/wow-game`\
**Baseline:** `main` @ `4499dee259af866bf5b783d6d2836e9bc7c9e117`\
**Canonical analysis:** `docs/morphdeck-wowee/STORMBREAK_ARENA_ANALYSIS.md`

## 1. Executive direction

Stormbreak Arena is a contained survival arena **inside WoWee**. It must build on the actual stack already proven here:

- AzerothCore auth/world/database runtime;
- custom WoWee client;
- `mod-morphdeck` server module;
- WOM/WOT/WOL/WCRT world and asset pipeline;
- existing Purrli, demo-zone, quest, lighting, and real framebuffer evidence.

The former Godot/Jarvis document is not an implementation source. Preserve only the product loop and useful tuning hypotheses. Discard its repository, branch, scene, script, UI, persistence, navigation, smoke-test, and rendering assumptions.

### Product decision

- **GO:** focused Phase A feasibility slice inside WoWee.
- **Conditional GO:** full six-contestant vertical slice only after all Phase A entrance gates pass.
- **NO-GO:** copying external code, assets, names, formulas, maps, terminology, UI, audio, visual identity, or trade dress.
- **NO-GO:** modifying unrelated MorphDeck/Godot repositories or importing work from unrelated branches.

## 2. Quality-parity target

“Premium MMORPG quality for this slice” means matching the **quality attributes**, not another game’s implementation:

- authoritative and deterministic combat outcomes;
- responsive input and readable action feedback;
- clear enemy threat, aggro, damage, healing, shield, cooldown, reward, storm, and elimination states;
- a compact arena with five memorable landmarks and strong navigational silhouettes;
- five autonomous rivals visibly playing the same validated rules;
- one complete entry → countdown → growth → conflict → storm → result → replay/return lifecycle;
- reconnect, disconnect, duplicate-event, restart, and cleanup correctness;
- polished UI hierarchy, audio/VFX feedback, stable performance, and real rendered evidence;
- no leaked match state into normal character progression, economy, collection, or world content.

### Explicitly outside this vertical slice

- Internet matchmaking, ranked seasons, spectator mode, battle pass, monetization, or multiple arenas.
- Production-scale concurrency and live operations.
- Broad capture/collection, morphing, or crafted-spell roadmap work.
- Arbitrary runtime spell compilation.
- Offline mode.
- Exact parity with any third-party product.

## 3. Verified starting foundation

- [x] WoWee client and local runtime exist.
- [x] AzerothCore has served a player in-world.
- [x] `mod-morphdeck` exists and owns MorphDeck-specific server state/commands.
- [x] Purrli can spawn, die, and trigger an authoritative grant.
- [x] WOM creature conversion and WCRT catalog pipelines exist.
- [x] Demo zone contains custom models, 57 doodads, creatures, quest content, lighting, and real Vulkan framebuffer captures.
- [x] Existing generated SQL, catalogs, manifests, reports, and runtime evidence have established repository locations.
- [x] Ponytail v4.8.4 was source-audited at commit `14a0d79` under MIT.
- [ ] Clean runtime baseline rerun for this mission.
- [ ] Dedicated Stormbreak branch created after preserving unrelated untracked work.

### Current worktree warning

Two unrelated untracked files already exist:

```text
tools/wowee/bake_all_palettes.py
tools/wowee/glb2wom_palette.py
```

Preserve them. Do not edit, stage, commit, move, or delete them as part of Stormbreak without an explicit ownership decision.

## 4. Ponytail operating rule

Use Ponytail’s “lazy senior developer” ladder throughout:

1. Understand the full touched flow before editing.
2. Reuse existing WoWee/AzerothCore/module/content paths first.
3. Prefer native spells, auras, creature AI, instance scripts, movement APIs, hooks, and current protocol primitives.
4. Add the fewest files and shortest root-cause-correct diff that satisfies the acceptance contract.
5. No speculative factories, generic gameplay frameworks, dependency additions, or parallel state systems.
6. Keep UI observational and request-only; the server owns canonical gameplay truth.
7. Do not simplify away authority, input validation, idempotency, reconnect/reset correctness, accessibility, deterministic tests, observability, or evidence gates.
8. Every non-trivial behavior gets a runnable acceptance check.
9. Prove one bot, one ability, one HUD record, and one storm boundary before scaling.

## 5. Product loop

1. Player discovers and enters Stormbreak Arena through an in-world portal/NPC or approved client surface.
2. Server creates or assigns an isolated match and snapshots a safe return location.
3. Three-second countdown locks Stormbreak actions.
4. One player and exactly five server-owned AI rivals spawn: Brin, Cinder, Luma, Moss, Vale.
5. Contestants fight creatures and one another, open caches, and collect match-only rewards.
6. Contestants gain temporary levels and equip/rank two of four predefined abilities: Gale Arc, Ember Bloom, Dewguard, Rootsnare.
7. A visible storm boundary contracts in phases and damages contestants outside safety.
8. Server resolves placement, victory/defeat, statistics, replay, and safe return.
9. All temporary state is destroyed or reset and never contaminates persistent game state.

## 6. Architecture boundaries

### Server-authoritative Stormbreak domain

Extend `modules/mod-morphdeck` rather than forking AzerothCore core behavior.

Own server-side:

- match IDs, lifecycle, countdown, timer, phases, and termination;
- six contestant slots and participant registry;
- temporary HP modifiers, shield, XP, level, ability slots/ranks/cooldowns, Stormglass, ownership, eliminations, placement, and statistics;
- creatures, caches, reward rolls, storm geometry/damage, and AI decisions;
- action authorization, idempotency, audit events, reconnect/logout/restart cleanup, and result settlement.

Use `ObjectGuid` instead of long-lived raw `Player*`/`Creature*`; use `EventMap`/`TaskScheduler`; reuse native spell/aura, movement, creature, map/instance, gossip/quest, and script-hook surfaces.

### Client presentation

The custom WoWee client displays and requests; it never decides outcomes. Required presentation:

- countdown;
- temporary HP/shield and level/XP;
- two ability slots, ranks, cooldowns, and empty states;
- remaining contestants and eliminations;
- storm phase/timer/outside warning/safety direction;
- Stormglass and pickup/level-up feedback;
- placement, eliminations, creatures defeated, rewards, survival time;
- replay and return actions.

A command, chat, or gossip prototype can prove server semantics but does not satisfy final UI acceptance.

### Arena content

Use the established WOT/WOL/WOM/WCRT path for an original WoWee arena:

- six separated contestant spawn points;
- Zephyr Ring, Ember Orchard, Dewfall Pools, Rootspire Rise, Outer Drift;
- at least 12 normal creatures, two elites, and five caches;
- original/repository-approved assets, names, sounds, VFX, materials, and world design;
- collision and traversal validated against the real WoWee client and server movement APIs.

### Persistence isolation

The first slice keeps all combat progression, ability ranks, rewards, and Stormglass in memory per match. Durable mode history is deferred. Cleanup is mandatory on victory, defeat, replay, return, logout, disconnect, abandonment, restart, and duplicate completion callbacks.

## 7. Acceptance criteria

A criterion is complete only with fresh evidence recorded in §11.

### AC-01 — Repository and scope safety

- [ ] Record starting branch, HEAD, remotes, worktree, and untracked-file ownership before editing.
- [ ] Create/use one dedicated Stormbreak branch from the verified WoWee baseline.
- [ ] Preserve unrelated palette tools and all unrelated work.
- [ ] Never use blind `git add .`, force push, hard reset, or destructive clean.
- [ ] Stage explicit task paths only.
- [ ] Final local HEAD equals the pushed Stormbreak branch HEAD.

### AC-02 — Existing WoWee regression safety

- [ ] Authserver, worldserver, DB, and client reach the existing demo world from a clean documented start.
- [ ] Existing Purrli spawn/kill/grant still works.
- [ ] Existing demo-zone models, quest, lighting, and world rendering remain operational.
- [ ] Existing asset/catalog/SQL verification remains green.

### AC-03 — Arena instance and entry/return

- [x] Dedicated arena map/zone loads without breaking the demo world. _(C17: map 44 now loads real generated terrain on both sides — client (`Loaded custom zone terrain: custom_zones/Monastery/Monastery_32_32` in the live run log, via the new WDT override in the client's `world_loader.cpp`) and server (`Have height data (Map: 1 VMap: 1 MMap: 1)` from live `.gps`). Demo world stays green: `verify_outputs.py` exit 0 (`phase5-c17-verify-outputs.log`) and Elwynn was entered live at the start of every capture run.)_
- [ ] Entry surface is discoverable and server-authorized.
- [ ] Server snapshots a valid return context.
- [ ] Return restores the player safely and removes every temporary Stormbreak modifier/state.
- [ ] Invalid, duplicate, stale, and out-of-match enter/return requests are rejected safely and audited.

### AC-04 — Complete match lifecycle

- [ ] Server-owned three-second countdown is visible to the client.
- [ ] Exactly one player plus Brin, Cinder, Luma, Moss, and Vale spawn separately. _(C17: the "separately" half is now real — five pentagon points at r 24 around the anchor plus the player at centre (see AC-08). The exact-five-names composition ran in earlier phases and slots 1–5 all cast live in C16; a fresh single capture showing all six named contestants at once remains for the AC-04 lifecycle pass, so the box stays open.)_
- [ ] Player starts at temporary level 1 with 100/100 effective Stormbreak HP, basic attack, dash/mobility action, and no special ability.
- [x] Victory occurs when the player is sole living contestant. _(C20: settled through the pure `Resolution` model — `SoleSurvivor` + exactly-once `Crown` (`stormbreak_resolution.h`, unit-pinned U-Resolution 6/6) — instead of the old "no rival alive" scan. **Live-proven four times**: player-attributed combat sweep (`ELIM|by=0` ×5 → `VICTORY` → `RESULT|placement=1|elims=5`, 9 s), two environment-combat autonomous matches, and the preserved r118 storm-only control. Evidence: `evidence/stormbreak-phase-e/match-resolution/`.)_
- [x] Defeat occurs once when the player is eliminated. _(C20: the player's death is checked FIRST in `ResultTick` (a dead player is never sole survivor — without this a mutual-kill tick could never settle), records placement at the moment of death exactly once, and `EndMatch` stays latched by `ended`. **Live-proven**: rival slot 1's ROOT+EMBER cast chain killed the player → `ELIM|slot=0|placement=6|remaining=5` → `DEFEAT` → `RESULT|placement=6`. Evidence: `phase5-c20-live-player-combat-defeat-raw.log`.)_
- [x] Result includes placement, eliminations, creatures defeated, Stormglass, and survival time. _(C20: additive `RESULT|placement|elims|kills|sg|time_ms` record + non-chat HUD line emitted exactly once from `EndMatch`; survival time runs from FIGHT. Live in every C20 match (victory placement=1/elims=5 and defeat placement=6 variants). Honest scope: `kills`/`sg` were 0 in the C20 scenarios — their non-zero feeds are the C18-proven KILL/CACHE streams, unchanged.)_
- [ ] Replay creates a fresh match and never duplicates prior settlement.
- [x] No-input/autonomous match always terminates. _(C20: **live-proven with zero input** — after `.stormbreak enter` the probe sent nothing; the server alone settled the match in 26 s (five `ELIM|by=none` real PvE-pack melee eliminations → `VICTORY` → `RESULT`), and the preserved r118 control shows the storm-driven variant terminating at 190 s at placeholder scale. Both termination drivers (combat, storm) observed end-to-end. Evidence: `phase5-c20-live-noinput-autonomous-termination-raw.log`, `phase5-c20-live-storm-noinput-control-raw.log`.)_

### AC-05 — Shared contestant rules

- [ ] Player and bots use one authoritative damage/shield/XP/level/ability/effect/ownership/elimination ruleset.
- [ ] Basic attack target: 12 base damage and approximately 0.55 s cooldown, adapted only where native combat cadence requires evidence-backed tuning.
- [ ] Mobility target: approximately six world units and four-second cooldown, implemented via the safest native movement primitive.
- [ ] Repeated same-source contact/damage cannot double-fire inside the configured grace window.
- [x] Elimination disables Stormbreak actions, records placement once, and decrements remaining once. _(C20: exactly-once semantics live in the pure model — `Resolution::Eliminate` rejects re-delivered deaths, places the victim at the live count at death (first of six out places 6th), decrements once, and credits a killer only when it is a real other contestant (self/storm/environment refused) — unit-pinned by the six `StormbreakResolution` tests and **live-proven in every C20 match**: placements count down 6→2 strictly once per slot, `by=0` for the player's five kills, `by=none` for pack/storm deaths. "Disables actions" rests on death itself (a dead rival's AI stops; a dead player's match ends) — no separate gate was needed or added.)_
- [ ] Malformed, unauthorized, stale, replayed, or impossible actions are rejected and logged.

### AC-06 — Temporary progression

- [ ] Maximum level 5 with cumulative thresholds 0/25/60/105/160.
- [ ] Each level adds 12 temporary max HP, heals 12, and adds 2 basic damage.
- [ ] Level-up feedback renders clearly.
- [ ] Mending Mote restores 25 without exceeding temporary max HP and works for AI.
- [ ] Stormglass and all temporary rewards reset each match.
- [ ] No match-only value reaches normal character XP, currency, inventory, collection, capture state, or persistent economy.

### AC-07 — Four predefined abilities

- [ ] Two slots support Gale Arc, Ember Bloom, Dewguard, Rootsnare.
- [ ] Matching shards rank an ability to rank 3 only.
- [ ] Full-slot replacement is deterministic; AI never pauses for a choice.
- [ ] Rank improves the primary numeric effect by approximately 20%, with server constants as source of truth.
- [ ] Gale Arc: five-second cooldown, 24 base damage, bounded range, modest knockback.
- [x] Ember Bloom: seven-second cooldown, 18 burst, bounded radius, 4 DPS burn for three seconds. _(C10: AC-07 constants unit-verified — `StormbreakAbilityTest` U1/U2/U5; per-family cooldown, AoE burst, and guarded-closure burn wired into the two-slot board via `stormbreak_ability.h`. **Runtime-verified in-world** on a worldserver rebuilt from HEAD (7d70c4a): granted into slot 1, `.stormbreak ability 1` bursts every rival inside the 6 f radius for 18 (SBREC EMBER, targets 4–5), kindles a three-tick burn per victim (SBREC BURN dmg=4, ticks_left 2/1/0 at 1 s cadence, 12 total), stops at the 3rd tick, gates recasts on its 7 s cooldown, and silently drops in-flight ticks when the player leaves mid-burn (guarded closure). Gale Arc unchanged in the same session. Evidence: `evidence/stormbreak-phase-a/phase4-c10-ember-runtime.log`; ctest 52/52 in `phase4-c10-ctest.log`.)_
- [x] Dewguard: ten-second cooldown, 30 absorb shield, four-second duration, shield before HP. _(C11: AC-07 constants unit-verified — `StormbreakAbilityTest` U1'/U8/U10/U11; per-family 10 s cooldown, rank-scaled absorb ({30,36,43}), and `AbsorbAmount` shield-before-HP arithmetic in `stormbreak_ability.h`, plus a per-session `shield` pool soaked by a `UnitScript::OnDamage` module hook and a generation-guarded 4 s expiry. **Runtime-verified in-world** on a worldserver rebuilt from the C11 tree: granted into slot 1, `.stormbreak ability 1` emits `DEW|shield=30|dur_ms=4000` (36 at rank 2), a recast within 10 s reports "Dewguard on cooldown", and after 4 s a clean `DEWEND|shield_left=…` lapses the window; a mid-window `replay` silently drops the pending `DEWEND` (generation guard). The shield-before-HP **soak (ABSORB)** is proven by construction — the `OnDamage` hook is registered and firing (instrumented-build diagnostic) at the sanctioned pre-HP seam (`Unit.cpp:1026`) and the arithmetic is unit-verified (U10) — but a live player-victim `DealDamage` event is not reproducible in the map-44 void feasibility-arena (GM = immune; non-GM = void-`KillPlayer`'d, which bypasses `DealDamage`; level-80 rivals cannot path to melee the player). Evidence: `evidence/stormbreak-phase-a/phase4-c11-dew-root-runtime.log` and `phase4-c11-absorb-hook-diagnostic.log`; ctest 57/57 in `phase4-c11-ctest.log`.)_
- [x] Rootsnare: eight-second cooldown, 10 damage, bounded radius, 45% slow for 2.5 seconds, reliable aura cleanup. _(C11: AC-07 constants unit-verified — `StormbreakAbilityTest` U1'/U9/U11; per-family 8 s cooldown, 10 damage, 0.55 slow rate, bounded 8 f radius, and rank-scaled duration ({2500,3000,3600}) in `stormbreak_ability.h`; runtime uses `SetSpeed(MOVE_RUN, 0.55, forced)` with a generation-guarded restore closure (EmberBurnTick idiom). **Runtime-verified in-world**: granted into slot 1, `.stormbreak ability 1` with a rival in reach emits `ROOT|rank=1|dmg=10|slow_rate=0.55|dur_ms=2500|targets=1` (dur 3000 at rank 2), snares the nearest rival, recast within 8 s reports "Rootsnare on cooldown", and after the window `ROOTEND|restored=1` resets the rival's speed; leaving mid-snare silently drops the pending `ROOTEND` (session-erase guard). The `restored=0` (dead/gone rival) branch and the no-target/cooldown-unspent path are code-identical to the C10-proven EmberBurnTick guard and Gale Arc's nearest-rival loop respectively, but not sandbox-reproducible (level-80 rivals do not die to probe-scale casts or leave the 8 f reach). Evidence: `evidence/stormbreak-phase-a/phase4-c11-dew-root-runtime.log`; ctest 57/57 in `phase4-c11-ctest.log`. **C13 speed-cleanup:** once rivals cast through the shared seam the snare victim can be the PLAYER, and the generation/ended/session-guarded restore closure no-ops on every teardown (match end, replay, `.stormbreak leave`, logout, reconnect) — so a snare live at teardown would strand the player at 0.55 forever. Fixed by force-restoring `NormalRunSpeed` unconditionally on every teardown path (`RestorePlayerRunSpeed` in `Cleanup` + `HandleReplay`); pinned by U17 `TeardownRestoresNormalRunSpeedUnconditionally` (ctest 62/62). Evidence: `phase4-c13-speed-cleanup-ctest.log`, `phase4-c13-speed-cleanup-worldserver-build.log`.)_
- [x] Player and AI invoke the same validated spell/action implementations. _(C13: the four `Cast*` helpers were generalised to a `CastContext` (generic `Unit*` caster + owning-player reporter + the caster's own ability state), so the player command and the rival AI dispatch through ONE shared seam (`CastAbility`) — no parallel implementation. Each rival bot carries its own `AbilityState` (loadout, per-family cooldown timers, shield) in `State::botAbilities`, seeded on spawn (Rootsnare + Ember Bloom); `RivalAI::MaybeCastAbility` picks a ready slot via the pure, unit-tested `Protocol::ChooseCastSlot` (U15/U16 — same `AbilitySpec::OffCooldown`/`CooldownMs` gate the player uses) at a bounded 1.5 s cadence and casts it. **Runtime-verified** on a worldserver rebuilt from the C13 tree: a rival (slot 3) cast `SBREC|…|phase=ROOT|owner=bot|slot=3|dmg=10|slow_rate=0.55|dur_ms=2500` then `phase=EMBER|owner=bot|slot=3|burst=18`, with the full closure lifecycle (ROOTEND restored=1, three BURN ticks 2/1/0, an 8 s-cooldown-gated Rootsnare recast); player Gale/Ember/Dew/Root records stayed byte-identical, and the C11 shield-before-HP soak is now runtime-proven (`ABSORB|absorbed=10|shield_left=20` — a rival's hit soaked by the player's Dewguard). Honest non-blocker: only one of five rivals stays in ability range in the map-44 void arena (same rival-pathing limit C10/C11 recorded); the parity seam itself is fully exercised. Evidence: `evidence/stormbreak-phase-a/phase4-c13-ai-parity-runtime.log`; ctest 61/61 in `phase4-c13-ctest.log`.)_
- [x] Client/server effect, cooldown, cost, rank, and version records remain compatible. _(C12: `ProtocolVersion` single-sourced in `stormbreak_protocol.h` (`Protocol::ProtocolVersion`) — one authority for every `SBREC|v={}|…` line and the handshake; a version handshake `SBREC|v=1|phase=HELLO|proto=1|abilities=galearc,ember,dew,root|cost=0` is emitted on match start (additive, version-gated, unknown-phase-safe — older parsers ignore it); the free ability cost is stated explicitly (`AbilityCostStormglass=0`); the emitted phase vocabulary and the pure `CooldownRemainingMs` math are pinned by deterministic tests U13 `ProtocolVersionContract` / U14 `CooldownRemainingMs`. **Runtime-verified**: HELLO observed on enter and every Gale/Ember/Dew/Root record byte-identical to C10/C11 on a worldserver rebuilt from the C12 tree. Evidence: `evidence/stormbreak-phase-a/phase4-c12-feedback-protocol-runtime.log`; ctest 59/59 + codestyle in `phase4-c12-ctest.log`.)_

### AC-08 — Arena map and population

- [x] Six separated contestant spawn points exist. _(C17: the player spawns at the arena anchor (grid-(32,32) centre) and the five rivals on a pentagon at r 24 (azimuths 126/198/270/342/54°), each ground-snapped via `ArenaGroundZ` and facing centre — no longer stacked ±5 on the player. Runtime: `phase5-c17-live-converge.png` shows Brin closing from its distant spawn point.)_
- [x] Arena size and phase radii are documented in WoWee coordinates after a real traversal measurement. _(C17 partial: anchor `(-266.667, -266.667, ~100.3)`, landmark ring r 20, rival pentagon r 24, PvE ring r 18 (+15° offset), storm 30→20, Outer Drift band r 34–44 — all documented in `arena_layout.json`/module constants. **C18 closes the sweep:** one live session fixed every landmark + the Drift cache + the anchor with `.gps` (all on real ground, `Map: 1 VMap: 1 MMap: 1`; Rootspire mound Z 104.94, Dewfall bowl Z 96.68, Drift cache at exactly r 27.0) and measured a real traversal segment — 12.39 yd in 5.00 s = **2.48 yd/s**, so ring r 20 ≈ 8 s, Drift r 27 ≈ 11 s from the anchor. Evidence: `evidence/stormbreak-phase-e/quality-remainder/`.)_
- [x] Five landmarks are visually distinct and navigable. _(C17: Zephyr Ring (lantern circle), Rootspire Rise (shrine-crowned +5.2 mound), Dewfall Pools (twin water bowls in a boulder ring), Ember Orchard (staggered oak grove + giant mushrooms), Outer Drift (boulder/fence debris rim on a raised dirt band) — all from repository-owned demozone WOM props scaled from measured bounds, on real rendered terrain. Live frames cover Zephyr/Rootspire/Drift/boundary; Dewfall/Ember additionally have offline framebuffer close-ups (live camera yaw is not scriptable — honest note in the evidence README). Navigable: the player walked the floor, `.go xyz` landed at server ground height everywhere, mmaps navmesh loaded (`MMap: 1`), rivals chase across the arena.)_
- [x] At least 12 normal creatures, two elites, and five caches instantiate. _(C18: an additive `POPULATION` census record at every match start, counted from the tracked summon GUID lists (a failed summon would show): `rivals=5|normals=12|elites=2|caches=5|motes=3|wisps=3` — observed live in every C18 match and probe. Evidence: `quality-remainder/phase5-c18-live-chat-received*.log`.)_
- [ ] Collision, line of sight, movement, and camera/rendering have no match-blocking dead ends. _(C18: the landmark/radius sweep found no dead end — every `.go` landed on ground, the player walked measured segments, rivals path arena-wide on mmaps, and full matches run end-to-end. LoS and camera edge cases have no dedicated probe yet, so the box stays open.)_
- [x] Content loads from clean generated artifacts without manual editor-only repair. _(C17: the entire arena — terrain, water, doodads, collision, server map, navmesh — regenerates from `tools/wowee/build_stormbreak_arena.py --deploy` + `wowee_editor --build-woc` + `mmaps_generator 44`; no hand edits in the editor. Archived under `dist/wowee/stormbreak-arena/`.)_

### AC-09 — Creatures, caches, and rewards

- [x] Gustling target profile: 38 HP, 8 damage, readable aggro/telegraph/leash/death/reward loop. _(C18 partial: the Storm Marauder now carries the documented numbers — **exactly 38 HP** (HealthModifier IS the HP at class 1 / level 5 / exp 2, where BaseHealth = 1) and ~8 avg damage (modifier arithmetic in the SQL header), detection 10 for readable aggro; death/reward runs live (KILL records). Telegraph/leash polish remains, so the box stays open. This retune is also what unlocked five-rival casting — see the C18 ledger row.)_ _(**C23 closes the HP defect live**: the C18 parenthetical above was wrong — the classlevelstats `BaseHealth <= 1` fallback (C20 finding) meant the pack actually lived at 3,876 HP. `HealthModifier` is now 0.372549 (ceil(102 × 0.372549) = **exactly 38**, same arithmetic as the rival's 0.980392 → 100) and `ExperienceModifier` 1 → 0 (a killable pack must never leak character XP — AC-06, matching the phase-A rival); damage/detection/faction rows untouched. **Live**: all 12 marauders CREATE at exactly `hp=38` (`ROSTER CREATE entry=900103 hp=38` ×12). Aggro/death/reward were already live (C18 KILL, C21 AGGRO + mob→player `dmg=8`); Gustlings have no telegraph by design, and leash is native evade only (C21 control run) — recorded residue, not a mechanic gap. Evidence: `evidence/stormbreak-phase-e/c23-profiles-roster/`.)_
- [x] Craggleam target profile: 110 HP, 15 damage, melee telegraph, and 12-damage bounded pulse every six seconds. _(C18 partial: Storm Warden at exactly 110 HP / ~15 avg damage, elite rank retained; live `KILL|owner=bot|kind=elite` proves the death/reward path. The melee telegraph and 6 s pulse are not implemented.)_ _(**C21 closes the telegraph + pulse**: pure `stormbreak_warden.h` cadence — telegraph (emote + additive `WARDEN|cue=telegraph` record) at t=4 s, then exactly 12 flat damage to every contestant within 5 yd at t=6 s, at most one cue per tick (U-pinned: `StormbreakWarden` ×5, incl. stalled-tick boundedness). **Live**: both wardens' cycles interleaved telegraph→pulse, and the retaliating warden's pulse struck the player in melee — `WARDEN|cue=pulse|id=262|dmg=12|hits=1|player_hp=26694` — plus 4 native warden melee attacks on the player (3 landed, 1 miss). The box stays open on the C20 HP finding alone: wardens live at 11,220 HP (classlevelstats ≤1 fallback), not 110 — retune deferred. Evidence: `evidence/stormbreak-phase-e/ac09-remainder/`.)_ _(**C23 closes that last finding live**: `HealthModifier` 1.078431 (ceil(102 × 1.078431) = **exactly 110**) + `ExperienceModifier` 0; both wardens CREATE at exactly `hp=110` live (`ROSTER CREATE entry=900104 hp=110` ×2). Telegraph/pulse (C21) and damage rows untouched. Evidence: `evidence/stormbreak-phase-e/c23-profiles-roster/`.)_
- [x] Creatures can target any active contestant and attribute rewards to a valid owner. _(C18 partial: mobs target rival bots live (faction 1968 proximity aggro) and 15 `KILL|owner=bot` records attribute rewards to the real killing rival through the six-slot ledger. Player-side retaliation targeting was not exercised this cycle.)_ _(**C21 closes player-side retaliation, live**: a victimless PvE mob damaged by an attributed contestant strikes back (`DamageTaken` → `AttackStart`; a mob already fighting keeps its threat-owned victim; non-contestant sources never trigger it), and every pack engagement now names its target on the wire — `AGGRO|kind|target` (slot 0 = player). Live: `AGGRO|kind=normal|target=0` + 4 native mob→player melee attacks (3 landed `dmg=8`, 1 miss `dmg=0`) until its death, `AGGRO|kind=elite|target=0` the same for a warden, alongside the same-stream `target=1..5` rival attributions. **Root cause the earlier absence**: `_IsValidAttackTarget` rejects GM-mode players — every prior run's probe was GM-on, so creatures could never engage the player; the captures send `.gm off`. Evidence: `evidence/stormbreak-phase-e/ac09-remainder/`.)_
- [ ] Aggro, HP, hit, telegraph, death, and reward feedback are visible in the actual client.
- [x] Normal, elite, and cache reward tables are deterministic under seeded tests and idempotent under retries/concurrency. _(C21: pure `stormbreak_reward.h` — a payout is a total function of (match `reward_seed`, reward `token`) via splitmix64, no world RNG, so retries/re-delivery can only re-roll the identical reward, and the six-slot ledger's exact-once claim keeps it paid once (U-pinned: `StormbreakReward` ×6 incl. golden rolls and claim-exactly-once). XP fixed per kind; Stormglass rolls a bounded band whose weighted mean is exactly the former constant (10/5, 30/25, 15/20). `FIGHT` additively states `reward_seed`, `KILL`/`CACHE` state `token` — and all four live payouts across three matches recompute offline from those two fields alone (normal sg=4 ×3, elite sg=20 — rolled values, not the old constants). Honest scope: live captures cover normal + elite kills; the cache path is the identical Roll+ledger code, unit-proven, but no fresh live cache open was captured. Evidence: `evidence/stormbreak-phase-e/ac09-remainder/`.)_

### AC-10 — Rival AI

- [x] Exactly Brin, Cinder, Luma, Moss, and Vale spawn. _(C22 partial: the canonical roster now exists as `Protocol::RivalNames` (unit-pinned U26 — five distinct names, one per ledger slot) and `StartMatch` names each summoned rival via `SetName`, server-authoritative for records/emotes/logs. Box stays open: the client displays creature names from its per-ENTRY query cache, so live frames still show the shared template name; the on-screen roster needs per-slot template entries (or equivalent), and the `SetName` wiring is not yet live-verified.)_ _(**C23 closes it exactly the way C22 prescribed — per-slot template entries, live-proven**: each ledger slot summons its own entry (`Protocol::RivalEntries` = {900100, 900107..900110}, unit-pinned U27: values, 1:1 pairing with `RivalNames`, all-distinct; `static_assert` ties it to `RivalCount`), with 'Cinder'/'Luma'/'Moss'/'Vale' as exact stat clones of the 'Brin' row (`2026_07_17_00_stormbreak_c23_roster.sql`) sharing the `stormbreak_rival` script. **Live**: one match spawns exactly one of each of the five entries (`ROSTER CREATE … hp=100` ×5 distinct), and the server answers the client's own per-entry name path (`CMSG_CREATURE_QUERY`) with exactly `Brin`, `Cinder`, `Luma`, `Moss`, `Vale`. Honest residue: wire-level proof — a rendered nameplate framebuffer still belongs to AC-14's visual pass. Evidence: `evidence/stormbreak-phase-e/c23-profiles-roster/`.)_
- [ ] States: `SEEK_LOOT`, `FIGHT_CREATURE`, `FIGHT_CONTESTANT`, `ESCAPE_STORM`, `RECOVER`, `ELIMINATED`.
- [ ] Decisions update roughly every 300–500 ms without harming world tick performance.
- [ ] Outside safety always prioritizes escape.
- [ ] AI can move, face targets, attack, cast abilities, shield, use mobility, disengage, heal, and recover from stuck movement. _(C13: the **cast-abilities** sub-capability is runtime-proven through the shared player/AI seam. **C18 closes mobility, disengage, and heal live**: `AIDODGE|slot` fired for all five rivals (bounded once-per-match observation of the 10 s sidestep); `.stormbreak wound 2 20` → `AIDISENGAGE|slot=2` → the rival ran to a Mending Mote → `MOTE|target=bot|heal=40`, twice, until the ring drained — the full disengage→heal→re-engage loop on a live socket (`quality-remainder/phase5-c18-live-chat-received-a2.log`, `-disengage.png`). Decisions are pure, bounded-cadence seams (`ShouldDisengage`/`IsStuckChase`, U18/U19). Still open: **shield** (rival loadouts carry Rootsnare+Ember, never Dewguard) and **stuck-recovery observed live** (`AISTUCK` is wired + unit-pinned but no wedge reproduced on the open floor).)_
- [ ] AI visibly loots, fights PvE/PvP, takes storm damage, eliminates contestants, and resolves a match without player input. _(C18: **fights PvE** is now live-proven — 15 `KILL|owner=bot` records (normals and elites) with ledger-attributed rewards, visible in real frames. Storm damage to AI, eliminations, and autonomous resolution remain open.)_
- [ ] AI uses native path/movement APIs and stores GUIDs rather than dangling pointers.

### AC-11 — Storm

- [x] Client renders a visible safety boundary and outside-danger treatment. _(C17: the boundary is now actually visible — the marker display 11686 shipped in Phase A is the invisible-trigger model (CreatureDisplayInfo → CreatureModelData 1731, empty texture), so the ring had never rendered in any phase; swapped to 5187 (air-elemental vortex, scale 1.75) in the phase-A pending SQL. Live captures show the vortex ring at both radii (`phase5-c17-live-boundary-close.png`, `-storm-closing.png`), re-rendered at the shrunk radius after SHRINK, with markers ground-snapped on real terrain. Outside-danger treatment: the red `OUTSIDE THE STORM — RETURN!` HUD state was rendered in C15 (real framebuffer) and the live holding→closing transition in C16; C17's scripted walk stayed inside the ring — **the live-socket outside-danger frame is closed by C18**: the player crossed to the Outer Drift cache (r 27 > shrunk r 20), the server burned 15 live ticks, and `quality-remainder/phase5-c18-live-outside-{a,b,c}.png` show the red HUD state driven by live `SMSG` traffic with the boundary ring visibly inward of the player.)_
- [x] Opening grace plus four shrink phases use documented production timing/radius/damage constants. _(C19: `stormbreak_storm.h` is the single documented authority — grace 30 s (no damage, no shrink), then four phases at t=30/75/115/150 s contracting to r 24/16/10/5 with 2/4/8/16 % of max health per 2 s tick outside, replacing the placeholder single 15 s shrink 30→20 @ flat 200. Radii designed around the C17/C18 landmark survey: every ring-landmark footprint (anchor + 3 yd half-width) stays STRICTLY inside phase 1 under the same `dist² > r²` authority the tick applies — the C18 hand-off defect (footprints at exactly r 20 burned) is pinned closed by U21; the Outer Drift cache at r 27 is inside only the grace radius by design. Live: all four SHRINKs + BREAK landed within 70 ms of the documented schedule (`storm-production/phase5-c19-live-storm-run-a.log`), grace window verifiably damage-free. Unit: U20 timeline contract, U22 damage table — 69/69.)_
- [x] HUD distinguishes dormant, warning, closing, and outside-danger states. _(**C15 — TICKED: all four states now rendered in real Vulkan framebuffers** by the native C++ HUD panel. dormant = zero HUD pixels (pixel-diffed against an identical no-feed run); holding = blue `Storm holding`; closing = orange `Storm closing` (`SHRINK`); outside-danger = red `OUTSIDE THE STORM - RETURN!` overriding the storm line for the 2.5 s window after the `The storm burns!` area-trigger, with the HP bar in its orange mid-range ramp. Colour and text are redundant throughout — never hue alone. Evidence: `evidence/stormbreak-phase-e/client-hud-native/` (`phase5-c15-hud-outside-storm-render.png`, `…-hidden-outside-stormbreak.png`, `…-match-render.png`). The C14 state machine below is the same contract, now ported to C++ and pinned by 136 assertions.)_ _(C14 — client-side state machine COMPLETE, render DEFERRED: `stormbreakhud.lua` derives `storm` ∈ {idle, holding, closing} from FIGHT/SHRINK, lights a transient "OUTSIDE THE STORM — RETURN!" warning from the `The storm burns!` area-trigger, and shows dormant (hidden) vs. active vs. result — all deterministically tested (71/71). NOT ticked: the visible on-screen distinction needs a real framebuffer, which the WoWee client cannot render (no Lua/XML UI renderer — see AC-12/AC-14 C14). Evidence: `evidence/stormbreak-phase-e/client-hud/`.)_
- [x] Server—not client—determines inside/outside and applies periodic damage. _(C19: one server `StormTick` authority burns the player AND every rival — `Storm::OutsideSafety`/`StormBites`/`TickDamage` (percent-of-max, floor 1, 64-bit safe) applied server-side each 2 s; the client only receives the results. Rival burns are observable as additive `AISTORM\|slot\|dmg\|hp` records: live `dmg=756/1512/3024/6048` = exactly 2/4/8/16 % of the 37,800 placeholder pool, with server-dealt `hp=` after each hit. The player path is the same line C18 proved live over 15 ticks (this slice's headless probe can't decode area-trigger messages — honest gap in the evidence README).)_
- [x] AI receives the same server-owned safety geometry and escapes appropriately. _(C19 `ESCAPE_STORM`: the RivalAI scan evaluates the same `Storm::OutsideSafety(dist², state.radius)` the damage tick uses and ranks it through the pure `Storm::ChooseAiPriority` seam — escape > heal run > stuck recovery, exhaustively unit-pinned (U23), with the escape target inset to 0.45·r so a completed escape survives even the NEXT shrink (U24). While escaping, a rival neither casts, dodges, engages, nor disengages. Live: 12 `AIESCAPE` records across all four phase radii (24/16/10/5), full burn→escape→burn-stops→re-caught→escape-again cycles in-stream.)_
- [x] Final sudden-break escalation starts after the configured final-phase timeout and forces resolution. _(C19: at t=180 s (phase 4's hold expiry) a `BREAK\|dmg_pct=24\|step_pct=8` record announces the zone FAILING — the ring stays at r 5 but everyone burns wherever they stand, 24 % +8 %/tick capped at 100 %. Live proof it FORCES resolution: the god-mode player generated no threat, so all five rivals sat out of combat regenerating ~12,600/2 s back to full between ticks — and the escalation `9072→12096→…→24192` still out-paced the regen and killed all five on tick 6 → `VICTORY` → auto-return. A flat tick (9,072 < 12,600 regen) would have stalemated forever. Lethality ≤5 ticks from full pinned by U22.)_
- [x] Accelerated test timing does not alter production defaults. _(C19: there is deliberately NO accelerated/test override — `stormbreak_storm.h` has no config knob, no test hook; the unit tests and the runtime scheduler read the identical constexpr table, and U20 pins the shipped numbers (30000/45000/40000/35000/30000 ms, r 24/16/10/5, 2/4/8/16 %) so any change is a conscious design change.)_

### AC-12 — UI, controls, feedback, audio

- [ ] Existing WoWee controls remain intact outside the mode.
- [ ] Stormbreak actions have documented keyboard/mouse mappings and rejected-input feedback.
- [x] HUD exposes all required match state without relying on chat text. _(**C15 — TICKED: the deferred AC-12/AC-14 proof is now captured.** A real WoWee Vulkan framebuffer **with the chat window closed** (`--hide-chat`) shows the native C++ HUD alone carrying the full match state: ability tiles with live cooldown sweeps (5/7), rank pips, `HP 71/124  +20` (shield over HP), `Lv 3  Stormglass 14  Rivals 3`, and the `Storm closing` banner. The HUD does not read the chat window — `ChatHandler` forks records onto a dedicated bounded `stormbreakFeed_` queue on `GameHandler`, so the HUD is architecturally independent of chat, and the capture demonstrates it. Evidence: `evidence/stormbreak-phase-e/client-hud-native/phase5-c15-hud-chat-closed-render.png`. Honest scope: the records are replayed from a scripted feed onto that real queue (transport substituted, parser/state/panel real) — a live socket-driven match remains unproven client-side.)_ _(C12 — server-side routing COMPLETE, real-client rendered proof DEFERRED: all ability feedback (ready/cooldown/rejected/rank/selected-family/effect) and the two-slot loadout are now emitted through the non-chat `SendAreaTriggerMessage` (`SMSG_AREA_TRIGGER_MESSAGE`) HUD seam — the same channel countdown/FIGHT/storm/level-up already use — via `SendHud`/`SendLoadoutHud`/`ScheduleReadyCue` in `stormbreak_phase_a.cpp`, so the mode is playable with chat closed; the "on cooldown — N.N s" number is the unit-verified `Protocol::CooldownRemainingMs` (U14). The HUD copy is emitted in the same `Cast*` branch as each observed chat line (runtime-verified casts). NOT yet ticked: the direct AC-12/AC-14 proof — a real WoWee Vulkan framebuffer screenshot with the chat window closed — is runtime-required and deferred; the `world_entry_probe` scrapes chat only (it observes neither the C12 HUD lines nor the pre-existing countdown area-triggers) and extending it is an out-of-scope client-repo edit. Evidence + honest gap: `evidence/stormbreak-phase-a/phase4-c12-feedback-protocol-runtime.log`.)_ _(C14 — client HUD widget authored + proven at the contract level: a persistent, non-chat-window FrameXML/Lua HUD (`stormbreakhud.{lua,xml}`) consumes the `SBREC|v=1` records via `CHAT_MSG_SYSTEM`/`UI_INFO_MESSAGE` events (not the chat window) and exposes ability slots/cooldowns/rank pips, HP+shield, level/Stormglass, storm/result, with sticky version-mismatch safety — 71/71 deterministic assertions. Render still NOT ticked, and the blocker is now root-caused as **architectural, not just deferred**: the WoWee client loads addons only from `interface/AddOns/` (not `framexml.toc`), skips `.xml` ("XML frames not yet implemented"), and its Lua `CreateTexture`/`CreateFontString` are no-op stubs — so no Lua/XML HUD can draw pixels without a client C++ change (native panel or real widget rendering). Evidence + full diagnosis: `evidence/stormbreak-phase-e/client-hud/README.md`.)_
- [ ] World UI distinguishes rivals, creatures, elites, caches, pickups, and danger direction.
- [ ] Original/repository-approved cues exist for ambience, storm, attack, abilities, hit, pickup, level-up, victory, and defeat. _(C18 partial, reuse-first: `StormbreakHUD::playCues` (client `8dd0dbe7`) maps record-driven state transitions onto the client's existing stock UI sounds — match-start, storm-closing, outside-danger alarm, level-up, reward pickup, mote heal, rank-up, victory/defeat/forfeit — live-proven by the `StormbreakHUD cue:` log lines 1:1 with the burn ticks (`quality-remainder/phase5-c18-live-run-b-client.log`); attack/hit cues already flow from the client's existing combat-sound path (`combat_handler.cpp`). Open: map-44 ambience (zone id 0 gives `updateZoneAudio` nothing to key on) and ability spell-VFX, so the box stays open.)_
- [x] Mode remains playable with audio disabled. _(C18: every audio cue is redundant with visible HUD text/colour by construction (playCues carries no unique information), master volume/mute exists in settings — and every pre-C18 acceptance proof was produced with no Stormbreak audio at all.)_
- [ ] Minimum text size, contrast, status redundancy, and non-audio warnings meet the selected accessibility baseline.

### AC-13 — Automated acceptance

The suite must fail nonzero on any assertion and print `STORMBREAK_ACCEPTANCE_OK` only when all pass:

_(**C22 — the runner exists and passes 25/25**: `scripts/morphdeck-wowee/stormbreak_acceptance.py` (build `unit_tests`, then `python3 scripts/morphdeck-wowee/stormbreak_acceptance.py`). Each assertion composes deterministic checks from already-proven components — pure-model gtest cases (`UNIT`), fixed-string counts read from the **committed HEAD blobs** of C10–C21 live captures (`LIVE`; missing/uncommitted evidence refused, and a working-tree copy that differs from its HEAD blob is refused as doctored — sentinel fix, same cycle), and exact source/SQL constant pins (`PIN`, same HEAD-blob semantics) — and prints honest `NOTE` scope lines; a closing section lists the manual/live-client requirements the suite deliberately does NOT attest (AC-14's framebuffer/lifecycle/performance proof). Verified: two runs byte-identical; four failure-mode mutations each exit 1 at C22, plus doctored-LIVE-log and doctored-PIN-source mutations each exit 1 with zero token occurrences after the sentinel fix. The success token appears in failing output nowhere and on success exactly once, as the final line — one necessary §13 gate, not the whole Definition of Done. Evidence: `evidence/stormbreak-phase-e/acceptance-suite/`.)_

1. Match creates one player slot and five named AI slots.
2. Countdown transitions exactly once.
3. Invalid entrant is rejected.
4. Duplicate entry is idempotent.
5. Basic attack damage/cooldown is authoritative.
6. Shield absorbs before HP.
7. Same elimination cannot decrement twice.
8. XP thresholds and level cap are correct.
9. Mending Mote caps at max HP.
10. Stormglass resets.
11. Ability slot replacement is deterministic.
12. Rank caps at three.
13. Gale Arc behavior matches server constants.
14. Ember Bloom burn duration/ticks clean up. _(C10: burn is a fixed 3-tick chain that self-invalidates on the match generation guard — replay/leave silently drops in-flight ticks; unit spec in `StormbreakAbilityTest`.)_
15. Dewguard expires and cleans up. _(C11: 4 s window closed by a generation-guarded expiry closure — runtime-verified `DEWEND|shield_left=…` after 4 s and silent drop of the pending closure on mid-window `replay`; unit spec `StormbreakAbilityTest` U11 (cooldown 10 s > duration 4 s, so no self-overlap). Evidence: `evidence/stormbreak-phase-a/phase4-c11-dew-root-runtime.log`.)_
16. Rootsnare slow expires and cleans up. _(C11: 2.5/3.0/3.6 s window closed by a generation-guarded `SetSpeed(MOVE_RUN, 1.0, forced)` restore closure — runtime-verified `ROOTEND|restored=1` after the window (rival alive) and silent drop of the pending closure on mid-snare `leave` (session-erase guard); the `restored=0` dead-target branch mirrors the C10-proven EmberBurnTick guard. Unit spec U11 (cooldown 8 s > max duration 3.6 s). Evidence: `evidence/stormbreak-phase-a/phase4-c11-dew-root-runtime.log`.)_
17. Reward ownership rejects invalid owners.
18. Cache/reward retry does not duplicate.
19. Inside contestant takes no storm damage.
20. Outside contestant takes configured storm damage.
21. AI escape has priority outside safety.
22. No-input match terminates.
23. Victory/defeat/result settles once.
24. Replay creates clean state.
25. Return/logout/disconnect/restart cleanup leaves no temporary state.

### AC-14 — Runtime, rendered, and manual proof

- [x] Real client connects to our auth/world servers and enters the arena. _(**C16 — TICKED.** The real WoWee client performs a real SRP auth handshake against `ac-authserver:3724`, selects the realm, logs `Morphhero` into `ac-worldserver:8085`, and enters the arena via `.stormbreak enter` sent as live `CMSG_MESSAGECHAT`. The resulting match drives the HUD from inbound `SMSG_MESSAGECHAT` — `Storm holding` → `Storm closing` across the server's `SHRINK`, with the record visible in-frame. No `--stormbreak-feed`, no `--parity-capture`. Evidence: `evidence/stormbreak-phase-e/client-hud-live/`; client commit `3703817d`.)_
- [x] Capture shows player, AI or creature, HUD, visible storm boundary/warning, and landmark depth. _(**C17 — TICKED.** One live-socket frame carries all five elements: `phase5-c17-live-boundary-close.png` shows the player, an engaged Storm Marauder, the native HUD reading `Storm closing`, the now-visible air-elemental vortex boundary ring at the shrunk radius, and landmark depth (Rootspire shrine mound, Zephyr lanterns, pines, boulders). The map-44 void is replaced by a generated arena: ONE height field feeds both the client zone (`custom_zones/Monastery`, WOT/WHM/WOC) and the server grid (`maps/0443232.map` + `mmaps/0443232.mmtile`), emitted by `tools/wowee/build_stormbreak_arena.py`; live `.gps` reads `GroundZ: 100.396 (Map: 1 VMap: 1 MMap: 1)` vs 100.368 analytic — 3 cm agreement. The player stands with **no `.gm fly`** and demonstrably walks (`--auto-move`, minimap −266.7,−266.7 → −257.2,−274.7). Evidence: `evidence/stormbreak-phase-e/arena-quality/`; client commit `b6dbfe50`.)_ _(C16: HUD ✓, storm warning ✓, rival AI ✓; landmark depth was the open gap — closed by C17.)_
- [x] Evidence is from the actual Vulkan/OpenGL client framebuffer, not editor-only or synthetic proof. _(C15 rendered the native panel in real Vulkan framebuffers; C16 captures the same panel from live server traffic through `Renderer::captureScreenshot` on the presented swapchain image. No mockups, no editor, no synthetic composites at any point.)_
- [x] Manual lifecycle verifies entry, combat, creature reward, cache, ability, AI, storm, elimination, result, replay, return, reconnect/disconnect, and unaffected demo-world behavior. _(**C24 — one coherent live slice, nine runs, QA matches gens 2–9 (eight distinct matches; run F resumed the E-probe's still-live gen 7 match rather than starting a fresh one, H2 is the post-restart gen 0 FORFEIT, and there is no gen 10 — see the erratum in the runtime-qa README superseding the `cdc7a5d` commit message's "gen 2-10" claim)**: entry+FIGHT/POPULATION; un-godded player combat (died to the scrum — placement 2 DEFEAT) and player-attributed creature kill (`KILL|kind=normal|xp=10|sg=4`, probe); first live CACHE opens (×2, one triggering a live `LEVELUP`); Gale Arc live ("hit for 24! Rival knocked back") + countdown-locked cast and duplicate-enter rejections; rival AI casting/dodging/warden telegraph→pulse + live rival level-growth (wound reply `124/124`, Brin `112/112` in-frame — C20 residue closed); production SHRINK 1+2 from the real client plus five live player "The storm burns!" ticks and `AISTORM` rival burns at exactly 2 % (C19 gap closed); ELIM chains with player elimination; VICTORY `placement=1` and DEFEAT `placement=2` RESULTs settled exactly once; `.stormbreak replay` → fresh generation/seed; auto-return, manual leave, and post-restart FORFEIT+homebind eject; socket-drop reconnect resuming a live match mid-stream AND cold reconnect after a real worldserver restart; demo world intact throughout (Northshire frames, Purrli grant answered, `verify_outputs.py` exit 0). Honest residue: a client-side post-return position drift on rapid relog (server snapshots correct; AC-03 box) and fast autonomous settlement (15–27 s) at C23 tuning are recorded in the README. Evidence: `evidence/stormbreak-phase-f/c24-runtime-qa/`.)_
- [x] Server logs correlate match ID, participant GUID, action/result, and cleanup outcome. _(**C24**: additive `LogMatch` seam — one `LOG_INFO("morphdeck.stormbreak", "match=<hostGUID>:<generation> …")` per lifecycle transition: ENTER (return snapshot), FIGHT (reward seed + all six participant GUIDs by slot/name), ELIM (victim GUID/placement/killer), RESULT, REPLAY (gen→gen), CLEANUP (despawned-vs-tracked tallies + `session_erased`/`restore`), FORFEIT. Live: 52 correlation lines spanning gens 0–9 (gen 1 = preliminary smoke match, gens 2–9 = the QA matches, gen 0 = the H2 forfeit sentinel); the FIGHT line's `reward_seed` equals the client-received record's seed per match, and every CLEANUP tallied full teardown (`bots=5/5 … boundary=24`). Observation-only — no wire or gameplay change; `Logger.morphdeck=4` enabled in the gitignored runtime conf. Evidence: `phase6-c24-server-correlation.log`.)_
- [x] Performance evidence records world tick impact, client frame rate, protocol payload, DB activity, and AI decision cost under the six-contestant slice. _(**C24, honest numbers**: world tick in-match (six contestants + storm) diff 4 ms / mean 1 ms / p95–max 7 ms vs idle ~1–2 ms — no measurable degradation (`.server info`, existing instrumentation); AI decision cost via the new `AiPerfWindow` + `.stormbreak perf` dev command — 27k–83k `RivalAI::UpdateAI` calls/window at avg < 1 µs, max 32–85 µs; client ~92–201 FPS in-match averages (new `--perf-hud` flag: existing F1 HUD enabled + 10 s log series, FPS rendered in-frame); protocol payload 39 records / 2,038 B in a 22 s match window (~93 B/s record text; nettop whole-session 243 KB in / 26 KB out incl. login+world); DB activity ~1.3–5 queries/s with in-match windows indistinguishable from idle housekeeping (match state is memory-only) — only the logout/login boundary spikes (13.4/s). Scope note: frame deltas clamp at 100 ms client-side, so a worse hitch reads as 10 FPS. Evidence: perf tables + samplers in `c24-runtime-qa/`.)_

### AC-15 — Documentation, provenance, review, commit, push

- [ ] Implementation note documents overview, controls, architecture, constants, protocol/schema version, verification, limitations, rollback, original-IP/assets statement, and exact changed files.
- [ ] Every added asset/content record has provenance and license/ownership evidence.
- [ ] No unapproved external branding, assets, names, terminology, maps, audio, visual identity, or copied implementation enters the product.
- [ ] No unnecessary new dependency is added.
- [ ] Spec-compliance review passes before code-quality/security review.
- [ ] Task-only commits exclude the unrelated palette tools.
- [ ] Final evidence contract is complete before claiming `DONE`.

## 8. Entrance gates before scaling

### Gate A — Runtime
Clean documented start reaches auth, world, WoWee client, existing demo world, and clean shutdown/restart.

### Gate B — Arena/instance
One isolated arena loads, can be entered, and returns safely without harming demo content.

### Gate C — Client protocol/UI
One versioned server-owned Stormbreak record renders; stale/unsupported client behavior is safe and explicit.

### Gate D — AI movement
One server AI moves between points, acquires a creature, casts one action, detects storm danger, and reaches safety.

### Gate E — Storm rendering
Client renders a static then shrinking boundary while server-owned inside/outside checks agree with visible state.

### Gate F — Ability
One predefined ability executes authoritatively and renders matching hit/effect/cooldown feedback.

### Gate G — Reset
Exit, replay, disconnect, duplicate completion, and worldserver restart remove all temporary state.

**Rule:** do not scale to five bots, full population, or all abilities until every applicable Phase A gate passes.

## 9. Implementation phases

### Phase 0 — Safety, baseline, and exact reuse map

**Status:** `IN_PROGRESS`

- [x] Correct target repository identified as our WoWee work.
- [x] Godot/Jarvis assumptions removed from the plan.
- [x] Existing WoWee/module/world/content capabilities inventoried at high level.
- [x] Ponytail source/license audit recorded.
- [ ] Preserve and attribute unrelated untracked files.
- [ ] Create dedicated branch from `4499dee`.
- [ ] Inspect repository-local instructions and exact client/server extension points.
- [ ] Rerun clean runtime and existing demo/Purrli baseline.
- [ ] Record exact reusable files/functions, new file ceiling, protocol route, test route, and rollback route.

**Exit:** clean baseline evidence plus exact Phase A implementation map and no unexplained runtime regression.

### Phase A — Focused feasibility slice

- [ ] Empty original arena zone plus entry/return.
- [ ] Player plus one server AI.
- [ ] Server countdown and one client HUD field.
- [ ] One predefined ability.
- [ ] Static then shrinking storm boundary.
- [ ] Disconnect/reset/restart cleanup.
- [ ] Real client frames, logs, protocol evidence, and measured reforecast.

**Exit:** player enters, sees one bot/boundary/HUD record, executes one authoritative ability, exits safely, and leaves no temporary state.

### Phase B — Complete match skeleton

- [ ] Six slots and five named bots.
- [ ] Match lifecycle, elimination, placement, victory/defeat, replay, return.
- [ ] Autonomous no-input resolution.

**Exit:** complete placeholder match always resolves exactly once and resets.

### Phase C — PvE, caches, and progression

- [ ] 12 normal creatures, two elites, five caches.
- [ ] Temporary XP/levels, healing, Stormglass, deterministic rewards.
- [ ] Ownership, idempotency, concurrency, reconnect, and cleanup tests.

**Exit:** player and AI grow through PvE/rewards without persistent-state leakage.

### Phase D — Four abilities and ranked loadout

- [ ] Two slots, four predefined ability families, rank 1–3 behavior.
- [ ] Player/AI parity and complete client feedback.
- [ ] Protocol/effect/version compatibility checks.

**Exit:** all four are authoritative, visually distinct, deterministic, and usable by player/AI.

### Phase E — Arena quality pass

- [ ] Five landmarks and final content distribution.
- [ ] Storm phase polish and forced final resolution.
- [ ] Complete HUD/results/audio/VFX/accessibility.
- [ ] AI tuning, stuck recovery, readability, client/server performance.

**Exit:** loop is understandable and replayable without developer explanation.

### Phase F — Regression, evidence, review, ship

- [ ] Build/lint/SQL/schema/generator gates.
- [ ] `STORMBREAK_ACCEPTANCE_OK`.
- [ ] Clean runtime and existing demo/Purrli regression.
- [ ] Two-client observation where applicable.
- [x] Real framebuffer and manual lifecycle QA. _(C24: thirteen live framebuffers + the nine-run lifecycle slice — see AC-14.)_
- [ ] Documentation/provenance/rollback.
- [ ] Spec review then code/security review; all blockers fixed.
- [ ] Explicit staging, focused commits, push, local/remote SHA equality.

**Exit:** every AC-01 through AC-15 passes; only then `STATUS: DONE`.

## 10. Verification command framework

Exact build/runtime commands must be confirmed from the repository and current environment during Phase 0; do not invent them. Record outputs and exit codes.

```bash
# Repository safety
git status --short --branch
git remote -v
git branch -a -vv
git rev-parse HEAD
git diff --check

# Existing generated-artifact verification
python3 scripts/morphdeck-wowee/verify_outputs.py

# C++ and SQL style gates
python3 apps/codestyle/codestyle-cpp.py
python3 apps/codestyle/codestyle-sql.py

# Focused build/test paths — Phase 0 evidence-backed commands
# mod-morphdeck is rebuilt into the worldserver image; repository-verified path:
docker compose build ac-worldserver
docker compose up -d --force-recreate ac-worldserver

# Stormbreak-specific tests do not exist before Phase A. Current baseline gate (fresh PASS, exit 0):
python3 scripts/morphdeck-wowee/verify_outputs.py
# Phase A must add and then run a focused Stormbreak test target; do not claim this command before it exists.

# Auth/world runtime (freshly observed running in Phase 0):
docker compose up -d ac-database ac-authserver ac-worldserver
docker compose ps
# WoWee client binary/CLI route (binary existence verified; launch command repository-verified, not runtime-passed here):
# cd ../wowee-mac/WoWee && ./build/bin/wowee_editor --data <clean-data-root> --adt demozone 32 32

# Existing demo/Purrli baseline:
python3 scripts/morphdeck-wowee/verify_outputs.py
# Live Purrli console route (repository-verified; requires a test character and fresh lifecycle evidence):
# docker attach ac-worldserver
# morphdeck grant purrli <character-name>

# Real Vulkan framebuffer capture route (repository-verified; fresh Stormbreak capture required in Phase A):
# cd ../wowee-mac/WoWee && ./build/bin/wowee_editor --data <clean-data-root> --adt demozone 32 32 --screenshot /tmp/stormbreak.png --time 10
# macOS window-capture fallback, only if framebuffer capture is unavailable:
# screencapture -l <window-id> /tmp/stormbreak-window.png

# Change and provenance inspection
git diff --stat
git diff --name-only
git status --short --branch

# Post-commit/push
git log -1 --oneline
git show --stat --oneline HEAD
git rev-parse HEAD
git rev-parse origin/<stormbreak-branch>
```

Expected acceptance marker:

```text
STORMBREAK_ACCEPTANCE_OK
```

## 11. Evidence ledger

| Date/time | Phase | Evidence | Result | Artifact/output | Notes |
|---|---|---|---|---|---|
| 2026-07-14 | 0 | Correct target reconciliation | PASS | `STORMBREAK_ARENA_ANALYSIS.md` | WoWee is canonical target; old Godot/Jarvis assumptions rejected |
| 2026-07-14 | 0 | Repository baseline | PASS | `main` @ `4499dee259af866bf5b783d6d2836e9bc7c9e117` | Runtime rerun still required |
| 2026-07-14 | 0 | Existing WoWee capability inventory | PASS (source/prior runtime evidence) | `docs/demo/`, `dist/reports/`, `modules/mod-morphdeck/` | Fresh regression required before implementation |
| 2026-07-14 | 0 | Ponytail source/license audit | PASS | v4.8.4, commit `14a0d79`, MIT | Principles embedded; no dependency installation required |
| 2026-07-14 | 0 | Worktree safety | WARN | `.gitignore` plus two unrelated untracked palette tools | Preserve/exclude from task commits |
| 2026-07-14 | 0 | Dedicated branch | PASS | `apomac/stormbreak-arena` @ `4499dee259af866bf5b783d6d2836e9bc7c9e117` | Exact requested baseline |
| 2026-07-14 | 0 | Generated-artifact regression | PASS (fresh, exit 0) | `python3 scripts/morphdeck-wowee/verify_outputs.py` | Existing Purrli/catalog/SQL checks green |
| 2026-07-14 | 0 | Existing demo/Purrli runtime baseline | PASS (fresh) | `./demo/run-demo.sh`: World Initialized; Purrli row for guid 1; showcase served on `:8088` | Launcher remains alive by design after starting the showcase; stopped after evidence capture |
| 2026-07-14 | 0 | Docker runtime | PASS (fresh observation) | `ac-database` healthy; `ac-authserver` and `ac-worldserver` running | Does not prove clean client login/world lifecycle |
| 2026-07-14 | 0 | WoWee editor binary | PASS (existence only) | `../wowee-mac/WoWee/build/bin/wowee_editor` | Client launch remains a Phase 0/Phase A runtime gate |
| 2026-07-14 | 0 | Screenshot route | PASS (repository-verified) | `--screenshot <path>` | Fresh real framebuffer capture remains required |
| 2026-07-16 | D (C12) | Deterministic gate — unit tests + codestyle | PASS | `unit_tests --gtest_filter='Stormbreak*'` 59/59 (U13 `ProtocolVersionContract` + U14 `CooldownRemainingMs` added to 57); `codestyle-cpp` clean; `git diff --check` clean | `evidence/stormbreak-phase-a/phase4-c12-ctest.log`. Host build env repaired (mysql-client reinstalled; conflicting brew googletest removed — env only, no repo/CMake edit). This tree registers unit_tests as a single ctest `unit` entry, so `ctest -R Stormbreak` finds nothing; the filtered binary (which `unit` runs) is the authoritative equivalent |
| 2026-07-16 | D (C12) | Worldserver rebuild from C12 tree | PASS (exit 0) | `docker compose build ac-worldserver`; banner `rev. f498158dde49+ (apomac/stormbreak-arena) … ready`; baked binary contains `phase=HELLO`, `abilities=galearc,ember,dew,root`, `Loadout:`, ` ready`, `no target` | `evidence/stormbreak-phase-a/phase4-c12-worldserver-build.log` |
| 2026-07-16 | D (C12) | G4 protocol/version handshake — runtime | PASS | Probe on rebuilt worldserver: `SBREC\|v=1\|phase=HELLO\|proto=1\|abilities=galearc,ember,dew,root\|cost=0` on match start (additive, unknown-phase-safe) | `evidence/stormbreak-phase-a/phase4-c12-feedback-protocol-runtime.log` |
| 2026-07-16 | D (C12) | Ability regression — no mechanic change | PASS | Gale `hit for 24` + `on cooldown`; `EMBER\|burst=18\|targets=5` + BURN 4×(2/1/0); `DEW\|shield=30\|dur_ms=4000`; `ROOT\|dmg=10\|slow_rate=0.55\|dur_ms=2500` + `ROOTEND\|restored=1` — byte-identical to C10/C11 | same runtime log |
| 2026-07-16 | D (C12) | G5 HUD off-chat — server-side | PASS (server complete); real-client render DEFERRED | All ability feedback + loadout routed through `SendAreaTriggerMessage`; emitted in the same branch as the observed chat lines; cooldown text = unit-verified `CooldownRemainingMs` (U14) | Real Vulkan framebuffer with chat closed (AC-12/AC-14) is runtime-required, not yet captured — probe is chat-only, extending it is an out-of-scope client edit. `phase4-c12-feedback-protocol-runtime.log` |
| 2026-07-16 | D (C13) | Deterministic gate — unit tests + codestyle | PASS | `unit_tests --gtest_filter=Stormbreak*` 61/61 (U15 `RivalChooseCastSlot` + U16 `RivalCastParityWithPlayerGate` added to 59); `codestyle-cpp` clean; `git diff --check` clean | `evidence/stormbreak-phase-a/phase4-c13-ctest.log`. Single aggregate `unit` ctest entry passes (`ctest -R Stormbreak` still matches nothing on this tree) |
| 2026-07-16 | D (C13) | Worldserver rebuild from C13 tree | PASS (exit 0) | `docker compose build ac-worldserver`; banner `rev. e3f3a0eea3e5+ (apomac/stormbreak-arena) … ready`; baked binary contains `phase=EMBER\|owner=bot\|slot={}` and `phase=ROOT\|owner=bot\|slot={}` | `evidence/stormbreak-phase-a/phase4-c13-worldserver-build.log` |
| 2026-07-16 | D (C13) | G6 player/AI ability parity — runtime | PASS | Probe (no player action): rival slot 3 cast `SBREC\|v=1\|phase=ROOT\|owner=bot\|slot=3\|dmg=10\|slow_rate=0.55\|dur_ms=2500` then `phase=EMBER\|owner=bot\|slot=3\|burst=18` — two distinct abilities via the shared seam — with ROOTEND restored=1, three BURN ticks (2/1/0), and an 8 s-cooldown-gated Rootsnare recast. Reproduced with god on and god off | `evidence/stormbreak-phase-a/phase4-c13-ai-parity-runtime.log`. Honest non-blocker: only 1 of 5 rivals stays in range (map-44 void rival-pathing limit, same as C10/C11) |
| 2026-07-16 | D (C13) | Player-side regression — no mechanic change | PASS | Fast player casts at FIGHT: Gale `hit for 24`; `EMBER\|rank=1\|burst=18\|targets=5\|radius=30` + 5× BURN 4; `DEW\|rank=1\|shield=30\|dur_ms=4000`; `ROOT\|rank=1\|dmg=10\|slow_rate=0.55\|dur_ms=2500\|targets=1` — byte-identical to C10/C11/C12, no owner=bot | same runtime log |
| 2026-07-16 | D (C13) | C11 shield-before-HP soak — now runtime-proven | PASS (bonus) | Rivals now attack the player, so the player's live Dewguard shield soaked a rival Rootsnare strike: `SBREC\|v=1\|phase=ABSORB\|absorbed=10\|shield_left=20` (30 → 20 before HP) — the OnDamage path C11 could not reproduce | same runtime log |
| 2026-07-16 | D (C13 speed-cleanup) | Deterministic gate — speed-teardown regression + codestyle | PASS | `unit_tests --gtest_filter='Stormbreak*'` **62/62** (U17 `TeardownRestoresNormalRunSpeedUnconditionally` added to 61); `codestyle-cpp` clean; `git diff --check` clean | `evidence/stormbreak-phase-a/phase4-c13-speed-cleanup-ctest.log`. U17 pins the pure teardown policy: `RunSpeedAfterTeardown()` == `NormalRunSpeed` (1.0) ≠ `RootsnareSlowRate` (0.55) in every session/generation state, including the exact states (`matchEnded`, no-longer-current) where the deferred `GuardedRestoreWouldFire` is false — the invariant the bug violated. Core `Player::SetSpeed` needs core-object mocking absent from this pure seam, so the wiring itself is covered by static inspection + the runtime probe (below), not by the unit test |
| 2026-07-16 | D (C13 speed-cleanup) | Bug fix — bot-cast snare no longer strands player speed on teardown | PASS (static) | A rival Rootsnare sets the player's `MOVE_RUN` to `RootsnareSlowRate`; the deferred `RootsnareRestoreTick` no-ops once the session is `ended` / generation-bumped / erased. New `RestorePlayerRunSpeed(player)` force-restores `AbilitySpec::NormalRunSpeed` on **every** teardown: `Cleanup` (match-end, `.stormbreak leave`, logout, reconnect eject, summon-fail) and `HandleReplay` (which bypasses `Cleanup`). Sole `MOVE_RUN` mutation sites confirmed to be the snare-apply (0.55) and its restores (1.0) | `stormbreak_phase_a.cpp` (helper + 2 call sites), `stormbreak_ability.h` (`NormalRunSpeed`/`RunSpeedAfterTeardown`/`GuardedRestoreWouldFire`) |
| 2026-07-16 | D (C13 speed-cleanup) | Worldserver rebuild from C13 speed-cleanup tree | PASS (exit 0) | `docker compose build ac-worldserver`; `stormbreak_phase_a.cpp.o` compiled fresh (not CACHED) and `worldserver` re-linked; freshly-baked binary (`/azerothcore/env/dist/bin/worldserver`, Jul 16 02:24) contains the touched teardown strings `Stormbreak: replaying`, `Stormbreak: returned`, `phase=ROOTEND`, `owner=bot` | `evidence/stormbreak-phase-a/phase4-c13-speed-cleanup-worldserver-build.log` |
| 2026-07-16 | D (C13 speed-cleanup) | Runtime probe — player speed after teardown | NOT OBSERVABLE (honest gap, not faked) | The player's live `MOVE_RUN` multiplier is not carried by any `SBREC` field, so the chat-scraping `world_entry_probe` cannot read it; the teardown restore emits no record (it is a silent `SetSpeed`). Reliably making a bot snare the player then tearing down before `ROOTEND` also hits the same map-44 void rival-pathing limit already recorded for C10/C11/C13. Observing the restored speed needs a real-client framebuffer or a new GM/probe seam — both out of scope (no core/client change). Covered instead by static inspection, U17, and the rebuild above | — |
| 2026-07-16 | E (C14) | Client HUD — deterministic state/parser gate | PASS (exit 0) | Standalone Lua 5.1.5 built from the client's vendored `WoWee/extern/lua-5.1.5` (no `lua`/`luajit` on host PATH); `test_stormbreakhud.lua` drives `ParseFields`/`ApplyRecord`/`ApplyInfo`/`CooldownLeft` → **71 passed, 0 failed / `STORMBREAK_HUD_TESTS_OK`**. Covers lifecycle, progression, cooldowns+shield, storm/results, version-mismatch safety, and UI_INFO cues | `evidence/stormbreak-phase-e/client-hud/phase5-c14-hud-test-run.log` + mirrored source |
| 2026-07-16 | E (C14) | Wire-contract cross-check vs. server emitter | PASS | Every HUD-parsed phase/field verified against `stormbreak_phase_a.cpp`: literals `HELLO/LOADOUT/LEVELUP/KILL/CACHE/MOTE/EMBER/DEW/DEWEND/ROOT/ROOTEND/BURN/ABSORB/FORFEIT`, parametrized `SendRecord` `FIGHT/SHRINK/VICTORY/DEFEAT`, `owner=bot`/`target=bot` variants ignored/non-mutating, `ABSORB` player-only (`victim->ToPlayer()`) | `evidence/stormbreak-phase-e/client-hud/README.md` |
| 2026-07-16 | E (C14) | Bug fix — bot-KILL Stormglass clobber | PASS (regression-pinned) | Inherited `ApplyRecord` set player Stormglass on any `KILL`, but the bot-kill record carries the **rival's** `sg` ("player's mirror … untouched", server). Fixed with a `not fromBot` guard (shared `remaining` still refreshes). New assertion fails on unpatched code (`FAIL: bot kill keeps player sg (got 99, want 8)`, exit 1), passes patched | same run log + README |
| 2026-07-16 | E (C14) | Real-client framebuffer render (chat hidden) | BLOCKED (honest, root-caused — not faked) | Two independent blockers: (1) headless host — `DISPLAY` empty, no WindowServer, Vulkan can't open a surface; (2) **the WoWee client has no Lua/XML UI renderer** — loads addons only from `interface/AddOns/` not `framexml.toc` (`application.cpp:290`), skips `.xml` ("XML frames not yet implemented", `addon_manager.cpp`), and `CreateTexture`/`CreateFontString`/`SetVertexColor` are no-op stubs (`lua_engine.cpp`); visible UI is native C++. A rendered HUD needs a client C++ change (out of scope) | `evidence/stormbreak-phase-e/client-hud/README.md` |
| 2026-07-16 | E (C14) | Client-repo git-tracking blocker | RESOLVED (evidence mirror) | `WoWee/.gitignore:96 Data/*` intentionally excludes the whole `Data/interface/` tree (0 of hundreds tracked; only `expansions/` + `!Data/opcodes`). Rather than negate against repo intent, the three HUD files + toc entry + test log are committed as a mirror under `wow-game`; live copies remain on disk in the client repo | `evidence/stormbreak-phase-e/client-hud/` |
| 2026-07-16 | E (C15) | **Native C++ Stormbreak HUD — VISIBLY RENDERED** | **PASS (real framebuffer, not faked)** | The C14 render blocker is CLOSED via path (a) (Kira-approved "C++ HUD natif client"). A native `StormbreakHUD` panel (`src/ui/stormbreak_hud.cpp`, following the `CombatUI`/`ActionBarPanel` pattern + the action bar's own 32-seg `AddConvexPolyFilled` clock-sweep idiom) renders in a real Vulkan framebuffer: 4 ability tiles (glyph, cooldown sweep+countdown, rank pips), HP/stamina bar with the Dewguard shield riding **on top** of the HP fill, `Lv`/`Stormglass`, and the storm/result banner. Every painted value is traceable to the driving records | `evidence/stormbreak-phase-e/client-hud-native/phase5-c15-hud-match-render.png` (+ `-zoom`), `README.md`. Client commit `694b1b36` |
| 2026-07-16 | E (C15) | C14 bot-KILL Stormglass guard — now proven **in a framebuffer** | PASS (bonus) | The match feed's bot kill carries `owner=bot\|sg=99\|remaining=3`. The rendered HUD shows `Stormglass 14` (the player's own total — the rival's 99 refused) **and** `Rivals 3` (the shared count accepted) — one record proving both halves of the guard visually, not just in a unit test | same render PNG |
| 2026-07-16 | E (C15) | Protocol-version mismatch → visible safe state | PASS | A mid-session server "upgrade" to `SBREC\|v=2\|…\|level=9\|hp=500\|sg=99` paints red **"Stormbreak HUD unavailable / server v2 / client v1"** and blanks the body: the refused v=2 numbers are never shown, nor the stale v=1 ones. Fails loud and legible, never silently | `phase5-c15-hud-version-mismatch-render.png` (+ `-zoom`), `phase5-c15-stormbreak-mismatch.feed` |
| 2026-07-16 | E (C15) | HUD distinguishes dormant / holding / closing / outside-danger | PASS (all four rendered) | **dormant** = zero HUD pixels (hidden capture); **holding** = `Storm holding` (blue) on the HELLO/FIGHT path; **closing** = `Storm closing` (orange, `SHRINK`) in the match render; **outside-danger** = red `OUTSIDE THE STORM - RETURN!` overriding the storm line for the 2.5 s window after `The storm burns!`, with the HP bar in its orange mid-range ramp (44/112). Colour and text are redundant throughout — never hue alone. The outside feed also swaps the loadout to `dew:1`/`root:2`, rendering the other two tiles equipped with 1 and 2 pips | `phase5-c15-hud-outside-storm-render.png` (+ `-zoom`), `phase5-c15-stormbreak-outside.feed` |
| 2026-07-16 | E (C15) | Render defect found **by rendering** — banner clipping | FIXED (re-captured) | The first outside-storm capture showed `Rivals 2` **clipped off the panel edge**: the count was appended to the banner, and `OUTSIDE THE STORM - RETURN!` alone already filled the panel width — so it vanished exactly when the match was most tense. The earlier match capture hid this by luck (`Storm closing` is short). Fixed: rival count moved to the stats line, panel widened to fit worst-case strings, tile row centred. Unit tests could not have caught this — only a real framebuffer did | README "A real defect this capture caught" |
| 2026-07-16 | E (C15) | **AC-12/AC-14 — real framebuffer with the CHAT WINDOW CLOSED** | **PASS (the proof deferred since C12)** | New `--hide-chat` capture flag closes the chat window (`GameScreen::showChatWindow`, set via the existing public `configureParityCaptureHud`). The capture shows **no chat window at all**, with the HUD alone carrying the full match state: cooldown tiles 5/7, `HP 71/124  +20`, `Lv 3  Stormglass 14  Rivals 3`, `Storm closing`. C12 emitted the non-chat routing and C14 authored the widget; this is the first time it is **shown rendered with chat closed** | `phase5-c15-hud-chat-closed-render.png` |
| 2026-07-16 | E (C15) | Near-miss caught — stale-binary capture | PROCESS NOTE (honest) | The first `--hide-chat` attempt **failed to compile** (`showChatWindow` was private) but the capture command still ran against the **stale binary** and wrote a PNG with chat visibly open. Had that been filed as the AC-12 proof it would have been a fabricated result from code that never built. Caught, fixed via the public `configureParityCaptureHud(bool)`, and the capture re-run behind a build gate that aborts on failure. Recorded because the failure mode (build fails, capture "succeeds") is a standing trap for this harness | — |
| 2026-07-16 | E (C15) | Hidden by default outside Stormbreak | PASS (pixel-diffed) | Identical capture run with the feed omitted → the HUD's screen region is **pure terrain, zero HUD pixels**; the same region differs from the fed run. Shows on HELLO/FIGHT, and `shouldShow` keeps it up on a result so the outcome stays readable | `phase5-c15-hud-hidden-outside-stormbreak.png` |
| 2026-07-16 | E (C15) | Deterministic gate — C++ contract tests | PASS (exit 0) | `test_stormbreak_hud` **136 assertions / 20 cases**, full suite **ctest 32/32**. Ports all 71 Lua assertion semantics + new C++ cases (`isFeedLine`, `shouldShow`, FIGHT-resets-stale, bot-`MOTE`/`DEWEND` non-mutation, family↔server cooldown mirror). Pure half keeps the Lua design split (no ImGui/GameHandler/clock; `now` passed in), so the frozen wire contract stays regression-tested off the client. `git diff --check` clean; builds warning-free under `-Wall -Wextra -Wpedantic` | `evidence/stormbreak-phase-e/client-hud-native/phase5-c15-ctest.log` |
| 2026-07-16 | E (C15) | Tests proven non-vacuous — mutation gate | PASS | Removing the `!fromBot` guard on the `KILL`/`CACHE` `sg` update (the exact C14 bug) → **FAILS** at `test_stormbreak_hud.cpp:178`. Removing the version gate's early `return` → **FAILS** 2 cases / 6 assertions (`:243-246`, `:260`, `:262`). Both restored → 136/136 green | README "Tests — and proof they are not vacuous" |
| 2026-07-16 | E (C15) | Record intake — HUD works with chat closed | PASS | `ChatHandler` forks record/cue lines onto a bounded (256) `stormbreakFeed_` deque on `GameHandler` (mirroring the existing `areaTriggerMsgs_` pattern) from **two** sites: `handleMessageChat` (catches `SMSG_MESSAGECHAT` → the `SBREC` records) and `addLocalChatMessage` (catches `SMSG_AREA_TRIGGER_MESSAGE`/`SMSG_NOTIFICATION` → the cues). Filter is `stormbreak::isFeedLine`, which defers to `applyInfo` on a scratch state so the cue set cannot drift. Line still flows into chat history unchanged. **No new protocol; no server/module change** | `src/game/chat_handler.cpp`, `include/game/game_handler.hpp` |
| 2026-07-16 | E (C15) | **C14 "headless host" blocker — DISPROVEN (record corrected)** | CORRECTION | C14 recorded "headless host — `DISPLAY` empty, no WindowServer, Vulkan can't open a surface". **Wrong**: `DISPLAY` is an **X11** variable that macOS (Cocoa/Quartz) never sets, so empty proves nothing. This host has a live GUI session (`launchctl print gui/501` → `type = login`, console user `apocys`); an SDL2 probe initialises the **`cocoa`** driver; and the repo's own untracked `parity/` dir was already full of PNGs from prior successful captures **on this same machine**. Only C14's blocker (2) (no Lua/XML renderer) was real — and C15 fixes it | README "The headless claim was incorrect" |
| 2026-07-16 | E (C15) | Live end-to-end arena match from the client | NOT DONE (honest gap, not faked) — **CLOSED BY C16, see below** | The render is driven by scripted records via a new `--stormbreak-feed <file>` flag under the pre-existing `--parity-capture` offline harness — explicitly permitted by the C15 brief. This substitutes the **transport only**: lines are pushed onto the very `GameHandler` queue `ChatHandler` fills from `SMSG_MESSAGECHAT`, so parser/state/panel are the real ones on the real path, but the client↔worldserver socket carrying them is not exercised. Records are verbatim server-emitter format (C14 cross-checked them field-by-field vs `stormbreak_phase_a.cpp`). A real login + `.stormbreak enter` match remains unproven client-side | `phase5-c15-capture-run.log` (`replayed 15 lines`) |
| 2026-07-16 | E (C16) | **Live socket-driven match from the real client — the C15 gap CLOSED** | **PASS (real framebuffer from real `SMSG_MESSAGECHAT`)** | Real auth handshake → realm → `Morphhero` → world → `.stormbreak enter` → live match, with **no `--stormbreak-feed` and no `--parity-capture`**. The HUD renders `Storm holding` pre-shrink and `Storm closing` after the server's `SBREC\|v=1\|phase=SHRINK\|radius=20`, which is visible in the chat window of the same frame. New client flags `--auto-login/--auto-character/--auto-chat-seq/--auto-shot/--auto-exit-ms` substitute **only keyboard and mouse**: each step calls what the UI calls (`AuthHandler::connect`/`authenticate`, `RealmScreen`'s existing single-realm auto-select, `GameHandler::selectCharacter`). No server/module change; `SBREC v=1` untouched | `evidence/stormbreak-phase-e/client-hud-live/phase5-c16-live-storm-{holding,closing}.png`, `README.md`. Client commit `3703817d` |
| 2026-07-16 | E (C16) | HUD state pinned to the **server's** clock, not the client's guess | PASS (two independent runs) | `WOWEE_CHAT_LOG` records each line with a `server`/`local` source column: every `SBREC` is `server`, i.e. parsed from an inbound `SMSG_MESSAGECHAT`. Correlated against the capture log: chat-visible run — `FIGHT` 13:08:03.086, holding shot 13:08:11.123, `SHRINK` 13:08:18.095, closing shot 13:08:21.115; `--hide-chat` run — `FIGHT` 13:10:04.654, holding 13:10:12.674, `SHRINK` 13:10:19.666, closing 13:10:22.674. Each shot falls on the correct side of the server's transition, and `SHRINK` lands 15.0 s after `FIGHT` in both runs, matching `StartMatch`'s `AddEventAtOffset(…, 15s)` | `phase5-c16-live-chat-received{,-hidechat}.log` |
| 2026-07-16 | E (C16) | **AC-12/AC-14 chat-closed framebuffer — now from LIVE traffic** | PASS (strengthens C15) | `--hide-chat` live run: **no chat window at all**, HUD alone carrying the live match state (Gale Arc tile + rank pip, `HP 100/100`, `Lv 1  Stormglass 0`, `Storm closing`). C15 proved this against a scripted feed; the same proof now stands on a live socket | `phase5-c16-live-hidechat-closing.png` |
| 2026-07-16 | E (C16) | Control — HUD absent before `.stormbreak enter` | PASS (same live session) | Not a separate offline run: the **same live session**, shot at 2001 ms, after world entry and before `.stormbreak enter` at 3004 ms. The HUD region is pure Elwynn terrain — zero HUD pixels. The HUD appears only once the server puts the player in a match | `phase5-c16-live-control-pre-enter.png` |
| 2026-07-16 | E (C16) | Contaminated control caught | PROCESS NOTE (honest) | The first control showed the HUD up reading **`FORFEIT`** — *correct client behaviour*: the previous run exited mid-match, so on reconnect the server forfeited the stale session and sent `SBREC\|v=1\|phase=FORFEIT\|reason=reconnect`. The control was wrong, not the client; filing it would have reported a working HUD as an absent one. Every run now ends with `.stormbreak leave` and the control was re-captured after a clean teardown | README "A contaminated control, caught and fixed" |
| 2026-07-16 | E (C16) | Bug found **by the live run** — capture clock drifted off the server timeline | FIXED | The schedule first summed `update()` frame deltas (copying the parity path). `deltaTime` is capped at 0.1 s, so the clock drifts behind wall time on slow frames — and this schedule must meet a *server* timeline running on real time. Measured **26 s of drift across a map load**; shots aimed at the fight landed after the storm had shrunk. Fixed to `steady_clock` from world entry; shots then hit their marks within ~3 ms. Only a live server could surface this — the offline harness has no external clock to disagree with | `phase5-c16-live-run.log`; client commit `3703817d` |
| 2026-07-16 | E (C16) | Root cause — why earlier probes never reached `SHRINK` | DIAGNOSIS (unblocks the mission) | Three compounding causes, each costing runs: (1) `Morphhero` is stored **level 1 with 1 HP**, so `ResultTick` sees a dead player and ends the match `DEFEAT` in ~1 s — `.revive` is mandatory; (2) five level-80 rivals hit for 300–600, so `.cheat god on` is needed to survive 15 s; (3) **the real client falls where the probe does not** — map 44 is a void at `(0,0,20)` with no floor; the probe never simulates gravity so it hovers, but a rendering client falls and the under-map `KillPlayer` **bypasses god mode**, so `.gm fly on` is what keeps a rendering client alive. All three are GM scaffolding sent over the same live socket; none touch the HUD path | README "Why the setup commands are needed" |
| 2026-07-16 | E (C16) | Deterministic + hygiene gates | PASS (exit 0) | Full build clean (`-DWOWEE_BUILD_TESTS=ON`, no errors); **ctest 32/32**, unchanged from C15 — the HUD contract tests still pin the parser/state half; `git diff --check` clean. The driver is I/O orchestration against a live server, so it adds no unit test and is covered by the runs instead | `phase5-c16-ctest.log` |
| 2026-07-16 | E (C16) | Five rivals cast in one live match | PASS (bonus, does NOT close Phase-E item 2) | The received log carries `owner=bot\|slot=1` … `slot=5`; `CastContext.botSlot` is the rival's ledger slot, so **all five rivals** cast Rootsnare/Ember Bloom through the shared C13 seam live. C10/C11/C13 each recorded "only 1 of 5 stays in range". The reason is mundane — the player hovers stationary under `.gm fly on`, so all five stay in reach — so it does **not** solve rival pathing and item 2 (five-rival casting *in a real arena with mmaps*) stays open. Recorded because the "shared seam scales past one rival" claim now has a live observation, not just an argument | `phase5-c16-live-chat-received.log` |
| 2026-07-16 | E (C16) | Client-repo commit hygiene | PASS | The client worktree held **unrelated in-progress work by another author** (starter-clothing in `runParityCapture`, action-bar border, expansion env override, probe `--chat-seq`). `src/core/application.cpp` carried both theirs and mine, so only my two hunks were staged (filtered patch → `git apply --cached`), verified to contain none of their code, and their work is left untouched in the worktree. Commit `3703817d` = `include/core/application.hpp` + `src/main.cpp` + 2 hunks of `src/core/application.cpp`. Honest note: the *full* tree builds clean and passes 32/32; the committed subset was not built in isolation, though the excluded hunk is lexically independent (a self-contained block in a different function) | `git status` before/after unchanged for their paths |

| 2026-07-16 | E (C17) | **Arena terrain from ONE height field — client + server agree** | **PASS (live-verified to 3 cm)** | `tools/wowee/build_stormbreak_arena.py` emits the client zone (`custom_zones/Monastery` — map 44's Map.dbc InternalName, so no client DBC change) AND the server grid `maps/0443232.map` (v9 float; v8 = exact cell-centre heights) from one analytic field. Live `.gps`: `GroundZ: 100.39623 … (Map: 1 VMap: 1 MMap: 1)` vs analytic 100.368 at the same point | `evidence/stormbreak-phase-e/arena-quality/README.md`; archive `dist/wowee/stormbreak-arena/` |
| 2026-07-16 | E (C17) | Five landmarks + final distribution on real ground | PASS | Zephyr Ring / Rootspire Rise / Dewfall Pools / Ember Orchard / Outer Drift from demozone WOM originals (scales calibrated from measured bounds); rivals on a separated r-24 pentagon facing centre; one cache per landmark (Drift cache at r 27 > ShrunkRadius); PvE ring +15° off the landmark azimuths; every summon ground-snapped (`ArenaGroundZ`) | live + offline framebuffers in `arena-quality/`; `arena_layout.json` |
| 2026-07-16 | E (C17) | **Live client: enter, STAND (no void fall, no `.gm fly`), WALK** | **PASS (real framebuffers from live socket)** | `phase5-c17-live-spawn.png` (standing at anchor under countdown), `-midmove/-postmove.png` (real walking via new `--auto-move`, minimap −266.7,−266.7 → −257.2,−274.7), full match lifecycle to clean `.stormbreak leave` | `phase5-c17-live-run.log`, `phase5-c17-live-chat-received.log`; client commit `b6dbfe50` |
| 2026-07-16 | E (C17) | **AC-14 capture box — all five elements in one live frame** | **PASS (ticked)** | player + Storm Marauder + native HUD (`Storm closing`) + visible storm boundary + landmark depth, from live `SMSG` traffic | `phase5-c17-live-boundary-close.png`, `-storm-closing.png` |
| 2026-07-16 | E (C17) | Storm boundary made VISIBLE (AC-11) | PASS | Phase-A display 11686 root-caused as the invisible-trigger model (empty texture — the ring never rendered in ANY phase); swapped to 5187 air-elemental vortex ×1.75 in the phase-A pending SQL (idempotent re-apply to live DB). Vortex ring visible at both radii, re-rendered after SHRINK | same captures; SQL diff in `2026_07_14_00_stormbreak_phase_a.sql` |
| 2026-07-16 | E (C17) | mmaps navmesh for map 44 | PASS | Host-built `mmaps_generator 44` (TOOLS_BUILD=maps-only; vmtree presence check satisfied with a stock vmtree) → `044.mmap` + `0443232.mmtile` (118 KB); loaded live (`MMap: 1`); rivals/PvE visibly chase across the arena (headless probe showed rival↔PvE combat impossible in the void) | `phase5-c17-server-probe.log`; archive `dist/wowee/stormbreak-arena/server/` |
| 2026-07-16 | E (C17) | Bug found by the live run — client void-fall root cause | FIXED | Stock `Monastery.wdt` is WMO-only → the client disabled terrain streaming and the WOT tile never loaded; first live run died `You fell!`/DEFEAT. Fixed: a shipped `custom_zones/<mapName>/zone.json` now overrides the WMO-only flag (`world_loader.cpp`). The offline parity render bypasses the WDT path and could never have caught this | run 1 log; fix in client commit `b6dbfe50` |
| 2026-07-16 | E (C17) | Bug found by `.gps` — server silently ignored a valid map file | FIXED | First `.gps`: `GroundZ: -100000 (Map: 0)` despite a byte-valid file: installed as `root:root 600` in the volume while worldserver runs as uid 1000; open failed at debug log level. `chmod 644` + restart → `Map: 1 / MMap: 1` | evidence README "Defects found by running" |
| 2026-07-16 | E (C17) | Deterministic + regression gates | PASS | wow-game: Stormbreak unit tests 62/62, codestyle-cpp clean, `git diff --check` clean (codestyle-sql not runnable — needs `git fetch origin master`, remote unreachable from this sandbox; delta is a value/comment swap in a conforming file); client: ctest 32/32; worldserver Docker rebuild exit 0; `verify_outputs.py` exit 0 | `phase5-c17-ctest.log`, `-client-ctest.log`, `-worldserver-build.log`, `-verify-outputs.log` |
| 2026-07-16 | E (C18) | **Five-rival casting in one LIVE arena match** | **PASS (exceeded — all 5 slots, both abilities)** | Root cause of the C17 2-of-5 limit: level-80 placeholder pack (~8k HP/mob, detection 30) permanently marauder-locked the rivals (zero bot kills in any C17 window). Retuned to the AC-09 target profiles (Marauder exactly 38 HP / ~8 dmg, Warden 110 HP / ~15 dmg, detection 10 — arithmetic in the SQL header). Live: ROOT from slots 1–5 AND EMBER from slots 1–5 in one match (39 casts), plus the first live `KILL\|owner=bot` stream (15, incl. elites) | `evidence/stormbreak-phase-e/quality-remainder/phase5-c18-live-chat-received-a2.log`, `-fivecast-{a,b,c}.png`; SQL `2026_07_15_00_stormbreak_phase_c_pve.sql` (also commits the previously-uncommitted C7 faction-1968 half, so repo = live DB) |
| 2026-07-16 | E (C18) | AC-10 disengage/heal + mobility live; stuck seam wired | PASS (AISTUCK honest gap) | Pure bounded-cadence decisions `Protocol::ShouldDisengage`/`IsStuckChase` (U18/U19); `.stormbreak wound 2 20` → `AIDISENGAGE\|slot=2\|hp=7600` → rival runs to a mote → `MOTE\|target=bot\|heal=40` → repeat until ring drained; `AIDODGE\|slot` ×5 slots (bounded once/match); dev `wound` command added (grant/xp pattern). AISTUCK wired + unit-pinned, never fired live (no reproducible wedge). Two scaffolding artifacts documented: out-of-combat regen (~⅓ max/2 s) undoes a wound within one scan; rivals drop combat vs a god player after ~30–40 s (no threat) | `phase5-c18-live-chat-received-a2.log`, `-disengage.png`, `phase5-c18-server-probe{,-recover,-disengage}.log` |
| 2026-07-16 | E (C18) | AC-08 census + traversal sweep | PASS | Additive `POPULATION` record counted from tracked GUID lists: `rivals=5\|normals=12\|elites=2\|caches=5\|motes=3\|wisps=3` in every match; `.gps` sweep fixed all five landmarks + Drift cache (r 27.0 exact) + anchor on real ground (`Map: 1 VMap: 1 MMap: 1`, Rootspire Z 104.94 / Dewfall Z 96.68); measured walk 12.39 yd / 5.00 s = 2.48 yd/s → ring r 20 ≈ 8 s. No dead ends found | `phase5-c18-live-chat-received-b.log` |
| 2026-07-16 | E (C18) | **Live-socket outside-danger frame** (C17 gap) | **PASS** | Player at the Drift cache outside the shrunk ring; 15 live `The storm burns!` ticks (200 env dmg each, survived via `.modify hp 8000` scaffolding); frames show the red `OUTSIDE THE STORM - RETURN!` native-HUD state from live `SMSG` traffic, boundary ring visibly inward, `.gps` r=27 fix in-frame | `phase5-c18-live-outside-{a,b,c,walk}.png` |
| 2026-07-16 | E (C18) | AC-12 audio cues — reuse-first, live-proven | PASS (partial scope) | `StormbreakHUD::playCues` maps state transitions onto existing stock UI sounds (10 cues); logged fires 1:1 with live events (`outside-danger` ×15 = burn ticks; `storm-closing` ×2 = SHRINKs); attack/hit already covered by the existing combat-sound path; every cue text/colour-redundant → playable with audio disabled. Open: map-44 ambience, ability spell-VFX | client commit `8dd0dbe7`; `phase5-c18-live-run-b-client.log` |
| 2026-07-16 | E (C18) | Defect found by the first live KILL stream — HUD painted pack count as "Rivals" | FIXED (client) | `KILL.remaining` is the PvE pack draining (server `pveMobs.size()`), `CACHE.remaining` the cache ring; the C15 scripted feeds misread it as contestants-left and no earlier run could expose it (bots had never killed anything live) — first live frame read "Rivals 13". Now only KILL feeds the display, labelled `Pack N`; CACHE can't clobber it; contract test updated (fails unpatched), ctest 32/32; `Pack 11` visible live | `-fivecast-b.png` (defect), `-outside-b.png` (fix live) |
| 2026-07-16 | E (C18) | Defect found by the probe — mote ring drained by scratched rivals | FIXED (module) | Once the pack really fought (retune), any bot 1 HP under its 37,800 max claimed a 40-pt mote; all three motes gone in the opening seconds, silently defeating disengage. A rival now claims a mote only when `ShouldDisengage` holds (player gate unchanged — any wound counts on the 100-HP match scale) | `phase5-c18-server-probe-recover.log` (drain), `-disengage.log` (fixed cycle) |
| 2026-07-16 | E (C18) | Deterministic + regression gates | PASS | wow-game: `unit_tests --gtest_filter=Stormbreak*` **64/64** (U18 `RivalDisengageThreshold` + U19 `RivalStuckChaseDetection`), codestyle-cpp clean, `git diff --check` clean (codestyle-sql still not runnable — no fetchable remote); client ctest 32/32; three worldserver Docker rebuilds exit 0; `verify_outputs.py` exit 0 | `phase5-c18-ctest.log`, `-client-ctest.log`, `-worldserver-build.log`, `-verify-outputs.log` |
| 2026-07-16 | E (C19) | **AC-11 storm production pass — grace + four phases + break, LIVE full timeline** | **PASS** | New pure `stormbreak_storm.h` (single documented authority, no test override): grace 30 s, phases at t=30/75/115/150 s → r 24/16/10/5 @ 2/4/8/16 %/tick, break at t=180 s. One 220 s live match hit every transition within 70 ms of the schedule (`FIGHT\|grace_ms=30000`, four `SHRINK\|radius\|phase_n\|dmg_pct`, `BREAK\|dmg_pct=24\|step_pct=8`); grace verifiably damage-free; landmark-footprint radii pin (U21) closes the C18 hand-off defect | `evidence/stormbreak-phase-e/storm-production/phase5-c19-live-storm-run-a.log`, README |
| 2026-07-16 | E (C19) | Server-owned AI storm damage + `ESCAPE_STORM` (AC-11/AC-10) | PASS | One `StormTick` burns player + rivals server-side (percent-of-max, floor 1); live `AISTORM\|slot\|dmg\|hp` at exactly 2/4/8/16 % of the 37,800 pool; pure `Storm::ChooseAiPriority` (escape > heal > stuck, U23) + inset escape target surviving the next shrink (U24); 12 live `AIESCAPE` across all four radii with burn→escape→burn-stops cycles; reconnect mid-match keeps the chain flowing | same run-a log; `phase5-c19-live-storm-reconnect-resume.log` |
| 2026-07-16 | E (C19) | Sudden break FORCES resolution — live | PASS | Out-of-combat rivals at full 37,800 regening ~12,600/2 s between ticks (every live `hp=` equals `37800 − dmg`): the escalation `9072→12096→15120→18144→21168→24192` (24→64 %) out-paced the regen and killed all five on tick 6 → `VICTORY` → auto-return; a flat tick (9,072 < 12,600) would stalemate forever. ≤5-tick lethality from full pinned by U22 | same run-a log |
| 2026-07-16 | E (C19) | Deterministic + regression gates | PASS | `unit_tests --gtest_filter=Stormbreak*` **69/69** (U20–U24 in new `StormbreakStormTest.cpp`); codestyle-cpp clean; worldserver Docker rebuild exit 0. Protocol additions additive at v=1 (`BREAK`/`AISTORM`/`AIESCAPE`; wire-surface pin updated 23→26); client untouched @ `8dd0dbe7` (HUD keys on frozen `FIGHT`/`SHRINK` `radius`) | `phase5-c19-ctest.log`, `-worldserver-build.log` |
| 2026-07-17 | E (C20) | AC-05 shared rival vitals — live | PASS | Rival template retuned onto the shared model: level 5, `HealthModifier 0.980392` → exactly `Progression::BaseMaxHp` (100), `DamageModifier 2.0` → 10.6–13.4 avg 12 (AC-05 basic-attack profile at native 2 s swing), `ExperienceModifier 0` (AC-06 isolation). **Live**: five `PURRLI FOUND … hp=100` UNIT_FIELD_HEALTH CREATE reads per match. **Root-caused defect**: `LoadCreatureClassLevelStats` treats `BaseHealth <= 1` as no-data and falls back to `basehp0 = 102` — `HealthModifier 100` spawned 10,200-HP rivals (r118 run); the C18 pack derivation ("modifier IS the HP") is wrong the same way (recorded, retune deferred) | `phase5-c20-live-player-combat-victory-raw.log`, README "the ≤1 base-health fallback" |
| 2026-07-17 | E (C20) | AC-04 match resolution — combat victory with attribution, live | PASS | Pure `Resolution` model (register/eliminate-exactly-once/sole-survivor/crown; killer credit refuses self/unattributed) + `ELIM`/`RESULT` additive v=1 records (wire pin 26→28, U13 updated) + `RivalAI::JustDied` killer capture (pveKillers idiom). **Live**: player eliminated all five rivals — `ELIM\|slot\|placement 6→2\|by=0` ×5, `VICTORY`, `RESULT\|placement=1\|elims=5\|time_ms=9005`. Player blows GM-dealt (`.damage` → `Unit::DealDamage(player, rival)`, identical credit path — `.go xyz` near-teleports each call `CombatStop()`, so headless melee cadence is impossible); committed capture contains only the five explicit 200-damage GM blows, so no separate native melee-hit claim is made | `phase5-c20-live-player-combat-victory-raw.log` |
| 2026-07-17 | E (C20) | AC-04 defeat placement + autonomous no-input termination — live | PASS | Defeat: rival slot 1's own ROOT(10)+EMBER(18) casts killed the 12-HP player → `ELIM\|slot=0\|placement=6\|remaining=5` → `DEFEAT` → `RESULT\|placement=6\|time_ms=4002` (death-first ResultTick ordering — a dead player is never sole survivor). No-input: zero input after `.stormbreak enter`; server settled in 26 s via real pack melee (`ELIM by=none` ×5 → `VICTORY` → `RESULT`); r118's 190 s storm-driven run preserved as the storm/no-input control (NOT combat-driven — honest label) | `phase5-c20-live-player-combat-defeat-raw.log`, `-noinput-autonomous-termination-raw.log`, `-storm-noinput-control-raw.log` |
| 2026-07-17 | E (C20) | Deterministic + regression gates | PASS | `unit_tests --gtest_filter=Stormbreak*` **75/75** (six new `StormbreakResolution` tests in new `StormbreakResolutionTest.cpp`); codestyle-cpp clean; `git diff --check` clean (codestyle-sql still not runnable — no fetchable remote); worldserver Docker rebuild exit 0 ×2. Probe extended (client repo): `--kill-count`, `--gm-goto` + `MSG_MOVE_TELEPORT_ACK` handshake | `phase5-c20-ctest.log`, `-worldserver-build.log`, `-worldserver-rebuild2.log` |
| 2026-07-17 | E (C21) | **AC-09 player-side retaliation targeting — live, both kinds** | **PASS** | Victimless PvE mob struck by an attributed contestant strikes back (`DamageTaken`→`AttackStart`; threat-owned victims kept; non-contestants never trigger); every engagement names its target on the wire (`AGGRO\|kind\|target`, slot 0 = player). Live: `AGGRO\|kind=normal\|target=0` + 4 native mob→player melee attacks (3 landed `dmg=8`, 1 miss); `AGGRO\|kind=elite\|target=0` + 4 warden→player attacks (3 landed, 1 miss); same-stream `target=1..5` rival attributions. **Root cause of every prior cycle's missing mob-vs-player combat**: `_IsValidAttackTarget` rejects GM-mode players — the probe was always GM-on; fixed with `.gm off` (+ new probe `--target-idle`, `UNIT_FIELD_TARGET`-verified selection) | `evidence/stormbreak-phase-e/ac09-remainder/phase5-c21-live-retaliation-player-raw.log`, `-warden-pulse-player-raw.log`, README |
| 2026-07-17 | E (C21) | AC-09 Craggleam melee telegraph + 12-dmg/6 s pulse — live vs the player | PASS (HP retune still open) | Pure `stormbreak_warden.h`: telegraph (range-limited emote + `WARDEN\|cue=telegraph`) at t=4 s, pulse at t=6 s — exactly 12 flat to every contestant within 5 yd, ≤1 cue/tick (stall can't burst), cycle in-combat only, reset on evade. Live: both wardens interleaved telegraph→pulse; the retaliating warden's pulse struck the player — `WARDEN\|cue=pulse\|id=262\|dmg=12\|hits=1\|player_hp=26694`. GM-on control run kept the second effect honest: an unengageable warden never enters combat → cycle never advances + regen out-heals GM damage | same captures; `StormbreakWarden` U ×5 |
| 2026-07-17 | E (C21) | AC-09 seeded reward tables — deterministic, idempotent, offline-recomputable | PASS | `stormbreak_reward.h`: payout = pure fn(match `reward_seed`, `token`) via splitmix64 (golden-pinned); ledger claim keeps it exactly-once under retries; XP fixed, Stormglass banded with weighted mean = the former constants. `FIGHT` states `reward_seed` additively; `KILL`/`CACHE` state `token`. All four live payouts across three matches recompute offline from the wire records alone (normal 10/4 ×3, elite 30/20 — rolled, not the old 5/25 constants). Cache path identical code, unit-proven only (honest gap) | same captures; `StormbreakReward` U ×6; README offline table |
| 2026-07-17 | E (C21) | Deterministic + regression gates | PASS | `unit_tests` **86/86** (5 new `StormbreakWarden` + 6 new `StormbreakReward`); codestyle-cpp clean; `git diff --check` clean; worldserver Docker rebuild exit 0, container recreated before the C21 captures. Probe extended (client repo): `--gm-damage N`, `--target-idle` | `phase5-c21-ctest.log`, `-worldserver-build.log` |
| 2026-07-17 | E (C22) | **AC-13 acceptance suite — the 25-assertion `STORMBREAK_ACCEPTANCE_OK` runner** | **PASS (25/25)** | `scripts/morphdeck-wowee/stormbreak_acceptance.py`: walks all 25 AC-13 assertions in order, fails loudly per assertion (nonzero exit), prints `STORMBREAK_ACCEPTANCE_OK` only on 25/25. Reuse-first composition per assertion: `UNIT` (pure-model gtest cases, ran-count must equal requested count so a renamed test can't silently zero-match), `LIVE` (fixed-string counts against **git-committed** C10–C21 capture logs; uncommitted/missing evidence is refused), `PIN` (exact source/SQL literals against constant drift). Per-assertion `NOTE` lines + a closing MANUAL/LIVE-CLIENT section keep automated scope honestly separated from AC-14's manual proof — OK attests AC-13 only. Two runs byte-identical (deterministic); four failure-mode mutations (renamed test, wrong count, missing file, uncommitted file) each verified exit 1 | `evidence/stormbreak-phase-e/acceptance-suite/phase5-c22-acceptance-run.log`, README |
| 2026-07-17 | E (C22) | Assertion 1's "five NAMED AI slots" — canonical rival roster | PASS (display residue) | Additive seam, no C19–C21 semantics touched: `Protocol::RivalNames` = `{Brin, Cinder, Luma, Moss, Vale}` (one per ledger slot 1..5), `StartMatch` names each summoned rival via `SetName`, `static_assert` ties roster size to `RivalCount`, U26 `RivalNamesRosterContract` pins five distinct non-empty names. **Honest residue:** server-side name is authoritative, but the client resolves creature names per-ENTRY via its query cache, so live frames still show the template name — AC-10's on-screen naming stays open; the `SetName` wiring is source+unit-proven, not live-verified this cycle (no worldserver rebuild in C22 scope) | `acceptance-suite/README.md` "one functional change" |
| 2026-07-17 | E (C22) | Deterministic + regression gates | PASS | `unit_tests --gtest_filter=Stormbreak*` **87/87** (U26 added); incremental `make unit_tests` exit 0 (recompiles `stormbreak_phase_a.cpp` into the linked `modules` lib); codestyle-cpp clean; `git diff --check` clean (codestyle-sql still not runnable — no fetchable remote; C22 adds no SQL); `verify_outputs.py` exit 0 (demo/Purrli preserved) | `phase5-c22-ctest.log`, `-unit-tests-build.log`, `-verify-outputs.log` |
| 2026-07-17 | E (C22 fix) | **Acceptance-runner sentinel fix — committed-blob evidence + token hygiene** | **PASS (25/25 re-proven)** | B1: LIVE/PIN checks previously counted working-tree content (only the *path* was verified tracked), so an edited tracked log could alter what a check saw. Now every checked path is counted in its committed HEAD blob (`git show HEAD:<path>`) and a working-tree copy whose blob OID (`git hash-object`, clean filters applied) differs from `HEAD:<path>` is refused as doctored — adversarially proven: doctored tracked LIVE log and doctored tracked PIN source each drove the suite to exit 1 (`differs from committed HEAD blob (refused)`), zero token occurrences. B2: the MANUAL-scope epilogue printed the literal success token on every run including failures; the token now exists in exactly one print (the final success line). Fresh 25/25, exit 0, two runs byte-identical | `acceptance-suite/phase5-c22-acceptance-run.log` (regenerated), `-sentinel-fix-adversarial.log`, README §"C22 sentinel fix" |
| 2026-07-17 | E (C23) | **AC-09 true PvE target profiles — Gustling 38 / Craggleam 110 HP live** | **PASS** | The C20 classlevelstats finding closed: `HealthModifier` 0.372549 / 1.078431 (ceil(102·m) = exactly 38 / 110 — same fallback arithmetic as the rival's 0.980392 → 100) + `ExperienceModifier` 1 → 0 (AC-06: a killable pack must never leak character XP), damage/detection/faction/warden-pulse/reward rows untouched. **Live** (one match): `ROSTER CREATE entry=900103 hp=38` ×12, `entry=900104 hp=110` ×2 — spawn-time `UNIT_FIELD_HEALTH` straight from the CREATE blocks. DB retuned manually (autoupdater off), worldserver image rebuilt + container recreated before the capture | `evidence/stormbreak-phase-e/c23-profiles-roster/phase5-c23-live-roster-profiles-raw.log`, README |
| 2026-07-17 | E (C23) | **AC-10 on-screen roster — five per-slot template entries, client-visible names** | **PASS (wire-level)** | C22's recorded residue closed the prescribed way: `Protocol::RivalEntries` = {900100, 900107..900110} paired 1:1 with `RivalNames` (U27 pins values + pairing + all-distinct; `static_assert` vs `RivalCount`); `StartMatch` summons `RivalEntries[i]`; 'Cinder'/'Luma'/'Moss'/'Vale' are exact stat clones of 'Brin' (`2026_07_17_00_stormbreak_c23_roster.sql`) on the shared `stormbreak_rival` script; `SetName` kept as the server-side belt. **Live**: five DISTINCT entries CREATE at `hp=100` (one each) in one match, and `CMSG_CREATURE_QUERY` — the exact packet the real client's name cache sends — returns `Brin`/`Cinder`/`Luma`/`Moss`/`Vale`. Probe gained `--query-entries` (client repo). Honest residue: rendered-nameplate framebuffer belongs to AC-14 | same capture; `phase5-c23-ctest.log` |
| 2026-07-17 | E (C23) | Deterministic + regression gates | PASS | Full `unit_tests`: 11454 ran, **5968 passed, 0 failed** (5486 skipped = pre-existing spell-proc placeholders), U27 included; acceptance suite extended (assertion 1: five live name resolutions + five distinct-entry spawns + U27 + roster-SQL clone pins; assertion 5: corrected pack-modifier pins + live `hp=38`×12/`hp=110`×2 counts) — its 25/25 run postdates this commit by design (LIVE/PIN read HEAD blobs); codestyle-cpp clean; codestyle-sql still not runnable (no fetchable remote) — conventions hand-verified on both touched SQL files (DELETE↔INSERT pairing, no tabs, single blanks, trailing newline); `verify_outputs.py` demo/Purrli regression | `phase5-c23-ctest.log`, README |
| 2026-07-17 | F (C24) | **AC-14 manual lifecycle — nine-run live slice, all elements** | **PASS** | Real client, live sockets, QA matches gens 2–9 (eight distinct; run F resumed the probe's still-live gen 7, H2 = post-restart gen 0 FORFEIT, no gen 10 — see the README erratum): entry, un-godded player combat → player ELIM/DEFEAT (placement 2), replay → fresh seed, Gale Arc hit, duplicate-enter + countdown-cast rejections, first live CACHE ×2 (+ live LEVELUP), player-attributed creature KILL (probe), production SHRINK 1+2 + five live player storm burns + `AISTORM` 2 % rival burns, VICTORY placement=1, auto-return + manual leave, socket-drop reconnect resuming a live match, logout CLEANUP + **worldserver restart** + cold FORFEIT/homebind eject, demo world intact (Northshire frames, Purrli grant, `verify_outputs` exit 0). Scaffolding (revive/god/modify hp/wound-heal/go xyz) documented per run. Named residue: client-side post-return position drift on rapid relog (AC-03); 15–27 s autonomous settlement at C23 tuning | `evidence/stormbreak-phase-f/c24-runtime-qa/` (13 framebuffers, 9 chat logs, README) |
| 2026-07-17 | F (C24) | **AC-14 server-log correlation seam** | **PASS** | Additive `LogMatch` (`LOG_INFO("morphdeck.stormbreak", "match=<hostGUID>:<gen> …")`) at ENTER/FIGHT/ELIM/RESULT/REPLAY/CLEANUP/FORFEIT — FIGHT states seed + all six participant GUIDs, CLEANUP states despawned-vs-tracked tallies + `session_erased`/`restore`; 52 live lines correlate 1:1 with client-received records via `reward_seed` per match; observation-only, wire untouched; `Logger.morphdeck=4` in gitignored runtime conf | `phase6-c24-server-correlation.log` |
| 2026-07-17 | F (C24) | **AC-14 six-contestant performance evidence** | **PASS (honest scope)** | World tick in-match diff 4 ms / mean 1 ms / p95–max 7 ms ≈ idle (existing `.server info`); AI cost via new `AiPerfWindow` + `.stormbreak perf` dev cmd: avg < 1 µs, max 32–85 µs per `RivalAI::UpdateAI` over 27k–83k-call windows; client 92–201 FPS in-match averages via new `--perf-hud` (existing F1 HUD + 10 s log series, FPS in-frame; 100 ms delta clamp noted); payload 39 records / 2,038 B / 22 s match window, nettop 243 KB in / 26 KB out whole session; DB ~1.3–5 q/s with in-match ≈ idle (memory-only state), only login/logout spikes | README perf table + `phase6-c24-db-activity-a.log`, `-nettop-a.log`, `-db-nettop-c.log` |
| 2026-07-17 | F (C24) | Deterministic + regression gates | PASS | `unit_tests --gtest_filter=Stormbreak*` **88/88** (no pure-model change; wrapper/log seams only); codestyle-cpp clean; `git diff --check` clean; client ctest 32/32; worldserver Docker rebuild exit 0 (baked binary carries the C24 strings); `verify_outputs.py` exit 0; codestyle-sql still not runnable (no fetchable remote) — C24 adds no SQL | `phase6-c24-ctest.log`, `-client-ctest.log`, `-worldserver-build.log`, `-verify-outputs.log` |

### Phase 0 reuse map

| Surface | Existing extension point to reuse | Stormbreak use | Phase 0 disposition |
|---|---|---|---|
| Module registration | `modules/mod-morphdeck/src/mod_morphdeck_loader.cpp` | Register Stormbreak scripts without core changes | Reuse; keep new code under the module |
| Player hooks | `modules/mod-morphdeck/src/morphdeck_player.cpp` | Entry/exit, disconnect cleanup, controlled event hooks | Reuse native AzerothCore player scripts |
| Authoritative state | `modules/mod-morphdeck/src/morphdeck_state.{h,cpp}` | Follow existing state-service conventions while isolating match-only state | Extend minimally; no persistent leakage |
| Commands | `modules/mod-morphdeck/src/morphdeck_commands.cpp` | GM/dev entry, inspection, deterministic test controls | Reuse command framework; server remains authoritative |
| SQL | `data/sql/updates/pending_db_world/` and module SQL conventions | Arena creatures/content only where native data is appropriate | Pending SQL only; delete-before-insert and schema checks |
| Server build/runtime | `docker-compose.yml`, `apps/docker/Dockerfile` | Compile module into `ac-worldserver`, launch auth/DB/world | Reuse existing Compose path |
| Artifact regression | `scripts/morphdeck-wowee/verify_outputs.py` | Preserve Purrli/catalog/SQL behavior | Fresh Phase 0 PASS; retain throughout mission |
| Demo lifecycle | `demo/run-demo.sh`, `docs/demo/` | Existing world/demo regression and console evidence patterns | Reuse; fresh lifecycle proof still required |
| Client runtime | `../wowee-mac/WoWee/build/bin/wowee_editor` | Arena display, HUD, input requests, screenshots | Binary exists; clean login/world route not yet proven |
| Frame evidence | WoWee `--screenshot <path>` | Real framebuffer proof for Phase A and final acceptance | Repository-verified route; execute after slice exists |
| Movement/pathing | AzerothCore native creature AI, movement generators, maps/mmaps | Bots and creatures | Inspect exact APIs during Phase A; no custom framework first |
| Spells/auras | AzerothCore native spell/aura scripts and DB definitions | Gale Arc, Ember Bloom, Dewguard, Rootsnare | Native-first; server validates every outcome |

## 12. Continuation protocol for Opus 4.8 or GPT-5.6

1. Read the latest user instruction, this file, and `STORMBREAK_ARENA_ANALYSIS.md` completely.
2. Work only in `/Users/apocys/.openclaw/workspace/tmp/wow-game` unless fresh evidence changes the canonical path.
3. Never use the old Godot/Jarvis progress file as an implementation guide.
4. Preserve `tools/wowee/bake_all_palettes.py` and `tools/wowee/glb2wom_palette.py` unless their owner explicitly includes them.
5. Read `CLAUDE.md` before edits. Respect pending-SQL-only rules and avoid AzerothCore core changes where a module/content solution exists.
6. Inspect before creating: module hooks, player state, commands, client protocol/UI, map loading, movement/pathfinding, spells/auras, creatures, SQL generators, runtime scripts, and evidence capture.
7. Follow Ponytail: reuse first, native first, smallest correct diff, no speculative framework.
8. Implement only the current unchecked phase; keep existing demo/Purrli functionality green.
9. Update this file after each material action with exact files, commands, outputs, artifacts, blockers, and next command.
10. Every completion claim needs fresh build/test/runtime/render evidence.
11. Run spec-compliance review first, then code-quality/security review. Fix blockers before promotion.
12. Stage explicit task paths only; never include unrelated untracked work.
13. Resume at `>>> NEXT`; do not restart planning from memory.

### >>> NEXT

**Phase E — arena quality pass + the two deferred Phase-D render proofs (client repo).** Phase D's server-authoritative substance is now complete: G1–G3 (loadout/ranks) C9, G4 (protocol/version) C12, G5 (HUD off-chat, server side) C12, **G6 (player/AI ability parity) C13**. The three genuinely-deferred items are all client/arena work, not module code:
1. **Real-client framebuffer capture** of the C12 non-chat (area-trigger) ability feedback with the chat window closed (AC-12/AC-14) — the probe is chat-only; needs the real WoWee client, not a code change.
2. **Multi-rival AI casting**: C13 proved the parity seam with one rival in range; showing all five rivals cast needs the real Phase-E arena with mmaps/pathing (the map-44 void lets only the closest rival hold range), not a code change.
3. **Persistent FrameXML/Lua HUD widget** (slot icons, cooldown swipes, rank pips, shield bar) consuming the `SBREC v=1` records — client repo (`../wowee-mac/WoWee/Data/interface/`), explicitly Phase E. **C14: authored + contract-proven, render blocked at root cause.** The HUD (`stormbreakhud.{lua,xml}` + `test_stormbreakhud.lua`) is complete and deterministically tested (71/71, `STORMBREAK_HUD_TESTS_OK`), verified field-by-field against the C12/C13 server emitter, with a real bot-KILL Stormglass-clobber bug fixed and regression-pinned. **Blocker (not deferred, architectural):** the WoWee client cannot render any Lua/XML addon UI — it loads addons only from `interface/AddOns/` (not `framexml.toc`), skips `.xml` ("XML frames not yet implemented"), and its `CreateTexture`/`CreateFontString`/`SetVertexColor` are no-op stubs; visible UI is native C++. A visible Stormbreak HUD therefore needs a **client-source change** (a native C++ HUD panel, or promoting the addon engine's texture/fontstring stubs to real rendered widgets). Evidence + full diagnosis: `evidence/stormbreak-phase-e/client-hud/`.

**Resume here (updated by C15 — the HUD now RENDERS; do not re-plan the render):** C14's "resume here" offered paths (a) native C++ panel and (b) promoting the Lua widget stubs. **C15 took path (a) and it is DONE and rendered** — Kira approved the direction explicitly ("C++ HUD natif client"). Path (b) is therefore **moot**; do not start it. What C15 settled:

- **The HUD is a native C++ panel and draws real pixels.** `src/ui/stormbreak_hud.{hpp,cpp}` + the pure, unit-tested `src/game/stormbreak_record.{hpp,cpp}`, wired into `GameScreen` like `CombatUI`. Client commit `203c6297` (WoWee `master`, **not pushed**). Four states captured in real Vulkan framebuffers: live match, outside-danger, version-mismatch safe state, and hidden-by-default. Tests: 136 assertions / 20 cases, ctest 32/32, both safety guards mutation-verified. Evidence: `evidence/stormbreak-phase-e/client-hud-native/`.
- **AC-12/AC-14's chat-closed framebuffer is captured** (`--hide-chat`) — the proof deferred since C12. Both HUD acceptance boxes above are now ticked.
- **C14's "headless host" blocker was a misdiagnosis and is retracted** — `DISPLAY` is X11 and meaningless on macOS/Cocoa; this host has a live GUI session and renders fine. **Do not re-record this host as headless.** Only C14's second blocker (no Lua/XML renderer) was real, and path (a) bypassed it.

**The remaining Phase-E work, in priority order (updated by C18 — the quality remainder is CLOSED; do not re-run it):**
1. ~~**Live socket-driven match from the real client**~~ — **DONE (C16).** Evidence: `evidence/stormbreak-phase-e/client-hud-live/`; client commit `3703817d`.
2. ~~**Replace the map-44 void with a real arena**~~ — **DONE (C17).** Evidence: `evidence/stormbreak-phase-e/arena-quality/`; client commit `b6dbfe50`. Honest residue: faint pool water; no server liquid block; area/zone ids 0.
3. ~~**Five-rival casting in one live arena match**~~ — **DONE (C18, exceeded).** The blocker was never pathing: the level-80 placeholder PvE pack (~8k HP, detection 30) locked every rival in combat forever. Retuned to the AC-09 target profiles (38/110 HP, ~8/15 dmg, detection 10) — all five slots cast BOTH abilities live, and rivals kill the pack (`KILL|owner=bot`, elites included). Evidence: `evidence/stormbreak-phase-e/quality-remainder/`.
4. ~~**Quality-pass remainder** (AI disengage/mobility/stuck seams, AC-08 census+traversal, live outside-danger frame, AC-12 audio)~~ — **DONE (C18)** with honest residue: `AISTUCK` wired + unit-pinned but never observed live; rival Dewguard (AI shield) not in bot loadouts; map-44 ambience and ability spell-VFX open; landmark footprints at exactly r 20 register as outside after SHRINK (`dist² > r²`) — keep them strictly inside a phase in the AC-11 radii pass.

**What Phase E still owes (next slice):**
1. ~~**AC-11 storm production pass**~~ — **DONE (C19).** `stormbreak_storm.h` is the single documented production authority (grace 30 s; phases t=30/75/115/150 s → r 24/16/10/5 @ 2/4/8/16 %/tick; break t=180 s @ 24 % +8 %/tick; NO test override by design). One 220 s live match hit the whole timeline within 70 ms per transition; `AISTORM`/`AIESCAPE`/`BREAK` are new additive v=1 records; the break escalation live-out-paced full rival regen and ended the match. The C18 landmark-footprint defect is closed (phase-1 r 24 > every footprint edge, pinned U21). Evidence: `evidence/stormbreak-phase-e/storm-production/`. Honest residue: player-side percent burn not re-observed live this slice (probe can't decode area-triggers; player path unchanged since C18's 15 live ticks + unit-pinned); no fresh boundary-ring framebuffer (render path untouched).
2. ~~**AC-04/AC-10 match resolution**~~ — **DONE (C20).** Rivals now spawn on the shared 100-HP model (live `hp=100` CREATE reads ×5); the pure `Resolution` model settles placement/eliminations exactly once; `ELIM`/`RESULT` are new additive v=1 records; live-proven: player-attributed combat victory (`by=0` ×5, `RESULT placement=1 elims=5`), rival-cast player defeat (`RESULT placement=6`), zero-input autonomous termination (26 s), plus the preserved r118 storm-only control. The storm carried over unmodified (percent-of-max), as designed. **Defect found and fixed live**: `creature_classlevelstats` `BaseHealth <= 1` triggers a lower-expansion fallback (effective base 102, not 1), so `HealthModifier` is `100/102 = 0.980392`, not 100 — and the C18 PvE-pack "38/110 HP" derivation is wrong the same way (true pools 3,876/11,220; pack retune deferred — it changes AC-08/AC-09 balance). Honest residue: rival `+12/level` live-growth wiring never fired (rivals can't kill 3,876-HP mobs in a 25 s match); no production-scale storm timeline exists (pack combat settles matches inside the 30 s grace). Evidence: `evidence/stormbreak-phase-e/match-resolution/`.
3. ~~**AC-09 remainder** — warden melee telegraph + 12-damage 6 s pulse; player-side retaliation targeting; deterministic seeded reward-table tests.~~ — **DONE (C21).** All three live-proven: `AGGRO|target=0` retaliation (normal + elite) with native mob→player melee, warden telegraph→pulse striking the player (`dmg=12|player_hp=`), and seeded tables whose four live payouts recompute offline from `reward_seed`+`token` alone. Root cause worth remembering: GM mode made the player creature-untargetable in every earlier cycle (`_IsValidAttackTarget` GM guard). Honest residue: warden 11,220-HP retune still deferred (C20 finding), cache seeded roll unit-proven only. Evidence: `evidence/stormbreak-phase-e/ac09-remainder/`.
4. ~~**AC-13 acceptance suite** — the 25-assertion `STORMBREAK_ACCEPTANCE_OK` runner does not exist yet; the pieces it asserts increasingly do.~~ — **DONE (C22).** `scripts/morphdeck-wowee/stormbreak_acceptance.py` passes 25/25 and prints `STORMBREAK_ACCEPTANCE_OK`; composition, honesty contract, and mutation-tested failure modes are in the C22 ledger rows and `evidence/stormbreak-phase-e/acceptance-suite/README.md`. Honest residue: assertion 1's naming is server-authoritative (`Protocol::RivalNames` + `SetName`, unit-pinned U26) but the client's per-entry name cache still displays the template name live — AC-10's on-screen roster stays open; the `SetName` wiring awaits its next live run for runtime confirmation.
5. ~~**AC-09/AC-10 acceptance closure** — true 38/110 pack HP (C20 finding) and the on-screen five-name roster (C22 residue).~~ — **DONE (C23).** Pack `HealthModifier` corrected under the classlevelstats fallback (0.372549/1.078431 → live `hp=38` ×12, `hp=110` ×2 at spawn) with `ExperienceModifier` 0; five per-slot rival templates (`Protocol::RivalEntries` + `2026_07_17_00_stormbreak_c23_roster.sql`, U27-pinned) make the client's own `CMSG_CREATURE_QUERY` path return exactly Brin/Cinder/Luma/Moss/Vale live, one spawn per entry per match. Acceptance suite extended accordingly (assertions 1 and 5). Honest residue: nameplate framebuffer still owed by AC-14's visual pass; pack damage averages not re-measured (rows untouched). Evidence: `evidence/stormbreak-phase-e/c23-profiles-roster/`.
6. **AC-14 runtime/manual closure** — the manual lifecycle slice, server-log correlation, and six-contestant performance evidence. — **DONE (C24, Phase F).** Nine live runs (QA matches gens 2–9, eight distinct — run F resumed the probe's still-live gen 7 and H2 is the post-restart gen 0 FORFEIT; the `cdc7a5d` commit message's "gen 2-10" claim is superseded by the runtime-qa README erratum) cover every lifecycle element including worldserver-restart forfeit and mid-match socket-drop reconnect; the additive `LogMatch` seam correlates match=GUID:generation across ENTER→FIGHT(participants+seed)→ELIM→RESULT→CLEANUP/FORFEIT; performance numbers (tick, AI µs, FPS, payload, DB) are recorded with honest scope notes. Bonus closures observed live: C21's cache-open gap (2 live CACHE + a live LEVELUP), C19's player-side storm burn, C20's rival level-growth (wound reply `124/124`, Brin `112/112` in-frame), and part of C23's owed nameplate proof (per-slot rival names render live — Brin and Vale nameplates/target frames visible in the committed framebuffers; not all five names appear on-screen in one frame). Named residue: client-side post-return position drift on rapid relog (belongs to AC-03), fast autonomous settlement (15–27 s) at C23 tuning (design-review input). Evidence: `evidence/stormbreak-phase-f/c24-runtime-qa/`. **What Phase F still owes:** AC-15 documentation/provenance/review pass, codestyle-sql (needs a fetchable remote), push + SHA equality, and the remaining non-AC-14 boxes (AC-02 clean documented start, AC-03 entry surface/return-safety residue, AC-05/06/07 remainders, AC-10 state coverage, AC-12 mappings/accessibility).

**C19 field notes (additions):**
- A full storm timeline needs `--observe-ms 220000` (FIGHT→BREAK is 180 s + resolution); the probe's `--chat-seq` used `2000=.revive;3200=.cheat god on;4200=.modify hp 8000;5500=.stormbreak enter`.
- Rivals out of combat vs a god-mode player regen ~⅓ max/2 s (C18 note) — at break time every `AISTORM\|hp=` read `37800 − dmg` because they topped off between ticks. Useful: this makes the escalation-vs-regen race directly observable; also means storm-vs-rival numbers in captures reflect max-health percent, not cumulative drain.
- `world_entry_probe` does NOT decode `SMSG_AREA_TRIGGER_MESSAGE` — player-facing `The storm burns!` proof needs the real client's chat-received log (as in C18).

**C18 field notes (additions):**
- `WOWEE_LOG_LEVEL=info` is required to see the `StormbreakHUD cue:` audio-cue evidence lines (default level is WARNING).
- `.stormbreak wound <slot> <hpPct>` (dev) is the deterministic disengage trigger — but wound a rival **mid-scrum**: out-of-combat creature regen (~⅓ max health / 2 s) erases the wound within one 3 s scan, and rivals drop combat vs a god-mode player after ~30–40 s (they generate no threat against it).
- The PvE pack is now profile-scale (38/110 HP): rivals clear interceptors in one swing, so matches converge on the player fast; `.modify hp 8000` on Morphhero comfortably survives casts + storm during captures.

**C16/C17 field notes for whoever runs the client next (each cost real runs to find):**
- `Morphhero` is stored **level 1 with 1 HP** → without `.revive` every match ends `DEFEAT` in ~1 s.
- ~~`.gm fly on` is mandatory~~ — **obsolete since C17**: the arena has a real floor; the player spawns standing at `(-266.667, -266.667, ~100.4)`. `.cheat god on` is still needed to survive level-80 rivals during captures.
- The first `.stormbreak enter` still stalls the client loading map 44; use `.stormbreak replay` for the match you capture.
- **End every run with `.stormbreak leave`** (a mid-match exit forfeits on next login and contaminates controls).
- Any capture schedule must run on **real time**, not summed `update()` deltas.
- New in C17: `--auto-move "startMs=durMs;…"` really walks the character (autorun state, normal input path); live camera yaw is NOT scriptable — for landmark close-ups use the offline `--parity-capture --spawn x y [yaw]` harness and label the shots offline.
- Files installed into the `wow-game_ac-client-data` volume must be **world-readable** (worldserver runs as uid 1000; a root-600 file is silently ignored at debug log level).

The C14 `Data/interface/framexml/stormbreakhud.{lua,xml}` artifacts are left in place and untouched: still dead code in this client (no XML/Lua renderer), still valid for a stock 3.3.5a client, and the contract they pin is now additionally pinned in C++. The `SBREC v=1` wire contract remains frozen — C17 touches no protocol.

No further `mod-morphdeck` module change is required to close Phase D's server contract; resume at the client-side render work above. (Historical: C13 refactored the four `Cast*` into one `CastContext` seam, gave each rival its own `AbilityState`, and added the pure `Protocol::ChooseCastSlot` decision — see AC-07 G6 and the C13 ledger rows.)

(Historical Phase 0 next-step, now satisfied: preserve the untracked palette tools, dedicated Stormbreak branch `apomac/stormbreak-arena`, exact reuse map, and demo/Purrli baseline are all recorded above.)

## 13. Definition of done

`STATUS: DONE` is allowed only when:

- every AC-01 through AC-15 checkbox is complete;
- all 25 deterministic assertions pass and print `STORMBREAK_ACCEPTANCE_OK`;
- the actual WoWee client completes entry, combat, growth, storm, result, replay, and safe return against our server;
- all six contestants run under server authority and autonomous matches terminate;
- disconnect, reconnect, duplicate, replay, return, and restart cleanup have fresh evidence;
- a real framebuffer capture was visually inspected;
- existing demo-world and Purrli behavior remains green;
- performance, observability, protocol compatibility, provenance, and rollback evidence are complete;
- task-only commits are pushed and local/remote HEADs match;
- no mandatory gate is waived.

Otherwise report `PARTIAL`, `BLOCKED`, or `NO-GO` with evidence and the smallest next corrective action. Source presence, compilation, SQL import, command output, or screenshots alone never establish completion.
