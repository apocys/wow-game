# SPEC-M0 — Fix defects and harden mod-morphdeck

Prerequisite reading: `SPEC-00-conventions-and-ids.md`. Closes D1, D2 (removal), D3, D5, D6, D7, D8, D10, D11
(lint part). Player-visible behaviour after M0: identical to today (kill Purrli → card + fragment), except the
placeholder spell is no longer taught to new bonders and pets/group members now bond.

## 1. File inventory

Create:

```
modules/mod-morphdeck/mod-morphdeck.cmake
modules/mod-morphdeck/src/morphdeck_defs.h
modules/mod-morphdeck/src/morphdeck_config.h
modules/mod-morphdeck/src/morphdeck_config.cpp
modules/mod-morphdeck/src/morphdeck_text.h
modules/mod-morphdeck/src/morphdeck_text.cpp
modules/mod-morphdeck/src/morphdeck_db.h
modules/mod-morphdeck/src/morphdeck_db.cpp
modules/mod-morphdeck/src/morphdeck_mgr.h
modules/mod-morphdeck/src/morphdeck_mgr.cpp
modules/mod-morphdeck/tests/MorphdeckDefsTest.cpp
modules/mod-morphdeck/tools/lint.sh
modules/mod-morphdeck/tools/check_ids.py
modules/mod-morphdeck/data/sql/db-characters/2026_12_06_00_morphdeck_state_v2.sql
modules/mod-morphdeck/data/sql/db-world/2026_12_06_00_morphdeck_cleanup_legacy.sql
modules/mod-morphdeck/data/sql/db-world/2026_12_06_01_morphdeck_strings.sql
modules/mod-morphdeck/data/sql/db-world/2026_12_06_02_morphdeck_command_help.sql
```

Modify:

```
.gitignore                                         (SPEC-00 §7)
modules/mod-morphdeck/src/morphdeck_player.cpp     (rewrite)
modules/mod-morphdeck/src/morphdeck_commands.cpp   (rewrite)
modules/mod-morphdeck/src/mod_morphdeck_loader.cpp (unchanged unless a new AddSC is added)
modules/mod-morphdeck/conf/morphdeck.conf.dist
modules/mod-morphdeck/README.md
content/creatures/purrli.yaml
scripts/morphdeck-wowee/generate_sql.py
demo/DEMO_SCRIPT.md                                (remove the two dist/sql re-seed rows only; passwords are M3)
docs/attack-plan.md, design/morphdeck-azerothcore-data-model.md  (one-line banner pointing at SPEC-00 §2)
```

Delete:

```
modules/mod-morphdeck/src/morphdeck_state.h
modules/mod-morphdeck/src/morphdeck_state.cpp
data/sql/demozone/demozone_creature_900000.sql
data/sql/demozone/demozone_quest_900002.sql
dist/sql/world/2026_07_11_00_morphdeck_purrli.sql
dist/sql/world/verify_morphdeck_purrli.sql
```

Do **not** touch the four frozen SQL files (SPEC-00 §3.1).

## 2. D1 / D5 / D8 — single Purrli, no hand-applied SQL

Decision: **the module's SQL is the only source of server content.** The YAML→SQL generator belongs to the WoWee
lane (out of scope); it must stop producing something that looks like server SQL for a different Purrli.

1. `content/creatures/purrli.yaml`: set `entry: 900001`; delete `model_id`; add
   `display_ids: [5555, 5556, 5585]`; set `subname: Wind Curl Cat`; set
   `claim: catalog_only_server_sql_is_owned_by_modules_mod-morphdeck`. Keep the `asset:` and `animations:` blocks
   (art reference for the WoWee lane).
2. `scripts/morphdeck-wowee/generate_sql.py`: remove the code path that writes `dist/sql/world/*.sql`. Replace
   it with a function that exits non-zero with the message
   `Server SQL is owned by modules/mod-morphdeck/data/sql (see docs/prod-readiness/SPEC-00-conventions-and-ids.md)`.
   If `build_all.sh`, `e2e_local.sh` or `verify_outputs.py` call it or assert on its output files, remove those
   calls/assertions so those scripts still run for the asset pipeline. Read the three scripts first; change the
   minimum.
