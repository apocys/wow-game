# SPEC-M1 — First Thorn loop

Prerequisites: M0 done; `SPEC-00-conventions-and-ids.md`. Closes D2 (replacement).

Canonical loop being ported (from `apocys/morphdeck`, branch `jarvis/rpg-prototype`,
`godot/morphdeck-godot/scripts/morphdeck_state.gd`): talk to **Warden Bramblewick** → accept **First Thorn** →
defeat **Thornback** → loot **Bramble Plate** → return → Warden forges **Leaf Charm** (ward 5 / edge 4: gear that
matters on both defence and offence).

## 1. Design decisions

1. **Entirely data-driven. No C++ in M1.** Quest accept, kill, quest-only loot, turn-in, item consumption and
   reward are all stock quest mechanics. The "forge" is the turn-in: the plate is a required item, so the core
   consumes it, and the reward text narrates the forging. (M2 adds a `ScriptName` to the Warden for the deck UI.)
2. **Purrli is not part of this quest.** No kill-credit, no objective. Bonding Purrli is not gated on the quest
   and the quest is not gated on Purrli: the canonical order puts the quest first, but the live realm already has
   bonded characters, and a hard gate adds a failure mode for no gain.
3. **Both factions.** The same NPC/creature templates are spawned in Northshire Valley (map 0) and Valley of
   Trials (map 1). `AllowableRaces = 0`. Other starting zones are not covered; those players walk. This is a
   deliberate limit of the slice.
4. **Thornback is neutral (yellow)**, faction 32 — the same faction as the stock Northshire *Diseased Young Wolf*
   (VERIFIED `creature_template` 299). A hostile mob dropped into a level-1 start area would kill new players who
   never opted into MorphDeck.
5. **Warden is faction 35** (friendly to all, as the old demozone row had), unattackable by either side.
6. **Displays are stock** (VERIFIED present in `data/sql/base/db_world/creature_model_info.sql` and used by stock
   creatures):
   - Warden Bramblewick → display **3033** (stock *Timberling* 2022: a small walking bark-and-leaf creature — the
     closest stock match to `dist/previews/warden_bramblewick.png`), `DisplayScale 1.3`.
   - Thornback → display **389** (stock *Thistle Boar* 1985), `DisplayScale 1.15`.
7. **Item icons are stock** `displayid` values taken from stock items (VERIFIED rows in base `item_template`):
   Bramble Plate → **9158** (item 5853 *Intact Silithid Carapace*); Leaf Charm → **18088** (item 765 *Silverleaf*).
8. **Leaf Charm is a pure-stat trinket**, no spell. Stats cannot fail to exist on a stock client, and any class
   benefits: Stamina (ward), Attack Power and Spell Power (edge).
9. One quest, not repeatable, level 1–any.

## 2. Files

Create:

```
modules/mod-morphdeck/data/sql/db-world/2026_12_07_00_morphdeck_first_thorn.sql
modules/mod-morphdeck/data/sql/db-world/2026_12_07_01_morphdeck_slice_spawns.sql
```

Modify: `modules/mod-morphdeck/tools/check_ids.py` allow-list (already contains these if written from SPEC-00 §2),
`modules/mod-morphdeck/README.md` (content section), `modules/mod-morphdeck/src/morphdeck_defs.h` (add the
constants below; they are unused until M2 but belong in the single ID header).

```cpp
constexpr uint32 NPC_THORNBACK = 900002;
constexpr uint32 NPC_WARDEN = 900003;
constexpr uint32 ITEM_BRAMBLE_PLATE = 900201;
constexpr uint32 ITEM_LEAF_CHARM = 900202;
constexpr uint32 QUEST_FIRST_THORN = 900301;
constexpr uint32 GOSSIP_WARDEN_MENU = 900400;
constexpr uint32 NPC_TEXT_WARDEN_GREETING = 900400;
```

