# Stormbreak Arena — WoWee-Native Analysis

> **C25 supersession note (2026-07-17):** this is the Phase-0 pre-implementation analysis, committed at release closure because `STORMBREAK_PROGRESS.md` cites it as the canonical analysis. Its "implementation not started" status, revalidation gates, unchecked acceptance list, and suggested file layout (`stormbreak_match/manager/player/ai/spells`) are **historical** — the branch shipped the slice through C24 as `stormbreak_phase_a.cpp` plus header-only pure models. Current truth lives in `STORMBREAK_PROGRESS.md` and `STORMBREAK_IMPLEMENTATION_NOTE.md`; the product decisions, scope boundaries, and NO-GO rules below remain in force.

**Status:** REVISED ANALYSIS — implementation not started _(historical; see the C25 note above)_  
**Target:** the WoWee work in this repository (`wow-game`)  
**Baseline:** `main` @ `4499dee`  
**Date:** 2026-07-14

## Decision

Build Stormbreak Arena **inside WoWee**, using the server-authoritative AzerothCore foundation, the custom WoWee client, the existing MorphDeck bridge module, the custom world/asset pipeline, and the demonstrated demo-zone runtime.

Discard every implementation assumption inherited from the earlier Godot/Jarvis document. That document remains useful only for the high-level product loop and numerical design hypotheses. Its scene paths, Godot scripts, smoke command, branch rules, HUD architecture, persistence model, navigation assumptions, and runtime proof requirements do not apply here.

## Existing WoWee foundation we can reuse

Verified repository capabilities:

- Custom WoWee client and local runtime exist.
- AzerothCore auth/world/database stack has previously served a player in-world.
- Custom `mod-morphdeck` server module exists.
- Purrli can spawn, be killed, and trigger an authoritative server-side grant.
- Custom WOM creature conversion and WCRT catalog pipelines exist.
- A populated demo zone with 57 doodads, 10 creatures, lighting, quests, and real Vulkan framebuffer proof exists.
- MorphDeck-specific state and commands already exist in the server module.
- Custom content SQL and generated distribution artifacts already have established locations.

This means Stormbreak is not a new-engine project. It is a new **WoWee game mode** built on proven world, client, server, module, content, and rendering paths.

## Product loop retained

1. Player enters Stormbreak Arena through an in-world portal/NPC or explicit queue surface.
2. Server creates or assigns an isolated arena match.
3. Three-second countdown.
4. One player plus five named AI contestants: Brin, Cinder, Luma, Moss, Vale.
5. Contestants fight creatures and each other, open caches, and collect match-only rewards.
6. Player gains temporary match levels and equips/ranks two of four abilities: Gale Arc, Ember Bloom, Dewguard, Rootsnare.
7. A visible storm boundary contracts in phases and damages contestants outside safety.
8. Server resolves placement, victory/defeat, statistics, replay, and safe return.
9. All temporary match state is destroyed or reset and never contaminates normal character progression.

## Architecture

### 1. Server module: authoritative match domain

Extend `modules/mod-morphdeck` with a narrow Stormbreak subsystem rather than modifying AzerothCore core behavior.

Responsibilities:

- Match creation, lifecycle, countdown, timer, phase transitions, and termination.
- Participant registry and exactly six contestant slots.
- Match-only health modifiers, shield, XP, level, ability slots/ranks, cooldowns, Stormglass, eliminations, placement, and statistics.
- Reward ownership and deterministic cache/reward rolls.
- Storm center/radius/timing/damage.
- AI contestant decisions and server-side movement/combat commands.
- Reconnect/logout/death cleanup and idempotent result settlement.
- Server validation of every action; client is presentation/input only.

Recommended module boundary:

```text
modules/mod-morphdeck/src/stormbreak/
  stormbreak_match.h/.cpp
  stormbreak_manager.h/.cpp
  stormbreak_player.h/.cpp
  stormbreak_ai.h/.cpp
  stormbreak_spells.h/.cpp
  stormbreak_scripts.cpp
```

Use `ObjectGuid`, `EventMap`/`TaskScheduler`, existing script hooks, native spell/aura execution, native creature AI where practical, and an instance/map script for lifecycle ownership. Do not hold long-lived raw object pointers.

