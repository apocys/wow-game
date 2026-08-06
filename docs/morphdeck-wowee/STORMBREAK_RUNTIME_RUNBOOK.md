# Stormbreak runtime runbook (live server QA)

How to bring up a real AzerothCore world with `mod-morphdeck` and drive Stormbreak with live
clients. Written from the P1.5 runtime cycle (2026-08-06); every gotcha below cost real debugging
time and is documented so it costs none the second time.

## 0. Topology

| piece | where |
|---|---|
| worldserver | `build/src/server/apps/worldserver`, native (not Docker), `127.0.0.1:8085` |
| authserver | `build/src/server/apps/authserver`, native, `127.0.0.1:3724` |
| MySQL | Docker container `ac-database`, user `acore` / `acore` |
| confs | `env/dist/etc/{worldserver,authserver}.conf` |
| module conf | **`~/azeroth-server/etc/modules/morphdeck.conf`** — see gotcha 2 |
| client | `tools/world_entry_probe` in the WoWee tree |

`realmlist` row must point at the world port: `1 AzerothCore 127.0.0.1 8085`.

## 1. Start

```sh
cd env/dist/etc
nohup ../../../build/src/server/apps/authserver -c ./authserver.conf > /tmp/auth.log 2>&1 &
nohup ../../../build/src/server/apps/worldserver -c ./worldserver.conf > /tmp/ws.log 2>&1 &
```

The worldserver is ready when `/tmp/ws.log` contains `ready...` (~60–75 s cold). **Both** servers
are needed: the probe fails with `Connection failed: Connection refused` when only the world is up,
which reads like a world problem but is the authserver being down.

## 2. Reset between runs

```sh
tools/wowee/stormbreak_qa_reset.sh          # stop → clean DB → start
tools/wowee/stormbreak_qa_reset.sh --no-restart
docker exec -i ac-database mysql -uacore -pacore < tools/wowee/stormbreak_residue_check.sql
```

**Order is not negotiable: stop the worldserver *before* cleaning the DB.** A running worldserver
holds character/instance state in memory and re-saves it on shutdown, silently resurrecting the
rows you just deleted. `pkill` alone is not enough — the script uses `kill -9` and waits for the
port to be released.

## 3. Drive a client

```sh
./build/bin/world_entry_probe 127.0.0.1 3724 <ACCOUNT> <PASSWORD> <CHARACTER> \
  --chat-seq "3000=.stormbreak enter;75000=.stormbreak enter" --observe-ms 170000
```

The probe walks the real path — SRP6 logon proof, realmlist, world challenge/auth handshake,
`CMSG_PLAYER_LOGIN` — then sends scripted chat at the given offsets (ms). Scripted *input* is
allowed for evidence; what must be real is the traversal. `PASS` lines to grep: `NEW_WORLD PASS
map=44` (arena transfer), `SBREC|...` (match record stream), `NEW_WORLD PASS map=0` (return home).

Two clients concurrently = start two probes a couple of seconds apart, in background, then wait.

Timing matters: `.stormbreak replay` is refused with `not inside` once the match has ended, and a
match can finish in ~35–45 s, so schedule replay *inside* that window (~12–30 s).

## 4. Gotchas that cost hours

1. **`CONF_DIR` is compiled into the binary** as `/Users/apocys/azeroth-server/etc`. The module
   conf must live at `<CONF_DIR>/modules/morphdeck.conf`; a copy under `env/dist/etc` is ignored
   and MorphDeck runs with defaults, silently.
2. **compose ships only the mysql `root` user** while the confs expect `acore` — create
   `acore@'%'` and grant it, or the world dies at DB connect.
3. **map 44 is level-gated**: set `Instance.IgnoreLevel = 1` and `Instance.IgnoreRaid = 1` for QA
   characters, otherwise entry is refused.
4. **`AccountInstancesPerHour` throttles repeat entries** (default 5). Raised to 100 for QA; the
   symptom of hitting it is a refused entry that looks like a module bug.
5. **stale instance binds pin a character to a dead map-44 instance** so re-entry never transfers.
   Clear `character_instance`, `instance`, `account_instance_times` — with the server stopped.
6. **A dead player is never teleported.** This was the single most misleading failure: a character
   who lost a previous match kept ghost aura `8326`, so `.stormbreak enter` answered "entering
   arena", created a session, and `.stormbreak status` reported "inside" — while no `SMSG_NEW_WORLD`
   was ever sent and the countdown ended in `COUNTDOWN_ABORT ... map=0`. Fixed in the module
   (`45f878c`, `RestorePlayerLife` on every teardown seam); the reset script also clears the aura
   so pre-fix characters recover.

## 5. Reading the SBREC stream

One line per event, `|`-separated, `phase=` names the event:

- `ROSTER` — match id and slot layout (`humans=N`, players and rivals)
- `HELLO` / `LOADOUT` / `POPULATION` — protocol, equipped abilities, spawned population
- `AGGRO` / `KILL` / `ELIM` — combat; `owner=bot` means a **rival** was the actor
- `ROOT` / `ROOTEND` / `MOTE` — ability effects
- `VICTORY` / `DEFEAT` / `RESULT` — settlement (`placement`, `time_ms`)

`match=M<id>` is the correlation key: a replay mints a **fresh** id, so `M1` and `M2` in one
session prove the finished match was closed and a successor opened.

## 6. Current runtime limits

Each human today gets their **own** match (`humans=1`): the only enroll site is
`HumanSlot(1, 0)`, and map 44 is a normal instance so two players land in separate instances of it.
Shared H≥2 matches — and therefore cross-client elimination/crown attribution — are **not**
reachable from this runbook yet.
