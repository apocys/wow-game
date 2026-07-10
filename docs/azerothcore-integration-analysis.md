# AzerothCore Integration Analysis

Source inspected: `/home/apocyz_runner/azerothcore-wotlk`, commit `edb3730`.

Upstream: `https://github.com/azerothcore/azerothcore-wotlk`.

## Size / structure

AzerothCore cloc excluding deps/build/bin:

- ~6.86M code lines total
- SQL dominates because world/auth/character data is huge (~6.25M SQL code lines)
- C++ server code: ~488k lines
- C/C++ headers: ~96k lines

Important directories:

- `modules/` — intended place for custom modules.
- `modules/create_module.sh` and `modules/how_to_make_a_module.md` — upstream-supported module workflow.
- `src/server/game/Scripting/ScriptDefines/PlayerScript.h` — player lifecycle/gameplay hooks.
- `src/server/game/Scripting/ScriptDefines/CreatureScript.h` — creature/gossip/quest hooks.
- `src/server/scripts/` — examples of CreatureScript, SpellScript, CommandScript, quest scripts.
- `data/sql/` — world/characters/auth database update patterns.

## Useful AzerothCore hooks for MorphDeck

Confirmed in `PlayerScript` / `ScriptMgr` sources:

- `OnPlayerCreatureKill(Player* killer, Creature* killed)`
- `OnPlayerKilledByCreature(Creature* killer, Player* killed)`
- `OnPlayerSpellCast(Player* player, Spell* spell, bool skipCheck)`
- `OnPlayerLearnSpell(Player* player, uint32 spellID)`
- `OnPlayerLogin(Player* player)`
- `OnPlayerSave(Player* player)`
- `OnPlayerQuestAccept(Player* player, Quest const* quest)`
- `OnPlayerCompleteQuest(Player* player, Quest const* quest)`
- `OnPlayerQuestRewardItem(...)`
- `OnPlayerLootItem(...)`
- `OnPlayerUpdate(...)`
- `OnPlayerBeforeUpdateAttackPowerAndDamage(...)`
- `OnPlayerAfterUpdateMaxHealth(...)`
- `OnPlayerBeforeStoreOrEquipNewItem(...)`

Confirmed creature/quest hooks:

- `CreatureScript::OnQuestReward(Player*, Creature*, Quest const*, uint32)`
- `GameObjectScript::OnQuestReward(...)`
- `CreatureScript` AI classes for custom NPC/creature behavior.
- `SpellScript` / `AuraScript` for custom ability behavior.

## Recommended architecture

Build `modules/mod-morphdeck` as a standalone AzerothCore module.

### Module components

1. **C++ server logic**
   - `MorphdeckPlayerScript`
     - detects eligible creature kills,
     - awards cards/fragments,
     - restores state on login,
     - updates resource/auras.
   - `npc_morphdeck_warden`
     - gossip/quest flow for First Thorn equivalent,
     - forge Leaf Charm from Bramble Plate.
   - `spell_morphdeck_wind_curl`
     - custom cooldown/energy behavior or a wrapper around existing spell effects.
   - optional `CreatureScript` for Thornback-like mobs.

2. **Character DB persistence**
   - `character_morphdeck_cards`
   - `character_morphdeck_fragments`
   - `character_morphdeck_state`

3. **World DB content**
   - custom creature templates for Purrli/Thornback analogues or mapped existing creatures,
   - custom items: Bramble Plate, Leaf Charm,
   - custom spells: Wind Curl, Moon Hop Preview,
   - quest/gossip text,
   - NPC spawns in a test zone.

4. **Optional UI addon**
   - client addon reads server messages or item/spell state to render deck grid.
   - Not required for first vertical slice.

## Why module-first, not core fork

AzerothCore explicitly supports custom modules. The `modules/how_to_make_a_module.md` file points to the module workflow and skeleton module. MorphDeck logic is gameplay/content extension, not a core engine requirement. Core patches should be delayed unless module hooks prove insufficient.

## AzerothCore improvements spotted while analyzing

Potential improvements useful for this project and possibly upstream-friendly:

1. **Better module starter documentation in-repo**
   - `modules/how_to_make_a_module.md` is short and points away to wiki/skeleton.
   - Add a local example showing PlayerScript + SQL update + CMake layout.

2. **Script hook discoverability**
   - PlayerScript has many hooks but discovery requires grepping headers.
   - Generate a hook index markdown from `PlayerScript.h`, `CreatureScript.h`, `AllSpellScript.h`.

3. **Module test harness examples**
   - `src/test` exists, but module authors need a minimal testable module example.
   - For MorphDeck, a small scripted test command could assert DB rows and spell unlocks.

4. **Data update validation**
   - Since SQL is huge, module migrations should include a linter/check script for entry ID collisions.

## Constraints / hard truths

- AzerothCore can implement the RPG system; it cannot magically turn WotLK into a Godot action game without client-side work.
- The first version should use existing WoW combat events and spell systems.
- Custom creature models/animations require client asset patching; defer.
- Movement abilities in WotLK are constrained by server/client movement validation. Use safe aura/spell effects first.
