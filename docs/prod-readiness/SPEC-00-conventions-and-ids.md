# SPEC-00 — Conventions, ID registry and shared mechanisms

Binding for M0–M3. Where this file and a milestone spec disagree, this file wins. `CLAUDE.md` wins over both.

Markers used in all specs:

- `VERIFIED` — checked against this repo while writing the spec (path given).
- `VERIFY` — the implementer must confirm against the code before relying on it (a name or signature that was
  not checked, or that may differ).
- `VERIFY-CLIENT` — client DBC data; cannot be confirmed from the repo; confirmed by the HUMAN playtest (H1).

## 1. Agent rules that shape the work

From `CLAUDE.md`, restated because they change what "done" means:

- No git command that changes state. New files under `modules/mod-morphdeck/` are created on disk only; the
  orchestrator commits. Because `/modules/*` is gitignored (VERIFIED `.gitignore`), M0 adds the un-ignore lines
  in §7 so those files show up in `git status`.
- No configure/build unless explicitly asked. Each spec's test plan separates **static checks** (always run) from
  **build checks** (run only if the orchestrator has authorised a build; otherwise report them as *not run*,
  never as passed).
- Never edit `data/sql/base/`, `data/sql/archive/`, `data/sql/updates/db_*/`. This push adds **no** files under
  `data/sql/updates/pending_db_*` either: all MorphDeck SQL is module SQL (§3).

## 2. ID registry (authoritative)

All ranges were checked free in `data/sql/base/db_world/*.sql` and `data/sql/updates/**` on 2026-12-06
(VERIFIED: `creature_template` max 3460603 with nothing in 900000–999999; `item_template` max 56806;
`quest_template` max 26034; `gossip_menu` max 90001; `npc_text` has 921061 but nothing in 900000–900999;
`creature.guid` has nothing in 9000000–9099999; no `9000xx` literal in `data/sql/updates` except unrelated
SmartAI timer values).