### 2. Arena world and content

Create a dedicated original WoWee arena map/zone using the existing WOT/WOL/WOM/WCRT toolchain.

Content target:

- Six separated contestant spawn points.
- Five readable landmarks: Zephyr Ring, Ember Orchard, Dewfall Pools, Rootspire Rise, Outer Drift.
- At least 12 normal creatures, two elites, and five caches.
- Original MorphDeck/WoWee geometry, models, materials, names, VFX, and sounds only.
- Arena bounds and collision designed for the current WoWee client’s proven movement/rendering capabilities.

Do not assume Godot navigation, scene nodes, or automatic navmesh behavior. AI feasibility must be proven against WoWee’s actual movement/pathfinding APIs and custom map data.

### 3. Abilities

Implement the four abilities through native server spell/aura semantics wherever possible:

- **Gale Arc:** targeted/ranged damage plus modest knockback.
- **Ember Bloom:** area burst plus timed burn aura.
- **Dewguard:** temporary absorb shield.
- **Rootsnare:** area damage plus timed movement slow.

Ranks 1–3 remain match metadata owned by Stormbreak and map to validated server-side numeric variants. Avoid arbitrary runtime spell compilation for this mode; use four bounded predefined ability families.

### 4. AI contestants

The five rivals are server-owned scripted contestants, not simulated client sessions.

Required states:

- Seek rewards.
- Fight creature.
- Fight contestant.
- Escape storm.
- Recover.
- Eliminated.

Start with a deterministic decision loop at approximately 300–500 ms and native path/movement calls. AI should use the same validated Stormbreak actions and ability rules as the player, while retaining a server-only decision controller.

First feasibility spike: one bot navigates between two points, acquires a creature, casts one ability, reacts to storm danger, and reaches safety. Do not build five full bots before this passes.

### 5. Client/UI

The existing WoWee client requires a dedicated presentation path for:

- Countdown.
- HP/shield and temporary level/XP.
- Two ability slots, ranks, and cooldowns.
- Remaining contestants and eliminations.
- Storm timer/status/direction warning.
- Stormglass.
- Level-up and pickup feedback.
- Results: placement, eliminations, creatures defeated, rewards, survival time.
- Replay/return actions.

Use the narrowest protocol extension compatible with the current WoWee client. The server remains canonical. A chat/command/gossip prototype may validate semantics, but it is not final UX acceptance.

### 6. Persistence and isolation

Persistent state should store only durable mode history if approved later (for example best placement or cosmetics). The first vertical slice should keep combat progression, ability ranks, rewards, and Stormglass in memory per match.

Mandatory cleanup cases:

- Victory/defeat.
- Replay.
- Return.
- Logout/disconnect.
- Worldserver restart.
- Match abandonment.
- Duplicate result callback.

No temporary arena value may enter the normal MorphDeck collection/capture state or native character economy.

## What must be revalidated before full implementation

The previous assessment authorized only feasibility work because several WoWee extension surfaces were not proven. Stormbreak can proceed as a focused vertical-slice mission, but these are entrance gates:

1. **Instance/zone gate:** prove an isolated arena can be loaded and entered without harming the existing demo world.
2. **Protocol/UI gate:** prove one server-owned Stormbreak record renders in the custom client and survives reconnect/version mismatch safely.
3. **AI movement gate:** prove one scripted contestant can navigate custom world geometry reliably.
4. **Storm visualization gate:** prove the client can render a moving/constricting boundary plus inside/outside feedback.
5. **Spell gate:** prove one custom predefined ability executes server-authoritatively and renders correctly.
6. **Reset gate:** prove match-only state is removed on exit, replay, disconnect, and server restart.
7. **Runtime gate:** auth, DB, worldserver, and client must remain repeatable throughout development.

If any gate fails, stop and solve that substrate before scaling content or AI count.

## Phased plan

### Phase A — Focused feasibility slice

