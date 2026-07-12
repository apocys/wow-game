# P2 Report — Purrli in the Live World (spawns + kill→grant wiring)

**Date:** 2026-07-12 12:03 CEST
**Scope:** P2 of the MorphDeck mission — Purrli as a real, killable level-5 creature in the running AzerothCore world, with the kill→grant hook verified in the live binary.
**Stack:** docker `ac-database` (mysql 8.4), `ac-worldserver` / `ac-authserver` (`acore/ac-wotlk-*:master`, rev `44ffd6132ae2+ 2026-07-11`).

## 1. What was already there (reuse-first)

`modules/mod-morphdeck/` already contained (from M2/M3):

- `creature_template` 900001 "Purrli / Wind Curl Cat" — but **level 1, HealthModifier 0.05** (near-critter), single spawn.
- Kill hook **compiled into the running worldserver image**: `MorphdeckPlayerScript::OnPlayerCreatureKill` (`src/morphdeck_player.cpp`) filters `killed->GetEntry() == 900001` and calls `MorphDeck::GrantPurrli(killer)` → card `Purrli` + fragment `Wind Curl` + placeholder spell learn. Console command `morphdeck grant purrli <char>` shares the same core (`GrantPurrliByGuid`).
- Character DB tables `character_morphdeck_{state,cards,fragments}` present in `acore_characters`.

No auth or asset work was redone.

## 2. SQL applied (new in P2)

File: `modules/mod-morphdeck/data/sql/db-world/2026_07_12_00_morphdeck_purrli_level5.sql`

- `UPDATE creature_template SET minlevel=5, maxlevel=5, HealthModifier=1.0, DamageModifier=0.5, ExperienceModifier=1 WHERE entry=900001;`
  → ~102 HP (`creature_classlevelstats` class 1 / level 5 `basehp0` = 102): killable in a few hits by a fresh character, hits softly back.
- Removed stale spawn guid 900001 (from an earlier manual apply that had `areaId=87` / no comment).
- Three spawns around **Northshire Abbey (map 0, zone 12, area 9)** — the human start location, reachable on foot within seconds of character creation:

| guid | x | y | z | comment |
|---|---|---|---|---|
| 9000001 | -8949.95 | -132.49 | 83.53 | Abbey front |
| 9000002 | -8918.53 | -136.21 | 82.34 | Side path |
| 9000003 | -8967.42 | -158.88 | 82.13 | Vineyard slope |

Applied with: `docker exec -i ac-database mysql -uroot -p… acore_world < …level5.sql`

## 3. DB verification (post-apply)

```
mysql> SELECT entry,name,minlevel,maxlevel,HealthModifier,DamageModifier FROM acore_world.creature_template WHERE entry=900001;
900001  Purrli  5  5  1  0.5

mysql> SELECT guid,id,zoneId,areaId,position_x,position_y,curhealth,Comment FROM acore_world.creature WHERE id=900001;
9000001  900001  12  9  -8949.95  -132.49  102  MorphDeck P2 spawn A: Purrli / Wind Curl Cat (Northshire Abbey front)
9000002  900001  12  9  -8918.53  -136.21  102  MorphDeck P2 spawn B: Purrli / Wind Curl Cat (Northshire side path)
9000003  900001  12  9  -8967.42  -158.88  102  MorphDeck P2 spawn C: Purrli / Wind Curl Cat (vineyard slope)
```

## 4. Live server verification (after `docker restart ac-worldserver`)

Startup log: `>> Loaded 150982 Creatures in 296 ms` — no errors referencing 900001/900000x guids in `env/dist/logs/Server.log` (a bad spawn would log "creature (guid: N) with non-existing creature entry"). Worldserver reached `ready...`; port 8085 open.

Worldserver console (`docker attach ac-worldserver`):

```
AC> lookup creature Purrli
AC> 900001 - Purrli
AC> morphdeck status
AC> MorphDeck status: module loaded. Use in-game .morphdeck status for character deck state.
Next milestone: spawn/kill Purrli entry 900001 -> Deck 1/12 -> Wind Curl.
```

The `morphdeck` command answering proves `mod-morphdeck` (including the kill hook, same translation unit set) is compiled into the **running** binary.

## 5. Grant wiring status

- **Hook exists & is live:** `PLAYERHOOK_ON_CREATURE_KILL` → entry check 900001 → `GrantPurrli` (card + fragment + Wind Curl placeholder spell 6495) with chat feedback and idempotent "already recorded" branch.
- **Grant core re-proven post-restart:** cleared Morphhero's rows, then via console:

```
AC> morphdeck grant purrli Morphhero
AC> MorphDeck: Purrli granted to Morphhero (guid 1). Deck 1/12. Wind Curl fragment unlocked.

mysql> SELECT * FROM acore_characters.character_morphdeck_cards;
1  1  900001  Purrli  2026-07-12 10:02:53
mysql> SELECT * FROM acore_characters.character_morphdeck_fragments;
1  900101  Wind Curl  1  2026-07-12 10:02:53
```

`GrantPurrliByGuid` (console path) and `GrantPurrli(Player*)` (kill-hook path) share the same `EnsurePlayerStateByGuid` + `GrantCardAndFragment` core; the kill hook adds only the online spell-learn side effect. See also `docs/morphdeck/evidence-client-grant.md`.

- **Remaining for full end-to-end:** an actual in-client kill of a Purrli spawn by a logged-in character (P3/demo step — requires the WoWee client session; auth gate already PASSED per `docs/demo/wowee-mac-report.md`).

## 6. Deliverables

- SQL: `modules/mod-morphdeck/data/sql/db-world/2026_07_12_00_morphdeck_purrli_level5.sql` (applied to live `acore_world`).
- This report: `docs/demo/p2-purrli-world-report.md`.