| Kind | ID | Name | Status |
|---|---:|---|---|
| creature_template | 900000 | (old demozone Warden) | **Retired.** Deleted in M0. Never reuse. |
| creature_template | 900001 | Purrli | Live. Keep. |
| creature_template | 900002 | Thornback | New in M1. |
| creature_template | 900003 | Warden Bramblewick | New in M1. |
| creature_template | 910001 | (generator Purrli) | **Retired.** Deleted in M0. Never reuse. |
| creature_model_info | 910001 | (custom display) | **Retired.** Deleted in M0. |
| creature.guid | 9000001–9000003 | Purrli, Northshire | Live. Keep. |
| creature.guid | 9000004–9000006 | Purrli, Valley of Trials | New in M1. |
| creature.guid | 9000010 | (old Warden, map 9000) | **Retired.** Deleted in M0. |
| creature.guid | 9000020 / 9000021 | Warden, Northshire / Valley of Trials | New in M1. |
| creature.guid | 9000030–9000034 | Thornback, Northshire | New in M1. |
| creature.guid | 9000035–9000039 | Thornback, Valley of Trials | New in M1. |
| creature.guid | 910001 | (generator spawn) | **Retired.** Deleted in M0. |
| item_template | 900201 | Bramble Plate | New in M1. |
| item_template | 900202 | Leaf Charm | New in M1. |
| item_template | 900203 | Wind Curl | New in M2. |
| (stock) spell | 50216 | "Zephyr", Wind Curl on-use effect | Referenced, not created (M2). Replaces 2379 (Swiftness Potion's spell): core cooldowns are keyed per spell id, so a shared spell made the two items block each other. |
| quest_template | 900002 | (old "The Lost Warden") | **Retired.** Deleted in M0. |
| quest_template | 900301 | First Thorn | New in M1. |
| gossip_menu / npc_text | 900400 | Warden greeting | New in M1. |
| npc_text | 900401 | Warden deck page | New in M2. |
| creature_loot_template.Entry | 900002 | Thornback loot | New in M1. |
| fragment id (characters DB only) | 900101 | Wind Curl fragment | Live. Keep. Not a spell ID. |
| card id (characters DB only) | 1–12 | First-biome cards, 1 = Purrli | Live for 1. |
| module_string (`module = 'mod-morphdeck'`) | 1–99 | See §5 | New in M0. |

Rules:

- A new ID is added to this table in the same change that introduces it.
- `modules/mod-morphdeck/tools/check_ids.py` (M0) parses every module SQL file and fails if a literal or `SET @X :=`
  value in the 900000–919999 or 9000000–9099999 range is not in an allow-list mirrored from this table, or if a
  retired ID appears anywhere except a `DELETE`.
- C++ constants for these IDs live only in `modules/mod-morphdeck/src/morphdeck_defs.h`.

## 3. SQL rules

### 3.1 Never modify an applied module SQL file — critical

VERIFIED (`src/server/database/Updater/UpdateFetcher.cpp`, `worldserver.conf.dist` `Updates.Redundancy = 1`,
`Updates.AllowRehash = 1`): the updater records each file by name + content hash in the `updates` table and
**re-applies a file whose hash changed**.

The four existing files have been applied to the live DB:

```
modules/mod-morphdeck/data/sql/db-characters/2026_07_10_00_morphdeck_state.sql
modules/mod-morphdeck/data/sql/db-world/2026_07_10_00_morphdeck_acore_string.sql
modules/mod-morphdeck/data/sql/db-world/2026_07_10_01_morphdeck_purrli_world.sql
modules/mod-morphdeck/data/sql/db-world/2026_07_12_00_morphdeck_purrli_level5.sql
```

If `2026_07_10_01` were touched (even whitespace), it would re-run, reset Purrli to level 1 / 5 % health and
re-insert only one spawn, while `2026_07_12_00` would *not* re-run. So:

- **Do not edit, reformat, rename or delete those four files.** They fail the upstream SQL linter in small ways
  (2-space indent in `CREATE TABLE`); that is accepted. The lint wrapper (§6) skips them by name and separately
  asserts `git diff --quiet HEAD -- <file>` for each.
- Every change is a **new** file. Once a new file has been applied anywhere (including the implementer's own
  docker stack), it is frozen too; fix forward with another file.

### 3.2 Location and naming

- Path: `modules/mod-morphdeck/data/sql/db-world/` and `.../db-characters/`. VERIFIED: the updater scans
  `modules/<name>/data/sql/*` and applies any sub-directory whose name contains the DB's module token
  (`db-world`, `db-characters`, `db-auth`), state `MODULE`. No file goes in `db-auth` in this push.
- Name: `YYYY_MM_DD_NN_morphdeck_<topic>.sql`, strictly increasing so lexical order is apply order. Exact names
  are given in each milestone spec.
- `data/sql/demozone/` and `dist/sql/` are not auto-applied and are removed/neutralised in M0. Nothing may be
  added there.

### 3.3 Content rules

Enforced by the wrapper in §6 (which runs the real upstream linter):

- 4-space indent, no tabs, LF, trailing newline, no `;;`, no consecutive blank lines, backticks on identifiers.
- Every `INSERT` line must be **immediately preceded** (ignoring `--` comment lines only) by a line containing
  `DELETE` (VERIFIED `insert_delete_safety_check`: it compares against the previous non-comment line). Write:

  ```sql
  DELETE FROM `creature` WHERE `guid` IN (9000020, 9000021);
  INSERT INTO `creature` (`guid`, `id`, ...) VALUES
  (9000020, 900003, ...),
  (9000021, 900003, ...);
  ```

- The upstream linter also rejects `DELETE FROM` on `creature_template`, `item_template`, `quest_template`,
  `gameobject_template` (it wants upstream rows updated, not deleted). Our rows are module-owned and must be
  delete-then-insert to be idempotent. Decision: **we do DELETE them**, and the wrapper suppresses exactly that
  one message. Do not work around it with `REPLACE INTO` or `INSERT IGNORE`.
- `INSERT` always names its columns, and names **only the columns that need a non-default value**. This is what
  keeps module SQL alive across upstream schema changes (D8 was caused by a dropped column).
- Schema facts that differ from `data/sql/base` (VERIFIED in `data/sql/updates/db_world/`):
  `creature.id1/id2/id3` → single `creature.id` (`2026_06_16_00.sql`); `creature_template.scale` dropped and
  `CreatureImmunitiesId` added (`2026_03_22_03.sql`); `creature_template.trainer_*` dropped (`2025_12_29_12.sql`);
  `item_template.StatsCount` dropped (`2025_08_01_00.sql`). Before writing an `INSERT` for any table, grep
  `data/sql/updates/db_world` for `ALTER TABLE \`<table>\`` and reconcile.
- `creature.zoneId` / `areaId`: write `0, 0` (the stock rows do; the core computes them).
- DDL (`ALTER`/`CREATE`) must be idempotent: `CREATE TABLE IF NOT EXISTS`, and for column changes the guarded
  form in SPEC-M0 §3. All tables `ENGINE=InnoDB`.
- No `broadcast_text` rows (linter rejects the token). Gossip/NPC text uses `npc_text.text0_0` with
  `BroadcastTextID0 = 0`, and quest text columns.

## 4. Database access from the module

### 4.1 Why not core prepared statements

`CLAUDE.md` says to use `PreparedStatement` via the statement enums. VERIFIED: those enums and their SQL are
compiled into the core (`src/server/database/Database/Implementation/CharacterDatabase.{h,cpp}`,
`DoPrepareStatements`). A module cannot register one without editing those core files, which would turn this from
a module into a core patch and make every upstream update a merge conflict. Decision: **the module does not add
core prepared statements.** It meets the *intent* of the rule (no injection, no world-thread blocking) this way:

1. **All SQL text lives in one translation unit**, `modules/mod-morphdeck/src/morphdeck_db.cpp`, behind typed
   functions declared in `morphdeck_db.h`. No other module file may contain `CharacterDatabase` or `WorldDatabase`.
   (Lint check: grep.)
2. **Every formatted parameter is an integer.** The functions take `ObjectGuid::LowType`, `uint32`, `uint16`.
   No function takes a `std::string` that reaches SQL. Names (card, fragment, character) are never written to
   the module's tables — which is why M0 drops the name columns. With integer-only `{}` substitution through
   `Acore::StringFormat`, injection is impossible by construction; no escaping is needed.
3. **Writes are asynchronous**: `CharacterDatabase.Execute(fmt, ints...)` for a single statement
   (VERIFIED `DatabaseWorkerPool.h:87`, enqueues), `BeginTransaction()` / `trans->Append(fmt, ints...)` /
   `CommitTransaction(trans)` for multi-statement writes (VERIFIED `Transaction.h:45`, `DatabaseWorkerPool.h:174`).
4. **Reads on hot paths are asynchronous**: `CharacterDatabase.AsyncQuery(std::string_view)`
   (VERIFIED `DatabaseWorkerPool.h:152`) attached to the session's processor,
   `player->GetSession()->GetQueryProcessor().AddCallback(std::move(cb).WithCallback(lambda))`
   (VERIFIED accessor `WorldSession.h:1172`; VERIFY the exact `WithCallback` chaining form against an existing use,
   e.g. grep `GetQueryProcessor().AddCallback` under `src/server/game`). The session processor runs callbacks in
   `WorldSession::Update`, which is the correct thread for touching that player.
5. **No synchronous query and no direct commit anywhere in the module, commands included.** Every module
   character-DB write (gameplay saves, bonds, GM `grant`, `reset`) and every read a command depends on
   (`status <name>` of an offline character, the "already owned?" check of an offline `grant`) goes through the
   character database's **single async queue** (`AsyncQuery` / `Execute` / `AsyncCommitTransaction`). With
   `CharacterDatabase.WorkerThreads = 1` (the stock default) that queue is FIFO, so operations on one character
   apply in the order they were issued (a bond, then a reset, then a grant), and a command's read sees every write
   queued before it. A synchronous `Query` or `DirectCommitTransaction` would run on a separate connection and
   bypass that order. The module logs a warning at startup if `WorkerThreads > 1`.
   Commands reply only when the work is done: a write's commit callback (or a read's query callback) sends the
   result to the invoker; a failure is reported to the invoker and logged under `module.morphdeck`. The callbacks
   run on the invoker's session query processor (in-game) or the world's (console), and resolve players by
   `ObjectGuid` (§4.2).

