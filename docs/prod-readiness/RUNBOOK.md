# MorphDeck realm — operations runbook

Scope: one AzerothCore 3.3.5a realm with `mod-morphdeck`, run with Docker Compose from this repository.
Spec: `SPEC-M3-ops-deployment.md`. Upstream provenance and core updates: `UPSTREAM.md`.

**Execution status of the commands in this document.** Only these were executed by the agent that wrote it
(2026-12-06, Docker Compose v5.2.0, no stack running): the `docker compose ... config` validations in §1, the
`bash -n` / `shellcheck` checks of `deploy/*.sh`, `deploy/{backup,restore,smoke}.sh` against a **mocked**
`docker` binary, and `deploy/init-dirs.sh` as a non-root user against scratch directories (its `sudo`/`chown` path
was not run). Every other command is marked *(not executed by the agent)* per section; run it yourself the first
time with care.

All commands run from the repository root. Define these shell functions once per terminal (bash or zsh):

```bash
dc() { docker compose --env-file deploy/.env -f docker-compose.yml -f deploy/docker-compose.prod.yml "$@"; }
# Same stack CLOSED to players: deploy/docker-compose.maintenance.yml publishes no auth/world port (§3, §4).
dcm() { dc -f deploy/docker-compose.maintenance.yml "$@"; }
```

To run SQL against the database without putting the password on a command line, pipe it into the container; the
container reads its own `MYSQL_ROOT_PASSWORD`:

```bash
echo "SELECT 1;" | docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec mysql -uroot -t'
```