3. Delete the two `dist/sql/world/*.sql` files and the two `data/sql/demozone/*.sql` files (list in §1).
4. `tools/wowee/populate_demozone.py` and any other WoWee tool that *reads* the deleted files: grep for
   `demozone_creature_900000`, `demozone_quest_900002`, `dist/sql` across `tools/`, `scripts/`, `demo/`; remove
   dead references. Do not otherwise refactor WoWee tooling.
5. Legacy DB cleanup — `db-world/2026_12_06_00_morphdeck_cleanup_legacy.sql`. Operators may have applied the
   deleted files by hand, so remove their rows. Pure deletes (idempotent by nature):

   ```sql
   -- MorphDeck M0: remove hand-applied legacy content (demozone map 9000, generator Purrli 910001).
   DELETE FROM `creature` WHERE `guid` IN (9000010, 910001);
   DELETE FROM `creature` WHERE `id` IN (900000, 910001);
   DELETE FROM `creature_queststarter` WHERE `quest` = 900002;
   DELETE FROM `creature_questender` WHERE `quest` = 900002;
   DELETE FROM `quest_template_addon` WHERE `ID` = 900002;
   DELETE FROM `quest_template` WHERE `ID` = 900002;
   DELETE FROM `creature_template_addon` WHERE `entry` IN (900000, 910001);
   DELETE FROM `creature_template_model` WHERE `CreatureID` IN (900000, 910001);
   DELETE FROM `creature_template` WHERE `entry` IN (900000, 910001);
   DELETE FROM `creature_model_info` WHERE `DisplayID` = 910001;
   ```

   Also add to `db-characters/2026_12_06_00_morphdeck_state_v2.sql` (§3) removal of quest 900002 from character
   quest tables so no client is sent a quest that no longer exists:

   ```sql
   DELETE FROM `character_queststatus` WHERE `quest` = 900002;
   DELETE FROM `character_queststatus_rewarded` WHERE `quest` = 900002;
   ```

   (VERIFY both table/column names in `data/sql/base/db_characters/`.)

## 3. Characters DB migration v1 → v2

File `db-characters/2026_12_06_00_morphdeck_state_v2.sql`. Live data exists in all three tables and must survive.

Target schema:

```sql
character_morphdeck_state (
    guid INT UNSIGNED NOT NULL,
    deck_capacity SMALLINT UNSIGNED NOT NULL DEFAULT 12,      -- unchanged, unused
    wind_curl_energy SMALLINT UNSIGNED NOT NULL DEFAULT 100,  -- unchanged, used from M2
    wind_curl_energy_ts INT UNSIGNED NOT NULL DEFAULT 0,      -- NEW: unix time of the last energy write; 0 = never
    mote_level SMALLINT UNSIGNED NOT NULL DEFAULT 1,          -- unchanged, unused
    mote_xp INT UNSIGNED NOT NULL DEFAULT 0,                  -- unchanged, unused
    active_form VARCHAR(64) NOT NULL DEFAULT 'Mote',          -- unchanged, unused
    updated_at TIMESTAMP ...,                                 -- unchanged
    PRIMARY KEY (guid))
character_morphdeck_cards     (guid, card_id, creature_entry, absorbed_at; PK (guid, card_id))      -- card_name DROPPED
character_morphdeck_fragments (guid, fragment_id, quantity, updated_at; PK (guid, fragment_id))     -- fragment_name DROPPED
```

Why drop the name columns: they are `NOT NULL` without default, so every insert must supply a string, which
would violate the integer-only rule (SPEC-00 §4.1.2). Names are static and come from `morphdeck_defs.h`.

MySQL 8.4 has no `ADD COLUMN IF NOT EXISTS` / `DROP COLUMN IF EXISTS`. Use this guarded form for each of the
three column changes (the updater pipes files through the `mysql` client, so `PREPARE` works; the generator file
being deleted in §2 already relied on it):

```sql
SET @morphdeck_ddl := (SELECT IF(COUNT(*) = 0,
    'ALTER TABLE `character_morphdeck_state` ADD COLUMN `wind_curl_energy_ts` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `wind_curl_energy`',
    'DO 0')
    FROM `information_schema`.`COLUMNS`
    WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'character_morphdeck_state' AND `COLUMN_NAME` = 'wind_curl_energy_ts');
PREPARE morphdeck_stmt FROM @morphdeck_ddl;
EXECUTE morphdeck_stmt;
DEALLOCATE PREPARE morphdeck_stmt;
```

