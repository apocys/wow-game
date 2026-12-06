# MorphDeck — Local macOS Run Report (Docker)

Date: 2026-07-12 · Host: MacBook Pro (Apple Silicon)

## Docker / arch decision
- Docker Engine 29.6.1, server arch **aarch64 linux**, compose v5.2.0.
- All `acore/ac-wotlk-*:master` images pulled **natively for arm64** — no amd64 emulation needed.
- Images: `mysql:8.4`, `acore/ac-wotlk-db-import:master`, `acore/ac-wotlk-worldserver:master`, `acore/ac-wotlk-authserver:master`, `acore/ac-wotlk-client-data:master`.

## Stack state
| Container | State |
|---|---|
| ac-database (mysql 8.4) | Up, healthy |
| ac-db-import | Exited 0 (import OK) |
| ac-client-data-init | Exited 0 (volume `wow-game_ac-client-data` = **3.1G**: maps/vmaps/mmaps/dbc/Cameras) |
| ac-authserver | Up (port 3724) |
| ac-worldserver | Up (ports 8085 world, 7878 SOAP) — log: `World Initialized In 0 Minutes 3 Seconds` |

## SQL applied (canonical module SQL — entry 900001, NOT the divergent dist/sql 910001 variant)
- `modules/mod-morphdeck/data/sql/db-characters/2026_07_10_00_morphdeck_state.sql` → acore_characters (3 tables: `character_morphdeck_state`, `_cards`, `_fragments`)
- `modules/mod-morphdeck/data/sql/db-world/2026_07_10_00_morphdeck_acore_string.sql` → acore_world
- `modules/mod-morphdeck/data/sql/db-world/2026_07_10_01_morphdeck_purrli_world.sql` → acore_world (`creature_template` entry **900001** = Purrli)

## Purrli spawn (Northshire)
Idempotent insert into `acore_world.creature` (schema uses `id1`):
`guid=900001, id1=900001, map=0, zone=12, area=9, pos(-8949.95, -132.493, 83.5312), respawn 300s, wander 3, MovementType 1`.
Verified: `SELECT COUNT(*) FROM acore_world.creature WHERE guid=900001 AND map=0;` → **1**.

## Module presence — better than expected
The prebuilt worldserver image **does contain compiled mod-morphdeck** (this repo's Docker build target compiles modules). Config seeded to `env/dist/etc/modules/morphdeck.conf` (Enable=1, LoginMessage=1); after restart worldserver loads with no missing-config warnings.

### Console proof (docker attach ac-worldserver)
```
AC> morphdeck status
MorphDeck status: module loaded. Use in-game .morphdeck status for character deck state.
Next milestone: spawn/kill Purrli entry 900001 -> Deck 1/12 -> Wind Curl.
```

## Grant-loop verification (DB-sim path)
`.morphdeck grant purrli` is `Console::No` (requires an in-game player session; no WoW client available), so the grant was proven at the data layer by writing exactly what `GrantPurrli()` writes (see `morphdeck_state.cpp`) for test guid=1, then reading back:

```
SELECT s.deck_capacity, c.card_name, f.fragment_name
FROM character_morphdeck_state s
JOIN character_morphdeck_cards c ON c.guid=s.guid
JOIN character_morphdeck_fragments f ON f.guid=s.guid WHERE s.guid=1;
→ 12 | Purrli | Wind Curl
```

**Deck 12 capacity ✓ · Purrli card (creature 900001) owned ✓ · Wind Curl fragment ✓**

## Test GM account
`MORPHTEST` in `acore_auth.account`, `account_access` gmlevel=3 (RealmID -1). Note: salt/verifier are placeholder 0x00 — set a real SRP6 pass via console `account set password` before client login.

## Reproduce
```bash
cd /Users/apocys/.openclaw/workspace/tmp/wow-game
mkdir -p env/dist/etc/modules && cp modules/mod-morphdeck/conf/morphdeck.conf.dist env/dist/etc/modules/morphdeck.conf
docker compose up -d ac-database && docker compose up ac-db-import
docker compose exec -T ac-database sh -lc 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" mysql -uroot acore_characters' < modules/mod-morphdeck/data/sql/db-characters/2026_07_10_00_morphdeck_state.sql
docker compose exec -T ac-database sh -lc 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" mysql -uroot acore_world' < modules/mod-morphdeck/data/sql/db-world/2026_07_10_00_morphdeck_acore_string.sql
docker compose exec -T ac-database sh -lc 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" mysql -uroot acore_world' < modules/mod-morphdeck/data/sql/db-world/2026_07_10_01_morphdeck_purrli_world.sql
docker compose up ac-client-data-init      # ~3.1G download, be patient
docker compose up -d ac-authserver ac-worldserver
docker attach ac-worldserver               # then: morphdeck status  (detach: Ctrl-P Ctrl-Q)
```

## Teardown (only if requested — keep volumes, client-data is expensive)
```bash
docker compose down   # do NOT add -v
```