All `INSERT`s follow SPEC-00 §3.3: named columns, only non-default columns, `DELETE` on the line directly above.
Column names below were read from `data/sql/base/db_world/*.sql`; reconcile each table against
`data/sql/updates/db_world` `ALTER`s before writing (SPEC-00 §3.3).

## 3. `2026_12_07_00_morphdeck_first_thorn.sql` — templates

### 3.1 Creatures

`creature_template` (delete both entries, then insert). Use the frozen Purrli insert
(`2026_07_10_01_morphdeck_purrli_world.sql`) as the column-order reference for the current schema, but list only
these columns:

| Column | Thornback 900002 | Warden 900003 |
|---|---|---|
| `entry` | 900002 | 900003 |
| `name` | `Thornback` | `Warden Bramblewick` |
| `subname` | `NULL` | `Sky Nursery Warden` |
| `gossip_menu_id` | 0 | 900400 |
| `minlevel` / `maxlevel` | 3 / 4 | 12 / 12 |
| `faction` | 32 | 35 |
| `npcflag` | 0 | 3 (gossip + questgiver) |
| `speed_walk` / `speed_run` | 1 / 0.85714 | 1 / 1.14286 |
| `detection_range` | 10 | 18 |
| `DamageModifier` | 0.8 | 1 |
| `BaseAttackTime` / `RangeAttackTime` | 2000 / 2000 | 2000 / 2000 |
| `BaseVariance` / `RangeVariance` | 1 / 1 | 1 / 1 |
| `unit_class` | 1 | 1 |
| `unit_flags` | 0 | 2 (`UNIT_FLAG_NON_ATTACKABLE`) |
| `unit_flags2` | 2048 | 2048 |
| `family` | 5 (boar) | 0 |
| `type` | 1 (beast) | 7 (humanoid) |
| `lootid` | 900002 | 0 |
| `AIName` | `''` | `''` |
| `MovementType` | 1 | 0 |
| `HoverHeight` | 1 | 1 |
| `HealthModifier` | 1.4 | 3 |
| `ManaModifier` / `ArmorModifier` / `ExperienceModifier` | 1 / 1 / 1 | 1 / 1 / 1 |
| `RegenHealth` | 1 | 1 |
| `flags_extra` | 0 | 2 (`CREATURE_FLAG_EXTRA_CIVILIAN`) |
| `ScriptName` | `''` | `''` (M2 sets `npc_morphdeck_warden`) |
| `VerifiedBuild` | 0 | 0 |

`VerifiedBuild` is 0 on purpose: these are custom rows, not sniffed.
VERIFY the numeric values of `UNIT_FLAG_NON_ATTACKABLE` (expected `0x2`) and `CREATURE_FLAG_EXTRA_CIVILIAN`
(expected `0x2`) in `src/server/game/Entities/Unit/UnitDefines.h` / `CreatureData.h`.

`creature_template_model` (delete by `CreatureID IN (900002, 900003)`):

```
(900002, 0, 389,  1.15, 1, 0)
(900003, 0, 3033, 1.3,  1, 0)
```

`creature_template_addon` — none needed; do not insert.

Thornback has no SmartAI in M1: a plain melee beast is the faithful minimum. (The Godot telegraph/leash/dodge
behaviour is action-combat feel that tab-target cannot reproduce; not ported.)

### 3.2 Items

`item_template` (delete `entry IN (900201, 900202)`, insert). `StatsCount` no longer exists.