For the two drops, invert the test (`IF(COUNT(*) = 1, 'ALTER TABLE ... DROP COLUMN ...', 'DO 0')`).

The file starts with the three `CREATE TABLE IF NOT EXISTS` statements **in their v1 shape** copied from the frozen
file (so the migration also works if the v1 file was somehow never applied), then the three guarded changes, then
the two quest-status deletes from §2.5. Lines over 120 columns are acceptable inside SQL string literals; the
lint length check applies to C++ only.

Rollback: none needed for the added column. The dropped columns are reconstructible from `morphdeck_defs.h`;
the runbook (M3) says to take a backup before any upgrade.

## 4. C++ design

### 4.1 Module layout after M0

| File | Responsibility | May include |
|---|---|---|
| `morphdeck_defs.h` | IDs, card registry, pure lookups. Header-only, `constexpr`. | `Define.h` only |
| `morphdeck_text.h/.cpp` | `enum Text`, English fallbacks, `Text()` lookup + format. | `.h`: `Define.h`, `<string>`; `.cpp`: `ObjectMgr.h`, `WorldSession.h`, `Chat.h` |
| `morphdeck_config.h/.cpp` | `ConfigValueCache` wrapper. | `ConfigValueCache.h` |
| `morphdeck_db.h/.cpp` | Every SQL statement. | `DatabaseEnv.h`, `ObjectGuid.h` |
| `morphdeck_mgr.h/.cpp` | `PlayerData`, load, bond/grant/reset logic. | everything above + `Player.h` |
| `morphdeck_player.cpp` | `PlayerScript` + `WorldScript` hooks; thin, calls `mgr`. | |
| `morphdeck_commands.cpp` | `CommandScript`; thin, calls `mgr`. | |

### 4.2 `morphdeck_defs.h`

```cpp
namespace MorphDeck
{
    constexpr uint32 DECK_CAPACITY = 12;

    enum CardId : uint32
    {
        CARD_PURRLI = 1, CARD_FAYLIX, CARD_BUNBELLE, CARD_HOOTOR, CARD_DEWFAWN, CARD_PANDYRE,
        CARD_LUMOTH, CARD_BATLUME, CARD_GOATTOP, CARD_CHEETIKI, CARD_BEEZU, CARD_HUMMIBY
    };

    constexpr uint32 NPC_PURRLI = 900001;
    constexpr uint32 FRAGMENT_WIND_CURL = 900101;
    constexpr uint32 SPELL_LEGACY_PLACEHOLDER = 6495; // Sentry Totem; taught by pre-M0 builds, removed in M2.

    struct CardDef
    {
        uint32 cardId;
        char const* name;
        uint32 creatureEntry;   // 0 = not present in the world yet
        uint32 fragmentId;      // 0 = none yet
        char const* fragmentName;
    };

    inline constexpr CardDef CARD_DEFS[DECK_CAPACITY] =
    {
        { CARD_PURRLI,   "Purrli",   NPC_PURRLI, FRAGMENT_WIND_CURL, "Wind Curl"    },
        { CARD_FAYLIX,   "Faylix",   0, 0, "Ember Leaf"   },
        { CARD_BUNBELLE, "Bunbelle", 0, 0, "Spring Hop"   },
        { CARD_HOOTOR,   "Hootor",   0, 0, "Moon Pulse"   },
        { CARD_DEWFAWN,  "Dewfawn",  0, 0, "Dew Mend"     },
        { CARD_PANDYRE,  "Pandyre",  0, 0, "Leaf Guard"   },
        { CARD_LUMOTH,   "Lumoth",   0, 0, "Glow Dust"    },
        { CARD_BATLUME,  "Batlume",  0, 0, "Echo Sense"   },
        { CARD_GOATTOP,  "Goattop",  0, 0, "Cliff Step"   },
        { CARD_CHEETIKI, "Cheetiki", 0, 0, "Cinder Dash"  },
        { CARD_BEEZU,    "Beezu",    0, 0, "Pollen Spark" },
        { CARD_HUMMIBY,  "Hummiby",  0, 0, "Nectar Dash"  },
    };

    constexpr CardDef const* FindCardById(uint32 cardId);          // nullptr if unknown
    constexpr CardDef const* FindCardByCreature(uint32 entry);     // nullptr if entry == 0 or unknown
}
```

