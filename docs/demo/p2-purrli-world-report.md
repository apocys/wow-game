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

## 7. In-world client kill — grant fired end-to-end (2026-07-12 13:20 CEST)

The "remaining for full end-to-end" step from §5 is now done. WoWee's headless
`world_entry_probe` gained a `--kill` mode (WoWee commit `035c5657`, on top of
`a873b38f`): after `SMSG_LOGIN_VERIFY_WORLD` it parses
`SMSG_UPDATE_OBJECT` / `SMSG_COMPRESSED_UPDATE_OBJECT` CREATE blocks for
`OBJECT_FIELD_ENTRY == 900001`, picks the nearest Purrli, then sends
`MSG_MOVE_SET_FACING` + `CMSG_SET_SELECTION` + `CMSG_ATTACKSWING` from the
real, authenticated client session (RC4-encrypted WorldSocket, answers
`SMSG_TIME_SYNC_REQ`). The kill is confirmed by three independent signals:
`SMSG_ATTACKERSTATEUPDATE` overkill, `SMSG_PARTYKILLLOG`, and the target's
`UNIT_FIELD_HEALTH` VALUES update reaching 0.

### Staging (reproducible)

```sql
-- cleared grant state
DELETE FROM acore_characters.character_morphdeck_cards WHERE guid=1;
DELETE FROM acore_characters.character_morphdeck_fragments WHERE guid=1;
-- fast-kill staging: spawn 9000001 sits at Morphhero's exact coords; 1 HP, no wander
UPDATE acore_world.creature_template SET RegenHealth=0 WHERE entry=900001;
UPDATE acore_world.creature SET curhealth=1, MovementType=0, wander_distance=0 WHERE guid=9000001;
-- worldserver restarted to reload spawn state (all staging reverted after the run)
```

Morphhero is a plain level-1 Warrior (no GM flags); the melee swing dealt
3 damage — the HP staging only shortens the fight, the damage and death come
from the client session's auto-attack.

### Probe log (verbatim)

```
$ WOWEE_NET_ASYNC_PUMP=0 ./build/bin/world_entry_probe 127.0.0.1 3724 WOWEEPROBE '<password>' Morphhero --kill --kill-timeout-ms 40000
AUTH Proof SUCCESS session_key_bytes=40
REALM PASS name='AzerothCore' address='127.0.0.1:8085' id=1 count=1
WORLD CHALLENGE server_seed=0x86c6c08b
WORLDAUTH PASS SMSG_AUTH_RESPONSE success
CHAR name='Morphhero' guid=1 map=0 pos=-8949.95,-132.493,83.5312
CHARENUM PASS found='Morphhero' guid=1
LOGIN PASS CMSG_PLAYER_LOGIN sent guid=1
VERIFY_WORLD PASS map=0 pos=-8949.95,-132.493,83.5312 orientation=0
IN-WORLD, kill mode: hunting entry 900001...
MORPHDECK CHAT: MorphDeck|r: module loaded. Use .morphdeck status
PURRLI FOUND guid=0xf1300dbba1000787 pos=-8920.37,-135.727,80.6096 hp=102
PURRLI FOUND guid=0xf1300dbba1000786 pos=-8949.95,-132.49,83.53 hp=1
PURRLI FOUND guid=0xf1300dbba1000788 pos=-8970.53,-157.607,81.0122 hp=102
TARGET SELECTED guid=0xf1300dbba1000786 dist=0.00322167 hp=1
CMSG_SET_SELECTION sent target=0xf1300dbba1000786
CMSG_ATTACKSWING sent target=0xf1300dbba1000786
SMSG_ATTACKSTART received
ATTACKERSTATEUPDATE attacker=0x1 target=0xf1300dbba1000786 dmg=3 overkill=2
KILLING BLOW dealt by player session (overkill=2)
PARTYKILLLOG killer=0x1 victim=0xf1300dbba1000786
MORPHDECK CHAT: MorphDeck|r: Purrli bonded. Deck 1/12. Wind Curl fragment unlocked.
TARGET HP UPDATE guid=0xf1300dbba1000786 hp=0
TARGET DEAD (UNIT_FIELD_HEALTH=0)
VERDICT realm=PASS worldauth=PASS charenum=PASS login=PASS verify-world=PASS purrli-found=PASS kill=PASS kill-log=PASS grant-chat=PASS
```

All three DB spawns were seen in the update stream; the co-located one
(`0x…786` = low guid matching spawn 9000001 at -8949.95,-132.49,83.53) was
selected at distance 0.003.

### DB before/after

Before (cleared): `character_morphdeck_cards` guid=1 → 0 rows,
`character_morphdeck_fragments` guid=1 → 0 rows.

After the kill (written by `OnPlayerCreatureKill` → `GrantPurrli`):

```
mysql> SELECT * FROM acore_characters.character_morphdeck_cards WHERE guid=1;
1  1  900001  Purrli  2026-07-12 11:20:38
mysql> SELECT * FROM acore_characters.character_morphdeck_fragments WHERE guid=1;
1  900101  Wind Curl  1  2026-07-12 11:20:38
```

Timestamps (UTC) match the 13:20 CEST kill. The grant chat line
(`MorphDeck: Purrli bonded. Deck 1/12. Wind Curl fragment unlocked.`) is the
kill-hook branch of `morphdeck_player.cpp` — the console `morphdeck grant`
path prints a different message ("granted to …"), so this grant demonstrably
came from the player kill hook.

**P2 verdict: purrli-found PASS · client-session kill PASS · GrantPurrli fired PASS.**

### Re-verification run (13:28 CEST, fresh worldserver restart)

Independent second run to confirm reproducibility: cleared Morphhero's
`character_morphdeck_{cards,fragments,state}` rows, restarted `ac-worldserver`
(spawns respawned with new dynamic low-guids `0xbc8–0xbca`), then re-ran the
same probe binary:

```
PURRLI FOUND guid=0xf1300dbba1000bc8 pos=-8949.95,-132.493,83.5312 hp=2
TARGET SELECTED guid=0xf1300dbba1000bc8 dist=0 hp=2
ATTACKERSTATEUPDATE attacker=0x1 target=0xf1300dbba1000bc8 dmg=5 overkill=3
PARTYKILLLOG killer=0x1 victim=0xf1300dbba1000bc8
MORPHDECK CHAT: MorphDeck|r: Purrli bonded. Deck 1/12. Wind Curl fragment unlocked.
TARGET DEAD (UNIT_FIELD_HEALTH=0)
VERDICT realm=PASS worldauth=PASS charenum=PASS login=PASS verify-world=PASS purrli-found=PASS kill=PASS kill-log=PASS grant-chat=PASS
```

DB after (fresh grant, written by the kill hook at 11:28:01 UTC = 13:28 CEST):

```
mysql> SELECT * FROM acore_characters.character_morphdeck_cards WHERE guid=1;
1  1  900001  Purrli  2026-07-12 11:28:01
mysql> SELECT * FROM acore_characters.character_morphdeck_fragments WHERE guid=1;
1  900101  Wind Curl  1  2026-07-12 11:28:01
```

Same verdict end-to-end on a second cold run — the pipeline is deterministic.
All fast-kill staging (HealthModifier 0.01, RegenHealth 0, spawn A pinned to
player coords with MovementType 0) was reverted afterwards to the canonical
values from `2026_07_12_00_morphdeck_purrli_level5.sql` (HealthModifier 1.0,
RegenHealth 1, spawn A at -8949.95/-132.49 wander 5).