| Column | Bramble Plate 900201 | Leaf Charm 900202 |
|---|---|---|
| `class` / `subclass` | 12 / 0 (quest) | 4 / 0 (armor, misc) |
| `SoundOverrideSubclass` | -1 | -1 |
| `name` | `Bramble Plate` | `Leaf Charm` |
| `displayid` | 9158 | 18088 |
| `Quality` | 1 | 2 |
| `BuyCount` | 1 | 1 |
| `BuyPrice` / `SellPrice` | 0 / 0 | 0 / 0 |
| `InventoryType` | 0 | 12 (trinket) |
| `AllowableClass` / `AllowableRace` | -1 / -1 | -1 / -1 |
| `ItemLevel` / `RequiredLevel` | 5 / 0 | 10 / 1 |
| `maxcount` | 1 | 1 |
| `stackable` | 1 | 1 |
| `stat_type1` / `stat_value1` | — | 7 (Stamina) / 3 |
| `stat_type2` / `stat_value2` | — | 38 (Attack Power) / 8 |
| `stat_type3` / `stat_value3` | — | 45 (Spell Power) / 5 |
| `bonding` | 4 (quest item) | 1 (bind on pickup) |
| `description` | `A thorned plate shed by a Thornback. Warden Bramblewick can work it.` | `Bramble and breath, woven by the Warden. The Sky Nursery keeps its debts.` |
| `Material` | 5 | 4 |
| `VerifiedBuild` | 0 | 0 |

VERIFY the stat-type numbers against `ItemModType` in `src/server/game/Entities/Item/ItemTemplate.h`
(`ITEM_MOD_STAMINA = 7`, `ITEM_MOD_ATTACK_POWER = 38`, `ITEM_MOD_SPELL_POWER = 45`), and that the stock rows for
items 5853 and 765 still carry `displayid` 9158 and 18088.

### 3.3 Loot

`creature_loot_template` (delete `Entry = 900002`, insert):

```
(`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
(900002, 900201, 0, 100, 1, 1, 0, 1, 1, 'Thornback - Bramble Plate (quest 900301)')
```

`QuestRequired = 1` makes the plate drop only for a player who has quest 900301 active and still needs the item;
with `maxcount 1` nobody can farm plates.

### 3.4 Quest

`quest_template` (delete `ID = 900301`, insert):

| Column | Value |
|---|---|
| `ID` | 900301 |
| `QuestType` | 2 |
| `QuestLevel` | 4 |
| `MinLevel` | 1 |
| `QuestSortID` | 0 |
| `QuestInfoID` | 0 |
| `RewardXPDifficulty` | 3 |
| `RewardMoney` | 150 |
| `Flags` | 8 (`QUEST_FLAGS_SHARABLE`) |
| `RewardItem1` / `RewardAmount1` | 900202 / 1 |
| `AllowableRaces` | 0 |
| `LogTitle` | `First Thorn` |
| `LogDescription` | `Defeat a Thornback and bring its Bramble Plate to Warden Bramblewick.` |
| `QuestDescription` | `The nursery isn't safe today. A Thornback slipped past the wards - will you cut it down for me?$B$BFind the Thornback in the meadow, best it, and bring its shed plate back to me.` |
| `QuestCompletionLog` | `Return to Warden Bramblewick.` |
| `RequiredItemId1` / `RequiredItemCount1` | 900201 / 1 |
| `VerifiedBuild` | 0 |

Quest text is the canonical `QUEST_STORY` wording. VERIFY `QUEST_FLAGS_SHARABLE == 8` in `QuestDef.h`.
`QuestSortID 0` is deliberate: the quest exists in two zones.

`quest_template_addon` (delete `ID = 900301`, insert `(ID) VALUES (900301)` plus any column that has no default —
check the current definition; the old demozone file inserted `MaxLevel, AllowableClasses, PrevQuestID,
NextQuestID, ExclusiveGroup` as zeros).

`quest_request_items` (delete/insert `ID = 900301`):
`CompletionText` = `You have the plate - I can smell the bramble on it. Come, let me make it worth your while.`
`EmoteOnComplete` 1, `EmoteOnIncomplete` 1. (Shown when the player returns; while the plate is missing the core
shows the same text with the Complete button greyed — acceptable.)

`quest_offer_reward` (delete/insert `ID = 900301`):
`RewardText` = `The Warden presses the plate between bark-rough palms; the thorns soften, curl, and knit into a leaf.$B$BFine work. Wear this Leaf Charm; the Sky Nursery keeps its debts to those who keep it whole.`
`Emote1` 1.

`creature_queststarter` and `creature_questender`: delete `WHERE quest = 900301`, insert `(900003, 900301)` in
each.

