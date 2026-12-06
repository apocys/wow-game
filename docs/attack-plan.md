> ID allocations and schema in this document are superseded by docs/prod-readiness/SPEC-00-conventions-and-ids.md.

# Attack Plan — Port MorphDeck Logic into AzerothCore


## Scope correction — parallel track

This plan assumes `https://github.com/apocys/morphdeck` is the canonical and most advanced MorphDeck implementation. `apocys/wow-game` is the AzerothCore adaptation track among three parallel game projects to compare. The goal is comparative adaptation, not replacement of the original MorphDeck codebase.

## Executive recommendation

Build a standalone AzerothCore module `mod-morphdeck` that recreates MorphDeck's progression logic inside WotLK's server-supported systems:

- kill/quest/gossip-triggered absorption,
- character-persistent deck/cards/fragments,
- spell/aura unlocks for abilities,
- item/quest/forge rewards,
- optional addon UI later.

Do **not** start by forking AzerothCore core or editing client MPQ/DBC assets. Prove the gameplay loop server-side first.

Confidence: 🟢 for module-first feasibility; 🟡 for exact feel parity because Godot action-combat/camera/VFX cannot be duplicated server-only in WotLK.

## Phase 0 — Baseline and ID safety

1. Clone/pin AzerothCore upstream.
2. Generate a local ID registry for custom creatures/spells/items/quests.
3. Use `modules/create_module.sh` or skeleton-module to create `mod-morphdeck`.
4. Add migration SQL under module `sql/world` and `sql/characters`.

Acceptance:

- AzerothCore config sees module.
- CMake configure includes module.
- SQL migration applies on a local dev DB.

## Phase 1 — First playable server loop

Implement:

1. `MorphdeckPlayerScript`
   - On login: ensure per-character MorphDeck row.
   - On creature kill: if killed creature maps to a MorphDeck card, award it once.
   - Award fragments and teach spell/aura.
   - Broadcast clear feedback to player.

2. World data:
   - Purrli placeholder creature.
   - Wind Curl spell placeholder.
   - First deck table rows.

3. GM/dev command:
   - `.morphdeck status`
   - `.morphdeck grant purrli`
   - `.morphdeck reset`

Acceptance:

- Kill Purrli placeholder → card row inserted.
- Player receives Wind Curl spell/aura.
- `.morphdeck status` shows `Deck 1/12`.
- Re-killing Purrli does not duplicate the card.

## Phase 2 — First Thorn quest loop

Implement:

1. Warden Bramblewick NPC gossip/quest.
2. Thornback hostile creature.
3. Bramble Plate loot.
4. Leaf Charm forge reward.
5. Server feedback for quest states.

Acceptance:

- Talk to Warden → quest starts.
- Kill Thornback → loot Bramble Plate.
- Return to Warden → Bramble Plate consumed, Leaf Charm granted/equipped or added.
- Leaf Charm modifies combat through a safe aura/stat effect.

## Phase 3 — Ability/resource depth

Implement Wind Curl as an actual ability loop:

- stored energy in `character_morphdeck_state`,
- recharge timer via `OnPlayerUpdate` or aura periodic tick,
- cast gate/cost via SpellScript or PlayerScript cast hook,
- fallback feedback if insufficient energy.

Acceptance:

- Wind Curl spends resource.
- Energy regenerates.
- Cast fails cleanly below cost.
- Player can inspect state.

## Phase 4 — Deck UI and collection experience

First server-only, then optional addon:

1. NPC gossip deck panel: shows owned cards/fragments.
2. Achievements/criteria or custom commands for debug.
3. Optional WoW addon for visual Morphdeck card grid.

Acceptance:

- Player can inspect cards without DB access.
- Owned/unowned first 12 creatures are legible.

## Phase 5 — Expand first biome into Azeroth

Map the first 12 MorphDeck creatures into existing Azeroth zones/creature families.

Candidate mapping:

| MorphDeck | WoW expression | Unlock |
|---|---|---|
| Purrli | small cat/wind critter | Wind Curl |
| Faylix | fox/wolf fire-leaf variant | Ember Leaf |
| Bunbelle | rabbit/hopper | Spring Hop |
| Hootor | owl/moonkin-like caster | Moon Pulse |
| Dewfawn | deer/stag | Dew Mend |
| Pandyre | bear/panda-like placeholder | Leaf Guard |
| Lumoth | moth/light sprite | Glow Dust |
| Batlume | bat | Echo Sense |
| Goattop | goat/mountain beast | Cliff Step |
| Cheetiki | cat/saber fast elite | Cinder Dash/speed |
| Beezu | wasp/swarm | Pollen Spark |
| Hummiby | rare flying critter | Nectar Dash |

## Implementation order

Recommended first 5 tickets:

1. `T1` Create `mod-morphdeck` skeleton + CMake + empty script loader.
2. `T2` Add character tables + world mapping table migrations.
3. `T3` Implement Purrli absorption on creature kill.
4. `T4` Implement Wind Curl placeholder spell/aura + resource state.
5. `T5` Implement Warden/Thornback/Bramble Plate/Leaf Charm quest loop.

## Biggest risks

1. **Client feel mismatch** — WotLK combat is tab-target/server-authoritative. Mitigation: design for WoW-native RPG depth, not Godot action exactness.
2. **Custom visuals/models** — client asset patches slow everything down. Mitigation: first use existing creature models/spells.
3. **ID collisions** — world DB is massive. Mitigation: registry + SQL collision checks.
4. **Persistence bugs** — card duplication/state loss. Mitigation: unique DB keys + `.morphdeck status/reset` commands + scripted smoke tests.
5. **Scope creep into full MMO mod** — start with one loop, one zone, one card, one ability.

## Definition of done for first playable milestone

A local AzerothCore server where a fresh character can:

1. talk to Warden,
2. kill/absorb Purrli and see `Deck 1/12`,
3. unlock/cast Wind Curl,
4. accept First Thorn,
5. kill Thornback,
6. loot Bramble Plate,
7. return to Warden,
8. receive Leaf Charm,
9. inspect Morphdeck state from command or gossip UI.
