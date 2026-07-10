# Design: MorphDeck on AzerothCore

## Problem

Kira/YI wants `apocys/wow-game` to become the AzerothCore/WotLK-based game track among three parallel MorphDeck game experiments. The canonical/current game source remains `apocys/morphdeck`; this track should port the story, creature-bonding loop, deck/fragments, abilities, and visual creature identity into AzerothCore without reinventing systems that AzerothCore/WoW already provides.

## Chosen Approach

Use AzerothCore as the repo base and implement MorphDeck as a module/content layer:

- keep the AzerothCore server tree intact;
- add MorphDeck docs under `docs/morphdeck/` and planning under `docs/plans/`;
- implement gameplay in `modules/mod-morphdeck/`;
- reuse existing AzerothCore/WoW systems first: creature templates, existing models/display IDs, spell visuals, auras, quest/gossip/loot/item systems, SmartAI where sufficient, C++ scripts only where needed;
- only create custom client assets once the server-side loop proves fun.

## Architecture

### Repo layout

```text
apocys/wow-game/
  apps/ conf/ data/ deps/ src/ ...  # AzerothCore base
  modules/mod-morphdeck/            # MorphDeck gameplay module
  docs/morphdeck/                   # adaptation docs and references
  docs/plans/                       # approved design/plans
  design/                           # data model and design notes
```

### Gameplay module

`mod-morphdeck` owns:

- character persistence tables;
- MorphDeck state store;
- player hooks for login/save/kill/spell cast;
- NPC scripts for Warden Bramblewick and forge/gossip;
- spell/aura scripts for powers like Wind Curl;
- optional commands for dev/test: `.morphdeck status/reset/grant`.

### Content layer

Use world SQL for:

- creature mappings;
- first-zone spawns;
- quest text;
- item templates;
- spell mappings;
- gossip menus.

## Key Decisions

### 1. MorphDeck source of truth

`https://github.com/apocys/morphdeck` is the canonical design/gameplay source. `wow-game` is the AzerothCore adaptation track, not a replacement.

### 2. First vertical slice

Port the current strongest MorphDeck loop first:

1. Mote / player enters the MorphDeck track.
2. Warden Bramblewick introduces the world and First Thorn.
3. Thornback combat encounter.
4. Bramble Plate loot.
5. Leaf Charm forge/reward.
6. Purrli bond/absorption.
7. Wind Curl unlock with cost/regen.
8. Deck/roster state visible to player.
9. Teaser toward Glimmerhare / Moon Hop.

### 3. Visual direction

The creature style must stay cute/chibi/card-creature, matching Kira/YI's references:

- soft pastel fantasy, bright eyes, readable silhouettes;
- small companion/mascot proportions;
- elemental motif per creature: wind, ember, bloom, moon, leaf, water, light;
- card/roster identity matters as much as combat role;
- Aethermote is the origin/mote archetype: luminous floating blue creature, wing/halo/orb motifs, sky ecosystem fantasy.

AzerothCore implementation should initially approximate this by reusing existing models/display IDs and spell visuals. Custom models/textures are phase 2+ only.

### 4. Reuse-first rule

Do not reinvent systems AzerothCore already provides:

- quests → AzerothCore quest tables/scripts;
- items/rewards → `item_template`, loot tables, auras;
- abilities → spells/auras/cooldowns where possible;
- creature AI → SmartAI first, C++ CreatureScript when needed;
- NPC dialogue → gossip menus;
- progression → character DB + existing player hooks;
- visuals → existing display IDs, scale, names, spell visual kits.

### 5. Comparison-ready milestones

Each milestone must be playable and comparable against the other two game tracks:

- M0: AzerothCore repo base builds/configures.
- M1: module loads and dev commands work.
- M2: Purrli absorption grants Deck 1/12 + Wind Curl.
- M3: First Thorn/Thornback/Bramble Plate/Leaf Charm full loop.
- M4: first 12 creature roster mapped with reused models/visuals.
- M5: custom visual asset spike only if M1-M4 prove worth it.

## Open Questions

1. Which WoW zone should host the first MorphDeck test island/area?
   - Recommendation: start with a GM/dev spawn area or safe low-level zone before designing custom map/client assets.
2. Should the player remain visually a normal WoW character, or should we represent Mote through a pet/companion/aura first?
   - Recommendation: pet/companion/aura first; custom player form later.
3. Which of the three parallel game tracks is the third project?
   - Not needed to start this track, but useful for comparison criteria later.