### 4.2 Lambda safety

Callbacks capture the `ObjectGuid` by value, never a `Player*`. Inside the callback resolve with
`ObjectAccessor::FindConnectedPlayer(guid)` (VERIFIED `ObjectAccessor.h:80`) and return if null.

### 4.3 Per-player state

State lives on the player object: `player->CustomData.GetDefault<MorphDeck::PlayerData>("mod-morphdeck")`
(VERIFIED `Object.h:231`, `DataMap.h:50`; `PlayerData` must derive from `DataMap::Base`). No global map keyed by
guid, no mutex. Hooks may run on map-update threads; each only touches the player it was called for.

## 5. Player-facing strings

- Table: world DB `module_string(module, id, string)` (VERIFIED `data/sql/base/db_world/module_string.sql`),
  `module = 'mod-morphdeck'`. Locale rows are out of scope.
- Format placeholders are `{}` (fmt), positional order.
- **Never call `ChatHandler::PSendModuleSysMessage` / `PGetParseModuleString` directly**: they dereference the
  result of `GetModuleString` without a null check (VERIFIED `Chat.h:168-171`), so a missing row crashes the
  server. Use the module wrapper `MorphDeck::Text(...)` defined in SPEC-M0 §4.5, which falls back to a compiled-in
  English string.