(`deploy/lib.sh`'s `db_exec` does the same for the scripts.)

## 1. Prerequisites

- Docker Engine and **Docker Compose ≥ 2.24** (`docker compose version`). The production override uses the
  `!reset` / `!override` YAML tags, which older Compose versions reject.
- About 10 GB free disk for client data (maps, vmaps, mmaps, DBC) plus images and the database.
- Inbound TCP **3724** (authserver) and **8085** (worldserver) open to players. Nothing else: the production
  profile publishes neither MySQL (3306) nor SOAP (7878).
- Nothing else is required on the host (no MySQL client, no compiler).

Validation the agent ran (executed):

```bash
docker compose -f docker-compose.yml -f deploy/docker-compose.prod.yml config            # fails: password unset
DOCKER_DB_ROOT_PASSWORD=sentinel-xyz docker compose -f docker-compose.yml \
  -f deploy/docker-compose.prod.yml config                                               # renders
DOCKER_DB_ROOT_PASSWORD=sentinel-xyz docker compose -f docker-compose.yml \
  -f deploy/docker-compose.prod.yml -f deploy/docker-compose.maintenance.yml config      # no auth/world ports
```

With the prod override, `config` publishes `3724->3724` (ac-authserver) and `8085->8085` (ac-worldserver) and
nothing else; adding the maintenance overlay leaves no published port on any service (checked 2026-12-06,
Compose v5.2.0, `config` only, no `up`).

## 2. First deploy

*(not executed by the agent)*

1. Create the secrets file and set a strong password (HUMAN H2):

   ```bash
   cp deploy/.env.example deploy/.env
   chmod 600 deploy/.env
   ${EDITOR:-vi} deploy/.env          # set DOCKER_DB_ROOT_PASSWORD=...
   ```

   `deploy/.env` is gitignored. `DOCKER_IMAGE_TAG=morphdeck` keeps locally built images apart from upstream
   `acore/...:master` images, which do not contain the module.

2. Create the host directories the containers write to, owned by the container user (rootful Docker on Linux):

   ```bash
   sudo deploy/init-dirs.sh
   ```

   Why: a missing bind-mount source (`env/dist/etc`, `env/dist/logs`) is created by the Docker daemon as
   `root:root`, but the images run as `DOCKER_USER_ID:DOCKER_GROUP_ID` (default `1000:1000`, build args in
   `docker-compose.yml`, user created in `apps/docker/Dockerfile`'s runtime stage). `apps/docker/entrypoint.sh`
   copies the default configs into `env/dist/etc` under `set -e`, so on a root-owned directory `ac-db-import`
   exits non-zero and nothing after it starts. The script creates `env/dist/etc`, `env/dist/etc/modules` and
   `env/dist/logs` with that UID:GID (honouring `DOCKER_VOL_ETC` / `DOCKER_VOL_LOGS` / `DOCKER_USER_ID` /
   `DOCKER_GROUP_ID` from the environment or `deploy/.env`), and `var/backups` (`BACKUP_DIR`) owned by you (the
   `sudo` caller), mode 0700, because backups are written on the host. It is idempotent. Not needed with Docker
   Desktop or rootless Docker. If `ac-db-import` already failed this way: run the script, then `dc up -d` again.

3. Build and start:

   ```bash
   dc up -d --build
   ```

   Compose starts `ac-database`, waits for it to be healthy, runs `ac-db-import` to completion (creates the three
   databases, applies core and module SQL), downloads client data once (`ac-client-data-init`), then starts
   `ac-authserver` and `ac-worldserver`.

4. Install the module config file. The container entrypoint (`apps/docker/entrypoint.sh`) copies only
   `*.conf.dist` files into `env/dist/etc/`; the worldserver reads `env/dist/etc/modules/morphdeck.conf` and
   logs `Failed open file` if it is missing. Copy it as the container user (the directory belongs to that UID,
   not necessarily to you):

   ```bash
   docker exec ac-worldserver cp -n /azerothcore/env/dist/etc/modules/morphdeck.conf.dist \
     /azerothcore/env/dist/etc/modules/morphdeck.conf
   dc restart ac-worldserver
   ```

   (Environment variables override any key in that file — see §6 — so the file can stay at its defaults.)

5. Wait for the world to come up (Ctrl-C only stops following the log):

   ```bash
   docker logs -f ac-worldserver      # wait for: WORLD: World Initialized In N Minutes N Seconds
   ```

6. Smoke test:

   ```bash
   deploy/smoke.sh                    # after a full M0–M2 deploy: deploy/smoke.sh --expect M2
   ```

7. Create the first account and make it GM, from the worldserver console:

   ```bash
   docker attach ac-worldserver
   ```

   ```
   account create <name> <password>
   account set gmlevel <name> 3 -1
   ```

   Detach with **Ctrl-p Ctrl-q**. Ctrl-C stops the worldserver.
   The account password is typed into the server console; it does not reach shell history.

8. Set the realm's public address (what clients connect to after login) and name:

   ```bash
   echo "UPDATE acore_auth.realmlist SET address = '<public address>', name = '<realm name>' WHERE id = 1;" \
     | docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec mysql -uroot'
   ```

   The authserver re-reads `realmlist` every `RealmsStateUpdateDelay` seconds (20 by default).

9. Schedule backups (§5).

### Existing volume created with the old default password

`MYSQL_ROOT_PASSWORD` is applied only when MySQL first initialises its data directory. A volume created by the
plain `docker compose up` (dev default `password`) keeps that password until it is rotated (HUMAN H2):

1. `dc stop ac-worldserver ac-authserver`
2. `docker exec -it ac-database mysql -uroot -p` — type the **current** password at the prompt (nothing on the
   command line), then:

   ```sql
   ALTER USER 'root'@'%' IDENTIFIED BY '<new>';
   ALTER USER 'root'@'localhost' IDENTIFIED BY '<new>';
   FLUSH PRIVILEGES;
   ```

3. Put the same value in `deploy/.env` as `DOCKER_DB_ROOT_PASSWORD`, then `dc up -d`. Compose recreates
   `ac-database` with the new environment (its healthcheck uses it), and the servers reconnect with it.

## 3. Upgrade

*(not executed by the agent)*

The order matters: everything slow happens while the old release still serves players; the realm is closed only
for stop → final backup → migrate → smoke, so the final backup contains every player action of the old release.

**Maintenance access restriction.** From the stop in step 6 until smoke passes in step 9, the stack runs with
`deploy/docker-compose.maintenance.yml` layered on top (`dcm`). That overlay resets the published ports of
`ac-authserver` (3724) and `ac-worldserver` (8085) to none (`ports: !reset []`, Compose ≥ 2.24), so the servers
start, `ac-db-import` runs and `deploy/smoke.sh` works (it uses only `docker inspect` / `docker logs` /
`docker exec`), but no client can connect. The setting is part of the container definition, so it survives
container recreation and restarts as long as every `up` in between includes the overlay. Players are let in only by
the explicit reopen in step 9 (`dc up -d` **without** the overlay). This matters because a failed smoke test leads
to a rollback (§4), which returns every database to the pre-upgrade backup: anything a player did on a half-checked
release would be erased.

Check the state at any time: `docker port ac-authserver; docker port ac-worldserver` print nothing while closed,
and `3724/tcp -> ...` / `8085/tcp -> ...` once open.

Secondary, optional layer (not a substitute): `UPDATE acore_auth.realmlist SET allowedSecurityLevel = 1 WHERE id =
1;` lets only accounts of level ≥ 1 log in (the authserver re-reads it every `RealmsStateUpdateDelay` s). It lives in
`acore_auth`, so a restore (§4 step 4) puts back the value from the dump, and it must be reset to 0 by hand when
reopening; the port overlay has neither problem.

1. **Preflight** (realm open):

   ```bash
   PREV="$(git rev-parse HEAD)"; echo "$PREV"        # write it down: the rollback target
   git status --short                                 # must be clean apart from ignored files
   df -h . /var/lib/docker                            # room for new images + a full backup incl. acore_world
   ```

2. **Keep the current images** for a fast rollback (no rebuild needed later):

   ```bash
   for s in db-import worldserver authserver; do
     docker tag "acore/ac-wotlk-$s:morphdeck" "acore/ac-wotlk-$s:pre-upgrade"
   done
   ```

   (`morphdeck` is `DOCKER_IMAGE_TAG` from `deploy/.env`; adjust if you changed it.)

3. **Fetch and check out the release** (realm open; running containers do not read the working tree except the
   `env/dist` bind mounts, which a checkout does not touch):

   ```bash
   git fetch --tags origin
   git checkout <release tag or commit>
   ```

4. **Build the new images** while the old stack keeps running (several minutes):

   ```bash
   dc build ac-db-import ac-worldserver ac-authserver
   ```

   This replaces the `:morphdeck` tag; running containers keep their old image until they are recreated in
   step 8.

5. **Stage the rollback kit** outside the checkout, from the release you are installing (its scripts understand
   `backup.sh --with-world` and `MORPHDECK_REPO_ROOT`; the older release may not have them at all):

   ```bash
   KIT="/var/tmp/morphdeck-rollback-$(date -u +%Y%m%dT%H%M%SZ)"
   mkdir -m 700 "$KIT" && cp -p deploy/*.sh deploy/docker-compose.prod.yml \
     deploy/docker-compose.maintenance.yml "$KIT/"
   echo "$PREV" > "$KIT/PREVIOUS_COMMIT"; echo "$KIT"   # write the path down
   ```

   `deploy/.env` is deliberately not copied: it is gitignored, so a checkout never removes it.

6. **Announce and stop the servers.** From the worldserver console (`docker attach ac-worldserver`, detach with
   Ctrl-p Ctrl-q): `announce Realm restarts for an upgrade in 5 minutes.` (repeat as needed). Do **not** use
   `server shutdown`: the containers have `restart: unless-stopped`, so Docker would start the old worldserver
   again. Then:

   ```bash
   dc stop ac-worldserver ac-authserver
   docker inspect -f '{{.State.ExitCode}}' ac-worldserver   # expect 0; 137 means it was killed mid-save
   ```

   From here until step 9's reopen, start containers only with `dcm` (maintenance overlay), never `dc up`.

   `docker compose stop` sends SIGTERM; the worldserver kicks and **saves every online player** before exiting
   (`Main.cpp` `SignalHandler` → `World::StopNow` → `KickAll`). The prod profile gives it `stop_grace_period: 2m`
   so Docker does not SIGKILL it after the default 10 s.

7. **Final backup, including the world DB** (servers stopped, so nothing changes during the dump; labelled
   backups are never rotated away):

   ```bash
   deploy/backup.sh --with-world pre-upgrade
   ```

   Note the printed file name.

8. **Apply, closed to players:**

   ```bash
   dcm up -d
   docker port ac-authserver; docker port ac-worldserver   # must print nothing: realm still closed
   ```

   Compose runs `ac-db-import` to completion before (re)starting the servers (`depends_on: condition:
   service_completed_successfully` in `docker-compose.yml`). `ac-db-import` is the only service that applies
   SQL: its image copies `modules/` (`apps/docker/Dockerfile`, db-import stage), while the worldserver and
   authserver images set `AC_UPDATES_ENABLE_DATABASES=0`.

9. **Check, then reopen:**

   ```bash
   docker logs ac-db-import           # lists the update files applied in this run
   docker logs -f ac-worldserver      # wait for World Initialized (Ctrl-C stops following)
   deploy/smoke.sh --expect M2 && dc up -d   # reopen = recreate auth/world WITH their ports, only if smoke passed
   docker port ac-authserver; docker port ac-worldserver   # now 3724/tcp and 8085/tcp
   ```

   Reopening recreates `ac-authserver` and `ac-worldserver` (a few seconds of restart; nobody is online, because
   nobody could connect). On any failure, do **not** run `dc up -d`: roll back (§4) while the realm is still
   closed. Keep `$KIT`, the `pre-upgrade` backup and the
   `:pre-upgrade` images until the release has run for a while; then
   `docker image rm acore/ac-wotlk-{db-import,worldserver,authserver}:pre-upgrade` and delete `$KIT`.

Notes:

- **SQL changes take effect only after `ac-db-import` is rebuilt** (step 4). Restarting the worldserver alone
  does not apply new module SQL.
- **Config-only changes** (a key in `env/dist/etc/modules/morphdeck.conf` or `worldserver.conf`) need only
  `dc restart ac-worldserver`, or `.reload config` from the console / an in-game GM account.
- Environment changes (`deploy/.env`, e.g. `MORPHDECK_ENABLE`) need the container recreated:
  `dc up -d ac-worldserver`.
- The `env/dist/etc` bind mount is populated with no-clobber copies on first start, so after an upgrade
  `env/dist/etc/modules/morphdeck.conf.dist` can be older than `modules/mod-morphdeck/conf/morphdeck.conf.dist`.
  New keys still work (compiled-in defaults, env overrides); diff the two files if you want the new comments.

## 4. Rollback

*(not executed by the agent)*

**REQUIRED before the first production upgrade: rehearse this whole section on a staging stack** (a separate
checkout with its own `DOCKER_VOL_DB`, restored from a recent backup), and again whenever the deploy tooling
changes. An unrehearsed rollback is not a rollback plan.

Prerequisites, all produced by §3: `$PREV` (previous commit), `$KIT` (rollback kit outside the checkout), the
`acore-<timestamp>-pre-upgrade.sql.gz` backup taken **with `--with-world`** after the servers were stopped, and
ideally the `:pre-upgrade` images.

What the pre-upgrade backup covers: `acore_characters`, `acore_auth` **and `acore_world`** (`backup.sh
--with-world`). A plain `deploy/backup.sh` (daily) has no `acore_world` and is **not** a rollback source.
`restore.sh` restores exactly the databases in the dump: each dumped table is dropped and recreated; tables that
exist in the database but not in the dump (e.g. created by a newer migration) are left in place.

Why the world DB must be restored: `ac-db-import` never removes rows. Rows added by newer module files (quests,
quest rewards, loot, gossip, `command` security levels, item spells, ...) are read by the old worldserver like any
other content, so they are **not** inert. Restoring `acore_world` from the pre-upgrade dump returns content and the
world `updates` table to the old release exactly.

Use the kit's scripts and overlay throughout: after the checkout, `deploy/` may be older or missing.

```bash
KIT=/var/tmp/morphdeck-rollback-<timestamp>          # from §3 step 5
PREV="$(cat "$KIT/PREVIOUS_COMMIT")"
dck() { docker compose --env-file deploy/.env -f docker-compose.yml -f "$KIT/docker-compose.prod.yml" "$@"; }
dckm() { dck -f "$KIT/docker-compose.maintenance.yml" "$@"; }   # closed to players (see §3)
export MORPHDECK_REPO_ROOT="$PWD"                    # kit scripts act on this checkout (deploy/.env, var/backups)
```

The realm stays closed from step 1 until the smoke test in step 5 passed: every start uses `dckm`.

1. Close the realm: `dck stop ac-worldserver ac-authserver` (then check the exit code as in §3 step 6). If you are
   rolling back straight from a failed §3 step 9, the realm is already closed; stop the servers anyway (the restore
   refuses while they run).
2. Put the old images back (fast path):

   ```bash
   for s in db-import worldserver authserver; do
     docker tag "acore/ac-wotlk-$s:pre-upgrade" "acore/ac-wotlk-$s:morphdeck"
   done
   ```

3. Return the tree to the previous release: `git checkout "$PREV"`. `deploy/.env`, `var/backups/` and `env/dist/`
   are untracked/ignored and survive. If you skipped step 2 (no `:pre-upgrade` images), rebuild now:
   `dck build ac-db-import ac-worldserver ac-authserver`.
4. Restore the pre-upgrade backup — all three databases — in **rollback mode**:

   ```bash
   CONFIRM_RESTORE=yes "$KIT/restore.sh" --rollback var/backups/acore-<timestamp>-pre-upgrade.sql.gz
   ```

   `--rollback` checks, before it takes any backup or imports anything, that the dump contains exactly
   `acore_auth`, `acore_characters` and `acore_world` (and is complete: ends in `Dump completed`). A daily backup
   (no `acore_world`) is refused with `REFUSED (--rollback)` and nothing is changed: find the `--with-world`
   `pre-upgrade` file. Only then does it take its own `pre-restore` backup of the same databases (the copy of the
   failed release's data, for forensics) and restore.
5. Start **closed**, verify, then reopen:

   ```bash
   dckm up -d
   docker port ac-authserver; docker port ac-worldserver   # must print nothing
   docker logs ac-db-import           # should apply nothing new: the world updates table matches $PREV
   docker logs -f ac-worldserver      # wait for World Initialized (Ctrl-C stops following)
   deploy/smoke.sh && dck up -d       # reopen only if the old release's smoke test passed
   ```

   Smoke-test with the **old release's own** `deploy/smoke.sh` if it has one (`deploy/smoke.sh`, as above); the
   kit's copy encodes the new release's content expectations (e.g. the Wind Curl spell) and can fail on a correct
   rollback. If the old release has no smoke script, check `World Initialized`, `docker logs ac-db-import` and a GM
   login through an SSH tunnel to the host before `dck up -d`.

What a rollback loses: everything players did on the new release (characters, accounts and world data all return
to the moment of the pre-upgrade backup). Nothing between that backup and the upgrade is lost, because the servers
were already stopped when it was taken.

Characters migrations that ran on the new release are undone by the restore together with their rows in
`acore_characters.updates`, so they run again on the next upgrade. That is intended: module SQL must be idempotent
(SPEC-00 §3.3).

## 5. Backup and restore

*(not executed by the agent against a real stack; exercised only against a mocked `docker`)*

```bash
deploy/backup.sh                          # acore-<UTC yyyymmddThhmmssZ>.sql.gz, rotated (newest BACKUP_KEEP kept)
deploy/backup.sh <label>                  # acore-<UTC>-<label>.sql.gz, never rotated (pre-restore, ...)
deploy/backup.sh --with-world pre-upgrade # also dumps acore_world; required before an upgrade (§3, §4)
```

- Dumps `acore_characters` and `acore_auth`, plus `acore_world` with `--with-world` (`mysqldump
  --single-transaction --quick --routines --databases`), gzip, `chmod 600` (the dump contains account verifier
  hashes). The file is kept only if the pipeline succeeded, it is larger than 1 KB, and its last line contains
  `Dump completed`.
- One backup at a time per `BACKUP_DIR`: a lock (`flock`, or a `mkdir` lock where `flock` is missing) is held
  around dump and rotation; a second run waits (up to 15 min) and then takes its own timestamp. The dump is
  written to a `mktemp` file in `BACKUP_DIR` and published with a hard link that refuses to overwrite an existing
  file of the same name.
- **Daily backups skip `acore_world`**: it is rebuilt from the repository's SQL by `ac-db-import`, so a daily copy
  adds size but no data. Anything changed in `acore_world` by hand (e.g. `.npc move`) is therefore not preserved —
  make such changes as new module SQL files. Rolling back a release is different: use the `--with-world`
  pre-upgrade backup (§4).
- `BACKUP_DIR` (default `./var/backups`, gitignored by `/var/*`) and `BACKUP_KEEP` (default 14) come from
  `deploy/.env` or the environment. The scripts read only those two keys from the file; the password is never
  read on the host.

Restore (destructive; refuses unless the servers are stopped and `CONFIRM_RESTORE=yes` is set):

```bash
dc stop ac-worldserver ac-authserver
CONFIRM_RESTORE=yes deploy/restore.sh var/backups/acore-<timestamp>[-label].sql.gz
dcm up -d                                  # closed to players
deploy/smoke.sh && dc up -d                # reopen once it checks out
```

Before touching anything it checks that the dump is complete (`Dump completed`) and that its database set is one of
the two that `backup.sh` produces: `acore_auth acore_characters` (daily) or `acore_auth acore_characters
acore_world` (`--with-world`); any other set (one database only, unknown databases, comment/`USE` mismatch) is
refused. With `--rollback` only the three-database set is accepted (§4). It then prints the plan, takes a
`pre-restore` backup of the same databases, pipes the dump into the container's `mysql`, and prints the row counts
of `characters`, the three `character_morphdeck_*` tables and `acore_world.updates`.

Daily schedule (crontab of the deploying user; adjust the path):

```cron
17 4 * * * cd /srv/wow-game && deploy/backup.sh >> var/backups/backup.log 2>&1
```

Off-host copies: the host's disk is a single point of failure. Copy `var/backups/` elsewhere at least daily
(e.g. `rsync -a var/backups/ backup-host:/srv/morphdeck-backups/`, or an encrypted object-store sync), keep the
copies `0600`, and test a restore into a scratch stack (a separate checkout with a different `DOCKER_VOL_DB`)
before relying on them.

## 6. Configuration

Module keys (file: `env/dist/etc/modules/morphdeck.conf`; an environment variable of the listed name, set on the
`ac-worldserver` service, overrides the file — `src/common/Configuration/Config.cpp` `GetValueDefault`):

| Key | Default | Environment variable | Meaning |
|---|---|---|---|
| `MorphDeck.Enable` | 1 | `AC_MORPH_DECK_ENABLE` | Master switch. Set by the prod profile from `MORPHDECK_ENABLE` in `deploy/.env`. |
| `MorphDeck.LoginMessage` | 1 | `AC_MORPH_DECK_LOGIN_MESSAGE` | Login hint line. |
| `MorphDeck.GroupBondRange` | 74.0 | `AC_MORPH_DECK_GROUP_BOND_RANGE` | Yards within which tapped group members also bond; 0 disables. |
| `MorphDeck.WindCurl.MaxEnergy` | 100 | `AC_MORPH_DECK_WIND_CURL_MAX_ENERGY` | Energy cap (clamped 1..10000). |
| `MorphDeck.WindCurl.EnergyCost` | 35 | `AC_MORPH_DECK_WIND_CURL_ENERGY_COST` | Cost per Wind Curl use (clamped 0..MaxEnergy). |
| `MorphDeck.WindCurl.RegenPerMinute` | 20 | `AC_MORPH_DECK_WIND_CURL_REGEN_PER_MINUTE` | Regeneration, also while offline. |
| `MorphDeck.WindCurl.AnnounceUse` | 1 | `AC_MORPH_DECK_WIND_CURL_ANNOUNCE_USE` | Chat line with remaining energy on each use. |

Pinned by the prod profile on `ac-worldserver`: `AC_SOAP_ENABLED=0`, `AC_RA_ENABLE=0` (so a mounted
`worldserver.conf` cannot silently enable remote consoles; both also default to 0 in `worldserver.conf.dist`).

Disable MorphDeck at runtime without rebuilding *(not executed by the agent)*:

```bash
sed -i.bak 's/^MORPHDECK_ENABLE=.*/MORPHDECK_ENABLE=0/' deploy/.env
dc up -d ac-worldserver            # recreates the container with the new environment
```

Content stays in the world; hooks and the Wind Curl item become inert; quest First Thorn stays completable.

## 7. Logs

*(not executed by the agent)*

- `env/dist/logs/Server.log` — main server log (info and up; **overwritten** at each start, mode `w`).
- `env/dist/logs/Errors.log` — errors only (**overwritten** at each start). Empty after a clean start.
- `docker logs ac-worldserver` / `docker logs ac-authserver` / `docker logs ac-db-import` — console output,
  across restarts, capped at 5 × 20 MB per container by the prod profile. Use `--since 1h`, `-f`, `--tail 200`.
- Module messages use the category `module.morphdeck` and already reach `Console` and `Server.log` through the
  stock `Logger.module=4,Console Server`.

Module log in its own file: add both lines to `env/dist/etc/worldserver.conf` (next to the other `Appender.` /
`Logger.` lines), then `dc restart ac-worldserver`:

```ini
Appender.MorphDeck=2,4,0,MorphDeck.log,a
Logger.module.morphdeck=4,Console MorphDeck
```

Format (`worldserver.conf.dist` comments above `Appender.Console`/`Logger.root`): appender
`Type,LogLevel,Flags,File,Mode` — type 2 = File, level 4 = Info, mode `a` = append; logger
`LogLevel,AppenderList`. Add `Server` to the appender list to keep the lines in `Server.log` too.
These two keys **must be in the file**: environment variables only override keys the file already has, and the
logging system discovers appenders/loggers by listing file keys (`Config.cpp` `GetKeysByString`, `Log.cpp`).

GM command audit: uncomment the stock lines in `worldserver.conf`:

```ini
Appender.GM=2,5,15,gm_%s.log
Logger.commands.gm=4,Console GM
```

## 8. Commands and account levels

Access is controlled by account security level. The world `command` table's `security` column is enforced: the
core replaces the compiled level with it (`ChatCommandNode::LoadCommandMap`), and the MorphDeck SQL sets the
values below. To change who may run a command, change that row (and restart or `.reload command`), not RBAC.

| Command | `command.security` (enforced) | Console | Notes |
|---|---|---|---|
| `.morphdeck` / `.morphdeck status [name]` | 0 (player) | Yes | A `name` is honoured only if the caller's account is at least GM level 2 (`SEC_GAMEMASTER`, checked in the handler) or the console; otherwise it shows the caller's own deck. |
| `.morphdeck deck` | 0 (player) | No | 12-slot deck listing, fragments, energy (read from the character's in-memory state). |
| `.morphdeck grant <card> [name]` | 2 (gamemaster) | Yes | Only cards present in the world (`purrli`). Online or offline target. |
| `.morphdeck reset [name]` | 3 (administrator) | Yes | Clears cards and fragments, refills energy. Quest status untouched: use `.quest remove 900301`. |

From the console, omit the leading dot (`morphdeck grant purrli <name>`). Every grant and reset that reaches the database (granted, already
owned, confirmed, reset, or not confirmed) is logged under
`module.morphdeck` with the invoker and target. Grant, reset and the offline `status` read are queued on the
character database's async queue behind any earlier write for that character, and the reply arrives when the
commit (or read) has completed — usually at once, later if the database is busy. A failed write is reported to the
invoker and logged; nothing is reported as done before it is committed. Keep `CharacterDatabase.WorkerThreads = 1`
(the default) in `worldserver.conf`: the ordering relies on it, and the worldserver logs a `module.morphdeck`
warning at startup if it is higher.

## 9. The one rule for content changes

**Never edit, reformat, rename or delete a module SQL file that has been applied anywhere. Add a new file.**
(SPEC-00 §3.1.)

The updater records each file by name and content hash and **re-applies a file whose hash changed**
(`Updates.AllowRehash = 1`). Concrete failure: touching `2026_07_10_01_morphdeck_purrli_world.sql` (even its
whitespace) re-runs it, which resets Purrli to level 1 / 5 % health and re-inserts only one of three spawns,
while `2026_07_12_00_morphdeck_purrli_level5.sql` — the file that fixed those values — does **not** re-run.
The live realm silently regresses.

How to change content correctly:

1. New file in `modules/mod-morphdeck/data/sql/db-world/` (or `db-characters/`) named
   `YYYY_MM_DD_NN_morphdeck_<topic>.sql`, sorting after every existing file.
2. Delete-then-insert or `UPDATE ... WHERE <key>`; idempotent; only the columns you need.
3. `bash modules/mod-morphdeck/tools/lint.sh` (also run by CI).
4. Upgrade (§3). The new file is applied by `ac-db-import`.

## 10. Known limits

- Single realm (`realmlist` id 1). No clustering or failover.
- The servers connect to MySQL as `root`. Accepted for now because `ac-db-import` creates the databases on first
  run and MySQL is not reachable from outside the compose network in the prod profile. Follow-up (not
  implemented): a least-privilege user for the servers,

  ```sql
  CREATE USER 'acore'@'%' IDENTIFIED BY '<pw>';
  GRANT ALL ON acore_auth.* TO 'acore'@'%';
  GRANT ALL ON acore_characters.* TO 'acore'@'%';
  GRANT ALL ON acore_world.* TO 'acore'@'%';
  ```

  with the `AC_*_DATABASE_INFO` values of `ac-worldserver`/`ac-authserver` switched to it, and root kept for
  `ac-db-import` only.
- The MorphDeck slice covers Northshire Valley and Valley of Trials only; other starting zones walk there.
- The WoW 3.3.5a protocol has no transport encryption (only the SRP6 login and header encryption). Do not reuse
  account passwords from elsewhere; there is no TLS option.
- Not load-tested.
- `docker logs` grows across restarts until the json-file cap; `Server.log`/`Errors.log` are per start.
- MorphDeck database writes and the MySQL reconnect path:
  - The AzerothCore core (`MySQLConnection`, not patched here) retries an interrupted statement on a fresh
    connection in autocommit mode and ignores the result of `COMMIT`. If the MySQL connection drops in the middle
    of a transaction, part of it can be rolled back while the retried statement commits on its own.
  - MorphDeck GM commands (`grant`, `reset`) verify every row they write with a read queued behind the write. A
    partial or lost write is reported to the GM as "could not be confirmed" (and logged at error level), and an
    online character's deck is reloaded from the database. Re-running the command is safe and repairs a partial
    grant.
  - Gameplay writes (bonding on kill, Wind Curl energy) are not verified, and an online character's in-memory deck
    keeps a bond even if its write was lost, so `status` on an **online** character can show a bond the database
    does not have. Procedure after a database outage or reconnect errors in the log:
    1. Once MySQL is reachable again, have affected players log out and stay offline (or wait until they are).
    2. Run `.morphdeck status <name>` while the character is offline: it then reads the database.
    3. For a bond that is missing, run `.morphdeck grant purrli <name>` and wait for its confirmation reply
       ("granted", "already owns" or "owns ... (confirmed in the database)"); "could not be confirmed" means retry.
  - Ordering (with `MorphDeck.Enable = 1`; when disabled, `status` and `deck` answer "MorphDeck is disabled" at
    once): the outcomes of `grant`, `reset` and `status` (and their argument errors produced by MorphDeck) are
    delivered in command order, after the database work they depend on. Exceptions, delivered at once: the
    `.morphdeck deck` listing and gameplay notifications (bond, Wind Curl item, energy), which read the in-memory
    state and can therefore show a command grant whose verification is still pending; and errors the core's
    argument parser prints before MorphDeck runs (for example "Character 'X' does not exist").
  - These guarantees assume `CharacterDatabase.WorkerThreads = 1` (the default; the worldserver logs a MorphDeck
    warning otherwise).

## 11. HUMAN launch checklist

Not doable by an agent; see `ROADMAP.md` §3 M4.

- [ ] **H1** Playtest with a real 3.3.5a (12340) client, one Alliance and one Horde level-1 character, following
      `docs/prod-readiness/PLAYTEST.md`: spawn positions on the ground, Warden/Thornback displays, Wind Curl
      tooltip and failure message, speed effect and 30 s cooldown, item icons. Every applicable non-visual row already
      passed over the real protocol (WoWee headless driver; D6 not applicable, no pre-M2 characters), see
      `PLAYTEST-WOWEE-2026-12-06.md`; H1 is the visual pass.
- [ ] **H1b** Rehearse the upgrade (§3) and rollback (§4) end to end on a staging stack. **Required** before the
      first production upgrade. The rehearsal must include the maintenance sequence and its checks:
      `dc stop ac-worldserver ac-authserver` → `deploy/backup.sh --with-world pre-upgrade` → `dcm up -d` →
      `docker port ac-authserver; docker port ac-worldserver` print nothing **and** a 3.3.5a client cannot reach
      the login screen's realm list → `deploy/smoke.sh --expect M2` → `dc up -d` → ports listed, client logs in.
      Then the rollback path: `"$KIT/restore.sh" --rollback <daily backup>` is **refused** with nothing changed,
      `"$KIT/restore.sh" --rollback <pre-upgrade backup>` restores, `dckm up -d` (ports closed), smoke, `dck up -d`.
- [ ] **H2** Choose and set real secrets (`deploy/.env`; rotate an existing volume per §2), realm name and public
      address (`realmlist`).
- [ ] **H3** Hosting, DNS, firewall (3724 and 8085 only); acknowledge the unencrypted-protocol caveat.
- [ ] **H4** Decide whether to graft upstream git history (`UPSTREAM.md` §4). Needs history-changing git.
- [ ] **H5** Legal/ToS decision on running a public 3.3.5a realm.
- [ ] **H6** Push or archive the external WoWee client checkout (not needed for this slice).