### 3.5 Gossip

`npc_text` (delete/insert `ID = 900400`): `text0_0` = `text0_1` =
`The Sky Nursery remembers every creature that ever curled up in it. Stay a while, little Mote.`,
`BroadcastTextID0` 0, `lang0` 0, `Probability0` 1.

`gossip_menu` (delete `MenuID = 900400`, insert `(900400, 900400)`).

No `gossip_menu_option` rows in M1. With `npcflag` 3 and a gossip menu, the core shows the greeting with the quest
listed beneath it.

## 4. `2026_12_07_01_morphdeck_slice_spawns.sql` — spawns

One `DELETE FROM creature WHERE guid IN (...)` listing exactly the new guids, followed by one multi-row `INSERT`.
Columns: `guid, id, map, zoneId, areaId, spawnMask, phaseMask, equipment_id, position_x, position_y, position_z,
orientation, spawntimesecs, wander_distance, MovementType, Comment` (others default; `curhealth` is recomputed on
load — VERIFY by checking that the column has a default; if not, add `curhealth 1`).

Coordinates are derived from stock spawn rows in `data/sql/base/db_world/creature.sql` (quoted so the derivation
is reproducible). Common values: `zoneId 0, areaId 0, spawnMask 1, phaseMask 1, equipment_id 0`.

Northshire Valley, map 0. Anchors: Deputy Willem guid 79942 `(-8947.64, -132.319, 83.7199)`; Young Wolf guids
79936, 79937, 79957, 79941, 79959.

| guid | id | x | y | z | o | respawn | wander | Move | Note |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 9000020 | 900003 | -8944.50 | -137.20 | 83.65 | 3.33 | 60 | 0 | 0 | Warden, ~6 yd from Deputy Willem |
| 9000030 | 900002 | -8967.20 | -84.60 | 87.20 | 3.97 | 90 | 6 | 1 | wolf 79936 + (3, 3) |
| 9000031 | 900002 | -8949.10 | -80.90 | 88.40 | 5.93 | 90 | 6 | 1 | wolf 79937 + (3, 3) |
| 9000032 | 900002 | -8915.70 | -70.90 | 88.40 | 5.72 | 90 | 6 | 1 | wolf 79957 + (3, 3) |
| 9000033 | 900002 | -8916.30 | -49.70 | 88.00 | 0.30 | 90 | 6 | 1 | wolf 79941 + (3, 3) |
| 9000034 | 900002 | -8884.00 | -82.50 | 85.40 | 1.99 | 90 | 6 | 1 | wolf 79959 + (3, 3) |

Valley of Trials, map 1. Anchors: Kaltunk guid 3442 `(-610.073, -4253.52, 39.0393)`; Mottled Boar guids 4688,
4689, 4690, 4691, 6633.

| guid | id | x | y | z | o | respawn | wander | Move | Note |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 9000021 | 900003 | -606.00 | -4249.50 | 39.10 | 3.28 | 60 | 0 | 0 | Warden, ~6 yd from Kaltunk |
| 9000035 | 900002 | -672.70 | -4347.40 | 44.70 | 0.50 | 90 | 6 | 1 | boar 4688 + (3, 3) |
| 9000036 | 900002 | -546.20 | -4418.30 | 42.20 | 5.21 | 90 | 6 | 1 | boar 4689 + (3, 3) |
| 9000037 | 900002 | -482.50 | -4378.50 | 48.40 | 4.28 | 90 | 6 | 1 | boar 4690 + (3, 3) |
| 9000038 | 900002 | -677.90 | -4281.80 | 40.10 | 1.85 | 90 | 6 | 1 | boar 4691 + (3, 3) |
| 9000039 | 900002 | -449.90 | -4419.00 | 50.50 | 4.97 | 90 | 6 | 1 | boar 6633 + (3, 3) |
| 9000004 | 900001 | -614.00 | -4257.50 | 39.10 | 0.00 | 60 | 5 | 1 | Purrli, near Kaltunk |
| 9000005 | 900001 | -683.90 | -4287.80 | 40.10 | 2.40 | 60 | 5 | 1 | Purrli, boar 4691 + (-3, -3) |
| 9000006 | 900001 | -669.70 | -4353.40 | 44.70 | 1.10 | 60 | 8 | 1 | Purrli, boar 4688 + (6, -3) |

