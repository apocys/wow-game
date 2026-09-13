# mod-morphdeck

AzerothCore module for the MorphDeck comparison track. Since 2026-07 it also hosts the **Stormbreak Arena** vertical slice (see below).

## Current milestone

M2 foundation: module compiles/loads, creates per-character state, and can grant/test Purrli -> Deck 1/12 -> Wind Curl placeholder.

## Stormbreak Arena

`src/stormbreak/` contains the server-authoritative Stormbreak Arena slice: `stormbreak_phase_a.cpp` (match lifecycle, summons, commands, `SBREC v=1` record emission, cleanup) plus eleven header-only pure models (protocol, ability, loadout, progression, ledger, reward, resolution, storm, warden, attribution, reconnect) pinned by the gtest suites in `tests/`. Player surface: `.stormbreak enter|leave|status|ability <slot>|cache|replay` (+ dev `grant|xp|wound|perf`). World-DB content is limited to summon-only creature templates 900100–900110 under `data/sql/updates/pending_db_world/`; match state is memory-only and never touches MorphDeck/character persistence. Full documentation: `docs/morphdeck-wowee/STORMBREAK_IMPLEMENTATION_NOTE.md` and `docs/morphdeck-wowee/STORMBREAK_PROGRESS.md`.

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

## Realm config requirement

`worldserver.conf`: `ValidateSkillLearnedBySpells = 0`. Motes have no class; the forge
grants cross-class stock spells and the core validator would delete them at login.
See `conf/morphdeck.conf.dist` for the rationale.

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