- The ID list is defined once, as an `enum Text : uint32` in `morphdeck_text.h`, and the SQL must contain the same
  IDs. `tools/check_ids.py` cross-checks enum values against the `module_string` inserts.

Allocated IDs (text is the English default; the SQL row and the C++ fallback must be identical):

| ID | Enum | Text |
|---:|---|---|
| 1 | `TEXT_LOGIN` | `\|cff66ccffMorphDeck\|r is active on this realm. Seek Warden Bramblewick, or type .morphdeck deck.` |
| 2 | `TEXT_BOND_NEW` | `\|cff66ccffMorphDeck\|r: {} bonded. Deck {}/{}. Fragment unlocked: {}.` |
| 3 | `TEXT_BOND_REPEAT` | `\|cff66ccffMorphDeck\|r: {}'s resonance is already part of your deck.` |
| 4 | `TEXT_STATUS` | `MorphDeck: Deck {}/{}, fragments {}, Wind Curl energy {}/{}.` |
| 5 | `TEXT_NOT_LOADED` | `MorphDeck: your deck is still loading, try again in a moment.` |
| 6 | `TEXT_GRANT_OK` | `MorphDeck: {} granted to {}.` |
| 7 | `TEXT_GRANT_ALREADY` | `MorphDeck: {} already owns {}.` |
| 8 | `TEXT_RESET_OK` | `MorphDeck: deck reset for {}.` |
| 9 | `TEXT_CHAR_NOT_FOUND` | `MorphDeck: character '{}' not found.` |
| 10 | `TEXT_USAGE_NAME` | `MorphDeck: a character name is required from the console.` |
| 11 | `TEXT_DISABLED` | `MorphDeck is disabled on this realm.` |
| 20 | `TEXT_ENERGY_LOW` | `\|cff66ccffMorphDeck\|r: not enough Wind Curl energy ({}/{} needed).` |
| 21 | `TEXT_ENERGY_SPENT` | `\|cff66ccffMorphDeck\|r: Wind Curl! Energy {}/{}.` |
| 22 | `TEXT_ITEM_GIVEN` | `\|cff66ccffMorphDeck\|r: you receive the Wind Curl.` |
| 23 | `TEXT_BAGS_FULL` | `\|cff66ccffMorphDeck\|r: your bags are full. Ask Warden Bramblewick for your Wind Curl.` |
| 30 | `TEXT_GOSSIP_DECK` | `Show me my Morphdeck.` |
| 31 | `TEXT_GOSSIP_REISSUE` | `I lost my Wind Curl.` |
| 32 | `TEXT_GOSSIP_BACK` | `Back.` |
| 33 | `TEXT_DECK_HEADER` | `Morphdeck {}/{} - Wind Curl energy {}/{}` |
| 34 | `TEXT_DECK_OWNED` | `[{}] {} - {}` |
| 35 | `TEXT_DECK_UNKNOWN` | `[{}] ??? - undiscovered` |

IDs 1–11 ship in M0, 20–35 in M2 (separate SQL file each).

## 6. Lint and static checks

The upstream linters only scan `src/` and `data/sql/updates/pending_db_*` relative to the **current working
directory** (VERIFIED `apps/codestyle/codestyle-cpp.py:7`, `codestyle-sql.py:8-12`). They never see `modules/`.
Rather than re-implementing their rules, M0 adds a wrapper that runs the real scripts against a mirror:

`modules/mod-morphdeck/tools/lint.sh` (bash, 2-space indent, `set -euo pipefail`), run from the repo root:

1. `tmp=$(mktemp -d)`; trap to remove it.
2. Copy `modules/mod-morphdeck/src/**` and `modules/mod-morphdeck/tests/**` to `$tmp/cpp/src/mod-morphdeck/`.
   Run `(cd $tmp/cpp && python3 "$ROOT/apps/codestyle/codestyle-cpp.py")`. Must exit 0.
3. Copy module SQL **except the four frozen files** to `$tmp/sql/data/sql/updates/pending_db_world/` and
   `.../pending_db_characters/`. The SQL linter calls `git fetch origin master` and `git diff` (VERIFIED
   `get_changed_files`), so make `$tmp/sql` a throwaway repo first: `git init -q`, an empty commit, and
   `git remote add origin "$tmp/sql"` with a `master` branch so the fetch succeeds offline. (This `git init` is in
   a temp directory and does not touch the project repo.) Run the linter, capture stdout, then:
   - drop the two-line message matching `Entries from (creature_template|item_template|quest_template) should not
     be deleted` and the following `If this error is intended` line;
   - fail if any remaining line contains `❌` or `❗` other than the final summary line
     `❌ Please fix the codestyle issues above.`;
   - additionally fail if the summary shows any check other than `INSERT & DELETE safety usage check` as `Failed`.
