# mod-morphdeck — AzerothCore Module Skeleton Spec

This folder is the intended module lane. It is not yet a compiled module; it documents the target layout before running AzerothCore's `modules/create_module.sh` / skeleton workflow.

## Target layout

```text
modules/mod-morphdeck/
  CMakeLists.txt
  src/
    mod_morphdeck.cpp
    MorphdeckStateStore.h/.cpp
    MorphdeckPlayerScript.cpp
    npc_morphdeck_warden.cpp
    spell_morphdeck_wind_curl.cpp
    cs_morphdeck.cpp
  sql/
    world/
      2026_07_10_00_morphdeck_world.sql
    characters/
      2026_07_10_00_morphdeck_characters.sql
```

## First C++ scripts

- `MorphdeckPlayerScript`
  - `OnPlayerLogin`
  - `OnPlayerCreatureKill`
  - `OnPlayerSpellCast`
  - `OnPlayerUpdate`
- `npc_morphdeck_warden`
  - gossip status panel,
  - forge Leaf Charm,
  - quest flow hooks.
- `spell_morphdeck_wind_curl`
  - validate/cost/feedback for Wind Curl.
- `morphdeck_commandscript`
  - `.morphdeck status`
  - `.morphdeck grant <card>`
  - `.morphdeck reset`

## First smoke test

Manual dev-server smoke:

```text
1. Login fresh character.
2. `.morphdeck status` -> Deck 0/12.
3. Spawn/kill Purrli placeholder.
4. `.morphdeck status` -> Deck 1/12, Wind Curl unlocked.
5. Cast Wind Curl -> resource decreases.
6. Wait -> resource regenerates.
7. Kill Purrli again -> no duplicate card.
```