Names and order are from the first-biome table in `docs/attack-plan.md`. `FindCardByCreature(0)` must return
`nullptr` (eleven defs have entry 0).

### 4.3 `morphdeck_db.h` — the complete statement set for M0

All functions are free functions in `namespace MorphDeck::DB`. `Guid` = `ObjectGuid::LowType`.

| Function | SQL (parameters are integers) | Path |
|---|---|---|
| `void EnsureState(Guid)` | `INSERT IGNORE INTO character_morphdeck_state (guid) VALUES ({})` | async `Execute` |
| `QueryCallback AsyncLoad(Guid)` | `SELECT 0, wind_curl_energy, wind_curl_energy_ts FROM character_morphdeck_state WHERE guid = {} UNION ALL SELECT 1, card_id, 0 FROM character_morphdeck_cards WHERE guid = {} UNION ALL SELECT 2, fragment_id, quantity FROM character_morphdeck_fragments WHERE guid = {}` | async |
| `void GrantCard(Guid, uint32 cardId, uint32 creatureEntry, uint32 fragmentId)` | transaction: `EnsureState` insert; `INSERT IGNORE INTO character_morphdeck_cards (guid, card_id, creature_entry) VALUES ({}, {}, {})`; if `fragmentId != 0`: `INSERT IGNORE INTO character_morphdeck_fragments (guid, fragment_id, quantity) VALUES ({}, {}, 1)` | async transaction |
| `void Reset(Guid)` | transaction: `DELETE FROM character_morphdeck_cards WHERE guid = {}`; same for fragments; `UPDATE character_morphdeck_state SET wind_curl_energy = 100, wind_curl_energy_ts = 0 WHERE guid = {}` | async transaction |
| `void AppendDeleteCharacter(CharacterDatabaseTransaction, Guid)` | three `DELETE ... WHERE guid = {}` appended to the **caller's** transaction | appended |
| `HasCard` (offline grant check) | `SELECT 1 FROM character_morphdeck_cards WHERE guid = {} AND card_id = {} LIMIT 1` | async, commands; reply from the callback |
| `LoadSummary` (offline status) | the `AsyncLoad` query, folded into `{cardCount, fragmentTotal, energy, energyTs}` | async, commands; reply from the callback |

**Superseded (current code):** the first draft of this table had synchronous `SyncHasCard` / `SyncLoadSummary` for
commands. Now **all** module character-DB writes and every read a command depends on go through the character
DB's single async queue (FIFO with `CharacterDatabase.WorkerThreads = 1`; the module warns if it is > 1); GM
grant/reset/offline status reply when the commit or read callback completes, and failures are reported to the
invoker and logged. No synchronous query and no direct commit remain. Authoritative rule: SPEC-00 §4.1.5.

Notes:

- D3 race fix: `GrantCard` is `INSERT IGNORE` against the existing primary keys. Two concurrent grants produce one
  row and no error. The fragment row is also `INSERT IGNORE ... quantity 1`: in this slice each card grants its
  primary fragment exactly once and nothing else grants fragments, so "set to 1" is the correct idempotent
  semantics. (The old `ON DUPLICATE KEY UPDATE quantity = quantity + 1` double-counted on a repeated grant.)
- Backticks in SQL strings are optional in C++; keep them out for readability.
- `Guid` formatting: `ObjectGuid::LowType` is an integer; pass it straight to `{}`.

### 4.4 `morphdeck_mgr.h`