`Comment` for each: `MorphDeck M1: <name> (<place>)`.

The Northshire Purrli spawns 9000001–9000003 are owned by the frozen file and are not touched.

Known risk (ROADMAP §5): Z values for the two stationary Wardens are estimates on visibly flat ground next to a
stock NPC. Wandering creatures re-seat on the ground when they move.

## 5. What not to do

- No C++ in M1. No SmartAI. No `conditions` rows. No new strings.
- Do not make Thornback a card (it is not one of the twelve; it yields gear, not a bond).
- Do not reuse IDs 900000 or 900002-the-quest. (Creature 900002 *Thornback* and the retired *quest* 900002 are
  different tables; the cleanup SQL from M0 runs first by filename order.)
- Do not add the Purrli kill as a quest objective.

## 6. Verification

Static:

- `bash modules/mod-morphdeck/tools/lint.sh` exits 0 (covers M1-6 display/icon existence via `check_ids.py`, and
  M1-7 lint).
- M1-4: `grep -n "900001" modules/mod-morphdeck/data/sql/db-world/2026_12_07_00_morphdeck_first_thorn.sql` →
  no match.
- Each `VERIFY` item in §3 resolved and noted in the implementer's report with the file/line that confirmed it.

Build/stack checks (only with authorisation; else "not run"):

1. Rebuild `ac-db-import`, run it: exits 0. Run it a second time: exits 0 and applies nothing.
2. M1-7 idempotency: pipe both M1 files through the mysql client twice by hand against `acore_world`; row counts
   below are identical after each run.
3. Assertions (all in `acore_world`):

   ```sql
   SELECT COUNT(*) FROM creature_template WHERE entry IN (900002, 900003);                 -- 2
   SELECT COUNT(*) FROM creature WHERE id = 900002;                                        -- 10
   SELECT COUNT(*) FROM creature WHERE id = 900003;                                        -- 2
   SELECT COUNT(*) FROM creature WHERE id = 900001;                                        -- 6
   SELECT COUNT(*) FROM item_template WHERE entry IN (900201, 900202);                     -- 2
   SELECT RequiredItemId1, RewardItem1 FROM quest_template WHERE ID = 900301;              -- 900201, 900202
   SELECT COUNT(*) FROM creature_queststarter WHERE id = 900003 AND quest = 900301;        -- 1
   SELECT COUNT(*) FROM creature_questender WHERE id = 900003 AND quest = 900301;          -- 1
   SELECT Chance, QuestRequired FROM creature_loot_template WHERE Entry = 900002;          -- 100, 1
   ```

   These go verbatim into `deploy/smoke.sh` in M3.
4. Worldserver start-up log (`docker logs ac-worldserver`): no line containing `900002`, `900003`, `900201`,
   `900202`, `900301` or `900400` at error level. The core validates templates, loot, quests and gossip on load
   and reports bad references there; a clean load is the strongest server-side evidence available without a
   client.
5. Console sanity without a client: `lookup creature Thornback`, `lookup item Leaf Charm`,
   `lookup quest First Thorn` each return the row.

HUMAN (append to `docs/prod-readiness/PLAYTEST.md`): M1-1, M1-2, M1-3, M1-5 in a real client on both factions;
confirm the Warden stands on the ground at both sites. If a position is wrong: stand at the right spot as GM,
`.gps`, and report the coordinates; the fix is a **new** SQL file that updates the row by guid
(`UPDATE creature SET position_x = ..., position_y = ..., position_z = ... WHERE guid = ...`), not an edit of the
applied file and not `.npc move` on its own (which changes only the live DB and would diverge from the repo).
