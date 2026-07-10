# MorphDeck Source Analysis

Source inspected: `/home/apocyz_runner/morphdeck` and Godot project `/home/apocyz_runner/morphdeck/godot/morphdeck-godot`.

Repository remote: `git@github.com:apocys/morphdeck.git`.

## Size of current Godot slice

`godot/morphdeck-godot` cloc:

- 22 GDScript files
- 8,909 GDScript code lines
- 1 Godot scene
- 9,178 total code/scene lines

## Core gameplay loop

Current MorphDeck is a single-player Godot vertical slice around a creature-collector RPG loop:

1. Spawn as **Mote**.
2. Talk to **Warden Bramblewick**.
3. Accept **First Thorn** quest.
4. Fight **Thornback** with telegraphed contact attacks, HP, aggro, leash, dodge windows, hit pause, damage numbers, victory feedback.
5. Loot **Bramble Plate**.
6. Return to Warden to forge **Leaf Charm**.
7. Bond/absorb **Purrli** to unlock **Wind Curl**.
8. Grow collection/deck/roster and unlock traversal/combat verbs.
9. Reach far shrine / Wind Bridge teaser toward next creature (**Glimmerhare**).

## Godot files that define the loop

- `scripts/morphdeck_state.gd`
  - single source of truth for quest status, deck, fragments, inventory, gear, roster, XP, PV, Wind Curl energy, strike power, signals.
- `scripts/player/mote_player.gd`
  - third-person movement, attack signal, Wind Curl dash, Moon Hop traversal preview.
- `scripts/thornback_encounter.gd`
  - enemy HP/aggro/chase/leash/telegraph/damage/defeat/loot hooks.
- `scripts/creature_bond.gd`
  - Purrli bond trigger, card/deck addition, companion follow, Wind Curl unlock.
- `scripts/warden_npc.gd`
  - First Thorn quest offer, turn-in, Leaf Charm forge, recovery/rally affordance.
- `scripts/loot_drop.gd`
  - physical world loot reveal + pickup.
- `scripts/hud.gd`, `scripts/inventory_screen.gd`
  - deck/quest/PV/energy/hotbar/inventory feedback.
- `scripts/roster_trophy_shrine.gd`
  - physical collection trophy feedback.
- `scripts/quest_beacon.gd`, `scripts/sky_nursery_visuals.gd`
  - wayfinding, completion affordances, next-island teaser.
- `scripts/runtime_smoke.gd`
  - headless proof that the vertical slice works.

## Mechanics to preserve when porting

### Must preserve

- Absorption/bond is not generic capture. It is **resonance/absorb after condition**.
- Absorption grants:
  - a deck card / roster entry,
  - fragments,
  - one or more ability unlocks,
  - visible/audio/text payoff,
  - progression state persisted per player.
- Creatures matter individually: Purrli unlocks Wind Curl; Glimmerhare unlocks Moon Hop; Thornback yields Bramble Plate/Leaf Charm.
- Quest loop is concrete: NPC → combat → loot → forge → reward.
- Ability resources matter: Wind Curl has energy cost/regen, not free spam.
- The collection is legible: deck progress, inventory, roster, trophy/shrine equivalent.

### Can adapt for WoW constraints

Godot-only features like procedural meshes, custom camera, hit-pause, and bespoke VFX should not be ported literally. AzerothCore should express them through:

- spells/auras,
- items,
- NPC gossip,
- quest text,
- creature AI scripts,
- server-side saved variables,
- optional client addon UI.

## First creature mapping to AzerothCore

From MorphDeck's first-biome design:

| MorphDeck | WoW/AzerothCore expression |
|---|---|
| Purrli / Wind Curl | low-level critter/beast, kill/soothe condition grants Wind Curl spell/aura/card |
| Thornback / Bramble Plate | hostile beast encounter, loot item, quest objective, forge reward |
| Leaf Charm | custom item/equipped aura: small damage mitigation + strike edge |
| Glimmerhare / Moon Hop | later non-combat trust route, movement/traversal aura or jump/speed cooldown |
| Roster Trophy Shrine | NPC gossip panel / achievement criteria / optional addon deck panel |

## Risk notes

- AzerothCore is server-side. A WotLK client cannot be transformed into Godot-level action combat without deep client modding. Start with server-supported RPG mechanics.
- Avoid adding client asset/DBC patches until server-side fun is proven.
- Use original MorphDeck names and mechanics, but fit them into Azeroth's existing zones and creatures carefully.
