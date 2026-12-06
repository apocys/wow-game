# mod-morphdeck

AzerothCore 3.3.5a module that brings the MorphDeck creature-bond loop to a stock-client WotLK realm.
Production-readiness roadmap and specs: [`docs/prod-readiness/ROADMAP.md`](../../docs/prod-readiness/ROADMAP.md).
Operations: [`docs/prod-readiness/RUNBOOK.md`](../../docs/prod-readiness/RUNBOOK.md).

## What players get

Everything works with an unmodified 3.3.5a (12340) client: no patch, addon or custom client.

| Step | Where | How |
|---|---|---|
| **First Thorn** quest | Warden Bramblewick (Northshire Abbey / Valley of Trials) | Kill a Thornback (neutral boar), loot Bramble Plate, turn in for **Leaf Charm** (trinket: Stamina, Attack Power, Spell Power). |
| Bond **Purrli** | Purrli cats around both start areas | A Purrli that dies while tapped by you or your group (whoever lands the final hit: you, your pet, a group member, even an NPC) adds card 1/12 and the Wind Curl fragment to the tapper and to tapped group members within range. |
| **Wind Curl** | Item given on bond | Use for a speed burst (stock spell 50216 "Zephyr", +50 % run speed for 10 s; no other item uses 50216, so it never shares a cooldown with Swiftness Potion. Stock creatures trigger 50216 via spell 50215; those casts never cost energy because only a cast from item 900203 is charged). Costs 35 energy (max 100, +20 per minute, also offline), spent only when the cast succeeds. 30 s cooldown. |
| Deck | Warden gossip "Show me my Morphdeck." or `.morphdeck deck` | 12 slots; undiscovered cards show as `???`. Lost the item? The Warden re-issues it. |

## Commands

| Command | Who | Notes |
|---|---|---|
| `.morphdeck` / `.morphdeck status [name]` | Player | A name is honoured only for GMs and the console. |
| `.morphdeck deck` | Player | In-game only. |
| `.morphdeck grant <card> [name]` | Gamemaster (`command.security` 2) | Online or offline; console requires a name. Only `purrli` is grantable today. |
| `.morphdeck reset [name]` | Administrator (`command.security` 3) | Clears cards, fragments, energy; removes the Wind Curl from bags. Use `.quest remove 900301` to reset the quest. |

Access is by account security level from the world `command` table, which the core enforces over the compiled
level: `morphdeck`/`status`/`deck` 0, `grant` 2, `reset` 3 (change the row, then `.reload command`). Naming another
character in `status` additionally needs GM level 2 or the console. Details: RUNBOOK §8.

Every grant and reset that reaches the database (granted, already owned, confirmed, reset, or not confirmed) is
logged under `module.morphdeck` with the invoker and target; a "still loading" reply changes nothing and is not logged. Command DB work (grant, reset, the
offline `status` read) runs on the character database's single async queue, like every other module write, so it
is ordered after earlier writes for that character (FIFO with the default `CharacterDatabase.WorkerThreads = 1`;
the module warns at startup if it is higher). A command replies once its commit or read has completed; a failure is
reported to the invoker and logged.

## Configuration

`conf/morphdeck.conf.dist` documents every key and its environment-variable name:
`MorphDeck.Enable`, `MorphDeck.LoginMessage`, `MorphDeck.GroupBondRange`, `MorphDeck.WindCurl.MaxEnergy`,
`MorphDeck.WindCurl.EnergyCost`, `MorphDeck.WindCurl.RegenPerMinute`, `MorphDeck.WindCurl.AnnounceUse`.

## Code layout

| File | Responsibility |
|---|---|
| `src/morphdeck_defs.h` | Every ID and the 12-card registry (pure). |
| `src/morphdeck_energy.h` | Energy regen/spend math (pure, unit-tested). |
| `src/morphdeck_text.h` / `morphdeck_chat.h` / `morphdeck_text.cpp` | Text IDs, English defaults, crash-safe `module_string` lookup. |
| `src/morphdeck_config.*` | Config cache. |
| `src/morphdeck_db.*` | **All** SQL. Integer-only parameters; everything (commands included) on the async character-DB queue, no sync queries or direct commits. |
| `src/morphdeck_mgr.*` | Per-player state (`Player::CustomData`), bond/grant/reset, energy, item. |
| `src/morphdeck_player.cpp` | Login, bond on creature death (`UnitScript::OnUnitDeath`, credit by tap: loot recipient + recipient group in range, read after the core's kill rewards, so it matches who gets the loot; if the tapper has left the map the core may hand the kill to the killer's group, and the bond follows), delete, item-use gate and spend hooks. |
| `src/morphdeck_commands.cpp` | `.morphdeck` commands. |
| `src/morphdeck_warden.cpp` | Warden gossip (deck page, item re-issue). |
| `tests/` | GoogleTest suites, linked into the core `unit_tests` target via `mod-morphdeck.cmake`. |
| `tools/lint.sh`, `tools/check_ids.py` | Module lint (runs the upstream linters on a mirror) and ID registry check. |

## SQL — the one rule

SQL under `data/sql/db-world` and `data/sql/db-characters` is applied automatically by the db-import step.
The updater records each file by name and content hash and **re-applies a file whose content changed**.

**Never edit, reformat, rename or delete a SQL file that has been applied anywhere.** Fix forward with a new
file named `YYYY_MM_DD_NN_morphdeck_<topic>.sql`. Example of what goes wrong otherwise: touching
`2026_07_10_01_morphdeck_purrli_world.sql` would re-run it and reset Purrli to level 1 with a single spawn.

ID allocations are in `docs/prod-readiness/SPEC-00-conventions-and-ids.md` §2; `tools/check_ids.py` enforces them.

## Checks

```bash
bash modules/mod-morphdeck/tools/lint.sh          # from the repo root
# with a build configured -DBUILD_TESTING=ON:
./build/src/test/unit_tests --gtest_filter='Morphdeck*'
```