```cpp
namespace MorphDeck
{
    struct PlayerData : public DataMap::Base
    {
        bool loaded = false;
        std::unordered_set<uint32> cards;
        std::unordered_map<uint32, uint32> fragments;   // fragmentId -> quantity
        uint16 energy = 100;                            // stored value; M2 adds regen math
        uint32 energyTs = 0;
    };

    enum class BondResult { Granted, AlreadyOwned, UnknownCreature, Disabled };

    PlayerData* GetData(Player* player);                 // CustomData.GetDefault<PlayerData>("mod-morphdeck")
    void BeginLoad(Player* player);                      // called from OnPlayerLogin
    BondResult BondCreature(Player* player, uint32 creatureEntry);   // kill path
    BondResult GrantCard(Player* player, CardDef const& def);        // online grant (kill + command)
    bool GrantCardOffline(ObjectGuid::LowType guid, CardDef const& def); // command, offline; returns false if owned
    void ResetOnline(Player* player);
    void ResetOffline(ObjectGuid::LowType guid);
    uint32 FragmentTotal(PlayerData const& data);
}
```

Behaviour:

- `BeginLoad`: `DB::EnsureState(guid)`, then attach `DB::AsyncLoad(guid)` to the session query processor
  (SPEC-00 §4.1.4). The callback resolves the player by guid, then **merges**: row kind 0 sets `energy` /
  `energyTs`; kind 1 inserts into `cards`; kind 2 sets `fragments[id] = max(existing, quantity)`. It never clears
  the containers, so a grant that happened before the callback arrived is preserved. Finally `loaded = true`.
  A null result (no rows at all) still sets `loaded = true`.
- `GrantCard(Player*, def)`: if `cards.contains(def.cardId)` → `AlreadyOwned`. Otherwise insert into `cards`, set
  `fragments[def.fragmentId] = 1` if non-zero, call `DB::GrantCard(...)`, `LOG_INFO`, return `Granted`. It does
  **not** require `loaded`: the in-memory set plus `INSERT IGNORE` make an early grant safe. One consequence, which
  is accepted: in the few milliseconds before the load callback, a player who already owns the card could be told
  "bonded" a second time; no data changes. It does **not** call `learnSpell` (D9: stop teaching 6495).
- `BondCreature`: `FindCardByCreature(entry)`; null → `UnknownCreature`; else `GrantCard`.
- `GrantCardOffline`: async `HasCard` read on the character DB queue; in its callback → "already owned" if a row
  exists, else queue `DB::GrantCard` and reply from that commit's callback (failures reported to the invoker and
  logged). No synchronous query (SPEC-00 §4.1.5).
- `ResetOnline`: clear `cards`, `fragments`, set `energy = 100`, `energyTs = 0`, call `DB::Reset`. (M2 extends this
  to destroy the Wind Curl item.)

### 4.5 `morphdeck_text.h/.cpp`

```cpp
namespace MorphDeck
{
    enum Text : uint32 { TEXT_LOGIN = 1, /* ... exactly the table in SPEC-00 §5 ... */ };

    char const* DefaultText(Text id);                       // compiled-in English; "" for unknown ids
    std::string const& RawText(WorldSession const* session, Text id);   // DB row for the session locale, else default

    template<typename... Args>
    std::string Format(WorldSession const* session, Text id, Args&&... args);   // Acore::StringFormat(RawText, args...)

    void Send(Player* player, Text id, auto&&... args);       // ChatHandler(player->GetSession()).SendSysMessage(Format(...))
    void Send(ChatHandler* handler, Text id, auto&&... args); // works for console (session may be null)
}
```