- Establish repeatable clean WoWee runtime.
- Add one empty arena zone and entry/return path.
- Spawn player plus one server-controlled bot.
- Render countdown and one server-owned HUD field.
- Implement one predefined ability.
- Implement a static then shrinking storm boundary.
- Verify disconnect/reset cleanup.
- Capture real client frames and logs.

**Exit:** a player enters the arena, sees one bot and storm boundary, casts one authoritative ability, exits safely, and leaves no temporary state.

### Phase B — Complete match skeleton

- Six contestant slots and five named bots.
- Match manager, countdown, eliminations, placement, victory/defeat.
- Replay and return.
- No-input autonomous match termination.

**Exit:** a complete placeholder match always resolves and resets.

### Phase C — PvE, caches, and progression

- 12 normal creatures, two elites, five caches.
- Match XP/levels, healing, Stormglass, deterministic rewards.
- Reward ownership and concurrency/idempotency tests.

**Exit:** player and bots can grow through PvE/rewards without persistent-state leakage.

### Phase D — Four abilities and ranked loadout

- Two slots.
- Four predefined ability families.
- Rank 1–3 upgrade/replacement behavior.
- Client cooldown/rank/effect feedback.

**Exit:** all abilities are server-validated, visually distinct, and usable by player and AI.

### Phase E — Arena quality pass

- Five landmarks and readable traversal.
- Storm phase polish and forced final resolution.
- Complete HUD/results/audio/VFX.
- Bot tuning, stuck recovery, readability, performance.

**Exit:** the mode is understandable, replayable, and visually coherent at the current WoWee quality bar.

### Phase F — Verification and ship

- Server/module build and lint.
- SQL idempotency and schema checks.
- Deterministic match-domain tests.
- Two-client observation where applicable.
- Disconnect/reconnect/restart/duplicate-result tests.
- Real framebuffer capture and manual lifecycle QA.
- Existing demo-world regression.
- Focused commits, evidence ledger, rollback instructions.

## Acceptance criteria

- [ ] Existing WoWee demo world and Purrli flow remain operational.
- [ ] Arena is entered and exited through a clear in-world/client flow.
- [ ] Exactly one player and five named AI contestants participate.
- [ ] Server owns all gameplay state and validates all actions.
- [ ] Match always reaches one victory or defeat result.
- [ ] At least 12 normal creatures, two elites, five caches, and six spawns exist.
- [ ] Four abilities function for player and AI at ranks 1–3.
- [ ] Storm phases visibly contract, damage outsiders, drive AI behavior, and force resolution.
- [ ] Results show placement, eliminations, creatures defeated, Stormglass, and survival time.
- [ ] Replay and return work without leaked state or duplicated rewards.
- [ ] Disconnect/reconnect/restart paths are deterministic and safe.
- [ ] Existing runtime and demo content regressions pass.
- [ ] Real client-rendered evidence shows arena, contestant, HUD, storm boundary, and landmark depth.
- [ ] No unapproved third-party assets, branding, names, or copied implementation enter the product.

## Key risks

1. **Client UI/protocol work is the largest unknown.** Server semantics alone are insufficient for a polished mode.
2. **Custom-map pathfinding may constrain bot sophistication.** Prove one bot first.
3. **Storm boundary rendering may need a new client primitive.** Spike it before content production.
4. **AzerothCore’s native death/character systems are not a direct fit for match-only contestant elimination.** Isolate match state and avoid corrupting normal character state.
5. **Current working tree has two unrelated untracked palette tools.** Preserve them and never include them in Stormbreak commits without explicit ownership review.
6. **The WoWee baseline is proven as a demo, not yet as a production-ready platform.** Every phase needs fresh runtime evidence.

## Definition of done

Stormbreak Arena is done only when the full lifecycle runs in the actual WoWee client against our server, all six contestants behave under server authority, the storm forces resolution, replay/return/reset are safe, real rendered evidence is inspected, existing demo functionality remains green, and the evidence ledger proves every mandatory criterion. Source presence, server compilation, SQL import, commands, or screenshots alone are not completion.

## Immediate next step

Run Phase A only: inspect current client protocol/UI extension points, map/instance loading, module hooks, and movement APIs; then produce a small implementation plan naming exact files and verification commands before changing runtime code.