4. Extra greps (fail on match), over `modules/mod-morphdeck/src`:
   - `CharacterDatabase|WorldDatabase|LoginDatabase` outside `morphdeck_db.cpp`;
   - `PSendModuleSysMessage|PGetParseModuleString`;
   - `GetCounter\(\)` used inside a format/log call for display (allowed only as an integer SQL argument in
     `morphdeck_db.cpp` and where a `LowType` is required by an API);
   - lines longer than 120 columns; `\t`.
5. `git diff --quiet HEAD -- <each of the four frozen files>` must succeed (read-only git).
6. `python3 modules/mod-morphdeck/tools/check_ids.py` must exit 0.

`check_ids.py` (stdlib only): the ID allow-list and retired-ID list from §2 as Python literals; scans module SQL;
checks §2 rules, the §5 enum/SQL cross-check, and that every `CreatureDisplayID` / item `displayid` used by module
SQL appears in `data/sql/base/db_world/creature_model_info.sql` (first column) or as the `displayid` of some row
in `data/sql/base/db_world/item_template.sql` respectively.

## 7. Files touched by more than one milestone

- `.gitignore`: add, directly after the existing `!/modules/*.cmake` line:

  ```
  !/modules/mod-morphdeck
  !/modules/mod-morphdeck/**
  ```

- `modules/mod-morphdeck/mod-morphdeck.cmake` (new, M0): registers unit tests. VERIFIED mechanism:
  `modules/CMakeLists.txt` includes `modules/<mod>/<mod>.cmake` if present; `src/test/CMakeLists.txt:35-46` reads
  the global properties; `add_subdirectory(modules)` (root `CMakeLists.txt:143`) runs before `src/test` (`:167`).

  ```cmake
  if (BUILD_TESTING)
    file(GLOB MORPHDECK_TEST_SOURCES "${CMAKE_SOURCE_DIR}/modules/mod-morphdeck/tests/*.cpp")
    set_property(GLOBAL APPEND PROPERTY ACORE_MODULE_TEST_SOURCES ${MORPHDECK_TEST_SOURCES})
    set_property(GLOBAL APPEND PROPERTY ACORE_MODULE_TEST_INCLUDES
      "${CMAKE_SOURCE_DIR}/modules/mod-morphdeck/src")
  endif()
  ```

  Module sources are collected from `modules/<mod>/src` only (VERIFIED `ConfigureModules.cmake:21`), so files in
  `tests/` and `tools/` are not compiled into the server.
- Unit tests must be **pure**: they include only headers that have no dependency on `Player`, the world, or a
  database (`morphdeck_defs.h`, `morphdeck_energy.h`, `morphdeck_text.h`). Anything needing a live server is
  covered by the smoke script (SPEC-M3 §6) and the HUMAN playtest.

## 8. C++ conventions specific to the module

- Namespace `MorphDeck`. File prefix `morphdeck_`. Script class names `Morphdeck<Thing>Script`.
- Log category `module.morphdeck` (`LOG_INFO("module.morphdeck", "...{}", x)`). One `LOG_INFO` line per state
  change that matters to an operator (bond, grant, reset, item re-issue); `LOG_DEBUG` for the rest. Log the
  character with `player->GetGUID().ToString()` and `player->GetName()`.
- Config is read through the existing `ConfigValueCache` pattern already in `morphdeck_player.cpp`; move it to
  `morphdeck_config.{h,cpp}` in M0 so other files can use it. Reload-safe (already initialised in
  `OnBeforeConfigLoad`).
- Env override names follow the core's conversion (VERIFIED `Config.cpp` `IniKeyToEnvVarKey`): a `aB` boundary
  becomes `A_B`, so `MorphDeck.Enable` → `AC_MORPH_DECK_ENABLE`, `MorphDeck.WindCurl.EnergyCost` →
  `AC_MORPH_DECK_WIND_CURL_ENERGY_COST`. Document these in the conf file.
- Hooks are registered with explicit hook lists (`PlayerScript("Name", { PLAYERHOOK_..., })`) as the current code
  does. Hook enum names and signatures quoted in the specs were read from
  `src/server/game/Scripting/ScriptDefines/*.h`.