- `RawText`: with a session, `session->GetModuleString("mod-morphdeck", id)` (VERIFIED `Chat.cpp:49` forwards to
  the session; VERIFY the session method's exact signature and return type `std::string const*`); with a null
  session (console), `sObjectMgr->GetModuleString("mod-morphdeck", id, LocaleConstant(sObjectMgr->GetDBCLocaleIndex()))`
  (VERIFIED `Chat.cpp:900`). If the pointer is null or the string empty → the default.
- The format string comes from a DB row, so a bad row could have the wrong number of `{}`. `Acore::StringFormat`
  may throw `fmt::format_error` (VERIFY whether it already catches; read `src/common/Utilities/StringFormat.h`).
  If it does not catch, `Format` must: try the DB string, on `fmt::format_error` log
  `LOG_ERROR("module.morphdeck", ...)` once per id and fall back to the default. The server must never crash or
  drop a message because of an edited string row.
- `DefaultText` is the unit-testable part and lives in the header as a `constexpr` `switch` so the test does not
  need to link the world.

### 4.6 `morphdeck_config`

Options and defaults after M0 (M2 adds more):

| Key | Type | Default | Meaning |
|---|---|---|---|
| `MorphDeck.Enable` | bool | 1 | Master switch. When 0: hooks return early, player commands answer `TEXT_DISABLED`. |
| `MorphDeck.LoginMessage` | bool | 1 | Send `TEXT_LOGIN` on login. Text is now player-facing, so on is a safe default. |
| `MorphDeck.GroupBondRange` | float | 74.0 | Yards within which a tapped group member also bonds. 0 disables group bonding. |

`morphdeck.conf.dist`: document each key in the existing comment style, plus the env-var name for each
(SPEC-00 §8).

### 4.7 `morphdeck_player.cpp`

```cpp
class MorphdeckPlayerScript : public PlayerScript
{
public:
    MorphdeckPlayerScript() : PlayerScript("MorphdeckPlayerScript", {
        PLAYERHOOK_ON_LOGIN,
        PLAYERHOOK_ON_CREATURE_KILL,
        PLAYERHOOK_ON_CREATURE_KILLED_BY_PET,
        PLAYERHOOK_ON_DELETE_FROM_DB
    }) { }

    void OnPlayerLogin(Player* player) override;
    void OnPlayerCreatureKill(Player* killer, Creature* killed) override;
    void OnPlayerCreatureKilledByPet(Player* petOwner, Creature* killed) override;
    void OnPlayerDeleteFromDB(CharacterDatabaseTransaction trans, uint32 guid) override;
};
```

(Signatures VERIFIED in `PlayerScript.h:252,255,330,515`.)

**Superseded (current code):** bond credit no longer comes from the two `PlayerScript` kill hooks below. It comes
from `UnitScript::OnUnitDeath` (`UNITHOOK_ON_UNIT_DEATH`), which also fires when an NPC (a guard, another mob, an
environmental source) lands the final hit. Credit follows the creature's **tap**, not the final hit: the killer's
controlling player if the creature is tapped by them, otherwise the loot recipient
(`Creature::GetLootRecipient`), plus in-range members of the loot recipient group
(`Creature::GetLootRecipientGroup`); nothing if the core cleared the tap (`hasLootRecipient()` false, e.g. not
enough player damage). The rest of this section is the original M0 design, kept for history.

- `OnPlayerLogin`: if enabled → `BeginLoad`; if `LoginMessage` → `Send(player, TEXT_LOGIN)`.
- Both kill hooks call one static `HandleKill(Player* credited, Creature* killed)`:
  1. return if disabled, null, or `FindCardByCreature(killed->GetEntry()) == nullptr` (cheap early-out for every
     other kill in the world — this hook fires for all creature kills).
  2. Build the recipient list: `credited`, plus, if `credited->GetGroup()` and `GroupBondRange > 0`, every group
     member that is in world, alive or dead, on the same map, within `GroupBondRange` of `killed`, and for whom
     `killed->isTappedBy(member)` is true. VERIFY `Creature::isTappedBy(Player const*)` and the group-iteration
     idiom (`for (GroupReference* itr = group->GetFirstMember(); itr; itr = itr->next())`, `itr->GetSource()`)
     against a current core use, e.g. in `KillRewarder.cpp`. Do not store the pointers; use them in this call only.
  3. For each recipient: `BondCreature`; `Granted` → `Send(TEXT_BOND_NEW, def.name, cards.size(), DECK_CAPACITY,
     def.fragmentName)`; `AlreadyOwned` → `Send(TEXT_BOND_REPEAT, def.name)` **only to `credited`**, not to the
     rest of the group (avoids spam while farming).
- `OnPlayerDeleteFromDB`: `DB::AppendDeleteCharacter(trans, guid)`. Runs regardless of `Enable` (cleanup must not
  depend on the feature flag).
- `MorphdeckWorldScript` (`WORLDHOOK_ON_BEFORE_CONFIG_LOAD`) stays as is, calling the moved config class.

### 4.8 `morphdeck_commands.cpp` — D6

Command tree (VERIFIED: `ChatCommandBuilder(name, handler, uint32 securityLevel, Console)` and the existing
scripts pass `rbac::RBAC_PERM_*`; role linkage VERIFIED in `data/sql/base/db_auth/rbac_linked_permissions.sql`):

| Command | Permission | Role that has it | Console | Behaviour |
|---|---|---|---|---|
| `.morphdeck` / `.morphdeck status [name]` | `RBAC_PERM_COMMAND_SERVER_INFO` (725) | 199 Player | Yes | Self: from `PlayerData` (if `!loaded` → `TEXT_NOT_LOADED`). A `name` argument is honoured **only** if the invoker also has `RBAC_PERM_COMMAND_ADDITEM` (`handler->HasPermission(...)`) or is console; otherwise ignore the argument and show self. Offline target → async `LoadSummary` on the character DB queue; reply from its callback (SPEC-00 §4.1.5). Output `TEXT_STATUS`. |
| `.morphdeck grant <card> [name]` | `RBAC_PERM_COMMAND_ADDITEM` (488) | 197 Gamemaster | Yes | `<card>` is a card name matched case-insensitively against `CARD_DEFS` (so `purrli` keeps working). Only cards with `creatureEntry != 0` are grantable. No name in-game → self. Console without name → `TEXT_USAGE_NAME`, return false. Online target → `GrantCard(Player*)`; offline → `GrantCardOffline`. Output `TEXT_GRANT_OK` / `TEXT_GRANT_ALREADY`. |
| `.morphdeck reset [name]` | `RBAC_PERM_COMMAND_RESET` (710) | 196 Administrator | Yes | Same target resolution. Online → `ResetOnline`; offline → `ResetOffline`. Output `TEXT_RESET_OK`. Does not touch quest status; the help text says to use `.quest remove 900301` for that. |

- Name resolution: keep the existing `normalizePlayerName` + `sCharacterCache->GetCharacterGuidByName` +
  `ObjectAccessor::FindPlayerByName` sequence. The name is used only for those lookups and for echoing; it never
  reaches SQL.
- Remove the developer line "Visual rule: reuse AzerothCore/WoW models…" and the "Next milestone" console text.
- Every grant and reset logs `LOG_INFO("module.morphdeck", "{} by {} for {}", action, invoker, target)` where
  invoker is the GM's name or `console`.
- `db-world/2026_12_06_02_morphdeck_command_help.sql`: help rows in the world `command` table
  (`name`, `security`, `help`) for `morphdeck`, `morphdeck status`, `morphdeck grant`, `morphdeck reset`, with
  `security` 0 / 0 / 2 / 3. VERIFY how this core uses `command.security` (read
  `src/server/game/Chat/ChatCommands/ChatCommand.cpp`, the `LoadFromDB`/help-loading code): if the DB value
  overrides the compiled permission, these values are the enforcement and must match the table above; if it is
  help-only, they are documentation. Either way they must be consistent. Delete-then-insert by `name`.

## 5. Strings SQL

`db-world/2026_12_06_01_morphdeck_strings.sql`: one `DELETE FROM module_string WHERE module = 'mod-morphdeck' AND
id IN (1,...,11);` immediately followed by one multi-row `INSERT` with the texts of SPEC-00 §5 (IDs 1–11).
Escape `'` as `''`.

## 6. README and stale docs

- `modules/mod-morphdeck/README.md`: rewrite to describe the M0 state: commands with required account level,
  config keys, the "never edit applied SQL" rule, how to run `tools/lint.sh`, and a link to
  `docs/prod-readiness/ROADMAP.md`.
- `docs/attack-plan.md` and `design/morphdeck-azerothcore-data-model.md` contain an ID plan that is now wrong in
  places (spell IDs 900101+, quest 900301 is right, Warden 900003 is right). Add one line at the top of each:
  `> ID allocations and schema in this document are superseded by docs/prod-readiness/SPEC-00-conventions-and-ids.md.`
  Do not rewrite them.
- `demo/DEMO_SCRIPT.md`: remove the two table rows that re-seed/verify with `dist/sql/world/*`.

## 7. Unit tests (`modules/mod-morphdeck/tests/MorphdeckDefsTest.cpp`)

GoogleTest, includes only `morphdeck_defs.h` and `morphdeck_text.h`. Suite name `MorphdeckDefs` / `MorphdeckText`.

- Card ids are exactly 1..12, unique, in array order.
- `FindCardById(1)->creatureEntry == 900001`; `FindCardById(0) == nullptr`; `FindCardById(13) == nullptr`.
- `FindCardByCreature(900001)->cardId == CARD_PURRLI`; `FindCardByCreature(0) == nullptr` (regression guard for the
  eleven zero entries); `FindCardByCreature(6368) == nullptr`.
- Non-zero `creatureEntry` values are unique; non-zero `fragmentId` values are unique.
- Every `Text` enum value has a non-empty `DefaultText`.
- For each text id, the number of `{}` in `DefaultText` equals the expected count (table in the test), so a
  format-arity mistake is caught without a server.

## 8. What not to do

- Do not add a global `std::map<guid, state>` or a mutex.
- Do not add `OnPlayerUpdate` / `OnUpdate` ticking for anything.
- Do not add tables. Do not add `db-auth` SQL.
- Do not keep `GrantPurrli*` compatibility shims; the two callers are rewritten.
- Do not "fix" the frozen SQL files.

## 9. Verification

Static (always run; report output):

| Criterion | Check |
|---|---|
| M0-1 | `grep -rn "910001" --include='*.py' --include='*.yaml' --include='*.sql' --include='*.sh' --include='*.cpp' --include='*.h' .` → only the M0 cleanup SQL and `check_ids.py`'s retired list. |
| M0-2 | `ls data/sql/demozone dist/sql` → not found; cleanup SQL present. |
| M0-3 | `grep -n "CharacterDatabase" modules/mod-morphdeck/src/*` → only `morphdeck_db.cpp`; `grep -n "\.Query(" modules/mod-morphdeck/src/morphdeck_db.cpp` → only inside `Sync*` functions, each with the SPEC-00 §4.1.5 comment. Inspect every `{}`-formatted SQL call: all arguments integer-typed. |
| M0-4 | `grep -n "INSERT" modules/mod-morphdeck/src/morphdeck_db.cpp` → all `INSERT IGNORE`. |
| M0-5 | Read the command table; permissions as in §4.8. |
| M0-10 | `grep -rn "PSendSysMessage(\"" modules/mod-morphdeck/src` → none; lint grep for `PSendModuleSysMessage`. |
| M0-11 | `bash modules/mod-morphdeck/tools/lint.sh` exits 0. |
| M0-12 | Create a scratch file under `modules/mod-morphdeck/`, `git status --short` lists it, remove it. |
| M0-13 | `git diff --stat HEAD -- <four frozen files>` is empty (also inside `lint.sh`). |

Build checks (only with build authorisation; otherwise report "not run"):

1. Configure with `-DBUILD_TESTING=ON -DMODULES=static -DSCRIPTS=static`, build target `unit_tests`, run
   `./src/test/unit_tests --gtest_filter='Morphdeck*'` → all pass. This also proves the module compiles.
2. Docker: `docker compose build ac-db-import ac-worldserver && docker compose up -d`. Then:
   - M0-9(b): on the existing volume, `ac-db-import` exits 0; in `acore_characters`:
     `SHOW COLUMNS FROM character_morphdeck_cards` has no `card_name`; row counts of the three tables equal the
     counts taken before the upgrade; `SELECT name FROM updates WHERE name LIKE '2026_12_06%'` lists the new file.
   - M0-9(a): repeat with `DOCKER_VOL_DB` pointed at a fresh named volume → same schema, zero rows.
   - M0-2: `SELECT COUNT(*) FROM acore_world.creature_template WHERE entry IN (900000, 910001)` → 0;
     `... WHERE entry = 900001` → 1; `SELECT COUNT(*) FROM acore_world.creature WHERE id = 900001` → 3.
   - Console (attach to `ac-worldserver`): `morphdeck grant purrli <char>` twice → first `granted`, second
     `already owns`; `SELECT COUNT(*) FROM character_morphdeck_cards WHERE guid = <g>` → 1 and fragment
     `quantity` = 1 (not 2); `morphdeck reset <char>` → 0 rows; `morphdeck status <char>` prints `Deck 0/12`.
   - M0-7: create a throwaway character, grant, delete it with `character erase <name>`, rows gone.
3. In-game checks that need a client (M0-5 with a level-0 account, M0-6 with a hunter pet and a 2-player group)
   go into `docs/prod-readiness/PLAYTEST.md` as HUMAN steps; the agent reports them as not run.
