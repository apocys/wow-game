# MorphDeck Visual Style + AzerothCore Reuse Plan

## Visual target from Kira/YI references

The mobs should read like cute collectible card creatures, not generic WoW beasts.

Core style:

- chibi proportions;
- big expressive eyes;
- soft/pastel fantasy palette;
- elemental iconography and swirls;
- small mascot silhouettes;
- creature cards with clear name + animal base + element/role;
- adorable first read, tactical role second read.

Reference creatures provided:

- Purrli — cat, wind curl, blue motif.
- Faylix — fox, ember/leaf, orange fire motif.
- Bunbelle — rabbit, bloom/pink jump motif.
- Hootor — owl, moon/control motif.
- Terrapin — turtle, earth/leaf shield motif.
- Aqualotl — axolotl, water motif.
- Dewfawn — deer, forest dew/healing motif.
- Pandyre — red panda, cozy leaf/guard motif.
- Oteri — otter, water/play motif.
- Lilypad — frog, pond/leaf motif.
- Lumoth — moth, soft light/reveal motif.
- Pengi — penguin, ice/water motif.
- Aethermote — legendary origin creature, floating blue luminous mote with wings/halo/orbs, wind/light/water/moon symbols.
- Drakumo, Unibelle, Grifflet, Kitsura, Merlumi, Pegawing, Sphinxii — higher-fantasy/rare creature card direction.

## Reuse-first implementation principle

For the first AzerothCore track, we do not start with custom model production. We approximate the style through existing WoW/AzerothCore content first:

1. Existing creature display IDs.
2. Creature scale tuning.
3. Friendly/neutral faction and non-threatening behavior for bondable mobs.
4. Spell visuals/auras for elemental identity.
5. Custom names/titles/gossip/cards.
6. Loot/items/fragments as collectible identity.
7. Optional companion/pet presentation.

Only after the server-side loop works do we evaluate custom client patches/models/textures.

## Candidate reuse mapping

| MorphDeck creature | Desired look | AzerothCore/WoW reuse strategy first |
|---|---|---|
| Purrli | cute cat, wind swirl, blue charm | cat/saber/worg-family small display, scaled down, blue wind aura, companion behavior |
| Faylix | fox, ember leaf | fox/wolf model if available in client data; otherwise small wolf/coyote with fire/orange aura |
| Bunbelle | rabbit, pastel bloom | rabbit/critter display with pink/flower spell effect; non-hostile chase/bond condition |
| Hootor | owl, moon wisdom | owl/bird model with moon/arcane visual; ranged interrupt tutorial |
| Terrapin | turtle, moss shell | turtle display with green/stone aura; shield-break lesson |
| Aqualotl | axolotl/water cute | murloc/frog/fish-like placeholder + water aura until custom asset available |
| Dewfawn | deer, forest dew | deer/stag display, green healing particles, support behavior |
| Pandyre | red panda cozy guard | bear/panda-like approximation if display exists; otherwise small bear with leaf aura |
| Oteri | otter water play | seal/otter-like if available; otherwise small aquatic mammal model + water orb visual |
| Lilypad | frog leaf pond | frog/toad display + leaf/water aura |
| Lumoth | moth light reveal | moth/butterfly/insect display + light reveal pulse |
| Pengi | penguin ice/water | penguin/critter if available; otherwise small bird + frost aura |
| Aethermote | luminous origin mote | wisp/light orb/elemental display + halo/orbiting spell visuals; likely easiest to approximate with existing ethereal/wisp assets |

## AzerothCore systems to reuse

### Data/content

- `creature_template` / `creature` for mobs and spawns.
- `creature_template_model` / display IDs where available.
- `item_template` for cards/fragments/charms.
- loot tables for Bramble Plate/fragments.
- quest tables for First Thorn.
- gossip menus for Warden/deck view.
- spell tables and existing spell IDs where safe.

### Logic

- SmartAI for simple creature behavior before writing C++.
- PlayerScript hooks for absorption and state persistence.
- CreatureScript only for bespoke encounters like Thornback if SmartAI is insufficient.
- SpellScript/AuraScript only for custom power logic like Wind Curl energy gate.

### Presentation

- Broadcast text / area trigger text for feedback.
- Existing spell visuals for elemental identity.
- Scaling and faction tuning to make creatures feel mascot-like.
- NPC gossip/card text as initial deck UI.

## Rule of thumb

If AzerothCore/WoW already has a system that can express 70% of the mechanic, use it first. Custom code/assets only when the reused system fails the MorphDeck identity test.
