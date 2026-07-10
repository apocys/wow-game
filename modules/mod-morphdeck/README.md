# mod-morphdeck

AzerothCore module for the MorphDeck comparison track.

## Current milestone

M2 foundation: module compiles/loads, creates per-character state, and can grant/test Purrli -> Deck 1/12 -> Wind Curl placeholder.

Included now:

- player login hook: confirms MorphDeck module loaded;
- `.morphdeck status` command with character deck summary;
- `.morphdeck grant purrli` in-game command;
- login-time character state creation;
- Purrli kill hook for creature entry `900001`;
- Wind Curl placeholder spell learn using an existing harmless spell ID;
- config file: `conf/morphdeck.conf.dist`;
- character DB tables for deck/card/fragment persistence.

Next milestone:

- add world SQL for Purrli creature_template/spawn using reused WoW display IDs;
- replace Wind Curl placeholder with a custom spell/aura/resource gate;
- add Warden Bramblewick and First Thorn quest loop.

## Commands

In-game or worldserver console:

```text
.morphdeck status
.morphdeck grant purrli
```

Expected response:

```text
MorphDeck: Deck 1/12, fragments 1, Wind Curl energy 100, Purrli owned.
```

## M3 world content

M3 world SQL adds Purrli entry `900001` and a Northshire test spawn using reused WoW cat display IDs. See `docs/morphdeck/milestone-m3-purrli-world-content.md`.
