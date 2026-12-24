# MorphDeck realm — operations runbook

Scope: one AzerothCore 3.3.5a realm with `mod-morphdeck`, run with Docker Compose from this repository.
Spec: `SPEC-M3-ops-deployment.md`. Upstream provenance and core updates: `UPSTREAM.md`.

**Execution status of the commands in this document.** Only these were executed by the agent that wrote it
(2026-12-06, Docker Compose v5.2.0, no stack running): the `docker compose ... config` validations in §1, the
`bash -n` / `shellcheck` checks of `deploy/*.sh`, `deploy/{backup,restore,smoke}.sh` against a **mocked**
`docker` binary, and `deploy/init-dirs.sh` as a non-root user against scratch directories (its `sudo`/`chown` path
was not run). Every other command is marked *(not executed by the agent)* per section; run it yourself the first
time with care. Later, on 2026-12-24, an earlier version of §3 and §4 was rehearsed on a staging stack (Docker
Desktop on a Mac). Both sections changed after that run; what it covered and what remains is recorded under H1b
in §11.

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
- **Disk: about 10 GB free** for a host that receives prebuilt images. Measured on a Linux x86_64 host: about
  7 GB installed (client data 3.2 GB, images about 2.7 GB, database about 1.1 GB). The remaining 3 GB is the
  headroom an upgrade needs: the new images sit next to the old ones until those are removed, and each
  `--with-world` backup takes about 80 MB compressed on a fresh realm (§3 takes one, a rollback takes a second).
  Daily backups come on top and grow with player data. Building the images on the host itself needs about 10 GB
  more, transient (next item).
- **RAM: allow about 3 GB** at runtime. Measured resident memory on the same host, with no players online:
  worldserver about 1.1 GB, MySQL about 0.8 GB.
- Inbound TCP **3724** (authserver) and **8085** (worldserver) open to players. Nothing else: the production
  profile publishes neither MySQL (3306) nor SOAP (7878).
- Nothing else is required on the host (no MySQL client, no compiler). The optional client probe
  (`deploy/clientprobe.py`, §3) needs `python3`, standard library only.
- **Shared or small host:** the image build compiles the core with `nproc + 1` jobs and needs several GB of RAM
  and about 10 GB of transient disk. On a host that already runs other services, build the images on another
  machine for the host's architecture and load them on the host:

  ```bash
  dc build ac-db-import ac-worldserver ac-authserver ac-client-data-init
  docker save acore/ac-wotlk-{db-import,worldserver,authserver,client-data}:morphdeck | ssh <host> docker load
  ```

  The `client-data` image (service `ac-client-data-init`) must be in the `docker save`: the first start needs it
  to fill the client-data volume. On the host, start with `dc up -d --no-build` instead of `dc up -d --build`
  (§2 step 3), so Compose fails on a missing image instead of starting a build.
- **Firewall, Linux (Docker Engine):** Docker publishes ports with its own packet-filter rules, and published
  ports bypass ordinary `ufw` rules (the `INPUT` chain), so a `ufw` rule neither opens nor closes 3724/8085. To
  filter them on the host, add rules to the `DOCKER-USER` chain (iptables backend); see
  <https://docs.docker.com/engine/network/packet-filtering-firewalls/>. A provider network firewall in front of
  the host also applies: open TCP 3724 and 8085 there.
- **Firewall, Mac (Docker Desktop):** Docker Desktop's backend listens on the Mac for each published port, so the
  macOS firewall applies to it: if the firewall is on, allow incoming connections for Docker Desktop. See
  <https://docs.docker.com/desktop/features/networking/>. Behind a home router, players outside the home network
  also need a TCP port forward for 3724 and 8085 from the router to the Mac.
- In both cases the compose files limit what can be reached at all: the production profile publishes only those
  two ports.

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

1. Create the secrets file with a generated database password (HUMAN H2), on the host itself. Paste the whole
   block (bash or zsh):

   ```bash
   (
     set +x; umask 077
     [ ! -e deploy/.env ] || { echo "deploy/.env already exists: not overwritten" >&2; exit 1; }
     pw="$(openssl rand -hex 32)" || exit 1
     case "$pw" in (*[!0-9a-f]*) pw="" ;; esac
     [ "${#pw}" -eq 64 ] || { echo "password generation failed" >&2; exit 1; }
     while IFS= read -r line || [ -n "$line" ]; do
       case "$line" in
         (DOCKER_DB_ROOT_PASSWORD=*) printf 'DOCKER_DB_ROOT_PASSWORD=%s\n' "$pw" ;;
         (*) printf '%s\n' "$line" ;;
       esac
     done < deploy/.env.example > deploy/.env
     unset pw
     chmod 600 deploy/.env
     [ "$(grep -c '^DOCKER_DB_ROOT_PASSWORD=' deploy/.env)" -eq 1 ] &&
       [ "$(grep -c '^DOCKER_DB_ROOT_PASSWORD=[0-9a-f]\{64\}$' deploy/.env)" -eq 1 ] &&
       echo "deploy/.env written: one 64-hex-digit password line" ||
       { echo "deploy/.env is wrong: delete it and check deploy/.env.example" >&2; exit 1; }
   )
   ```

   What it does: turns command tracing off, generates 64 hex digits into a variable and checks them, copies
   `deploy/.env.example` to `deploy/.env` (mode 0600) with the empty `DOCKER_DB_ROOT_PASSWORD=` line replaced, so
   exactly one such line exists, and unsets the variable. The value is written by shell built-ins only: it is never
   printed, and it appears in no command line or shell history. It runs in a subshell, so nothing stays in your
   terminal session. It refuses to overwrite an existing `deploy/.env`: a database volume keeps the password it
   was created with (see "Existing volume" below). Checked 2026-12-24 with bash and zsh against a copy of
   `deploy/.env.example`, with tracing on in the calling shell.

   Do not print the file (`cat`, `grep DOCKER_DB_ROOT_PASSWORD`) or open it in an editor; nobody needs to know
   the value.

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
   After every detach, check that the worldserver is still running:
   `docker inspect -f '{{.State.Running}}' ac-worldserver` must print `true`. Do not judge by the exit status of
   `docker attach`: on the tested setup (Docker Desktop 29.x on macOS) it was 1 after a clean detach, with the
   worldserver still running. The console prompt (`AC>`) and the replies quoted in this runbook (`Account
   deleted: <NAME>`, no reply to `announce`) were seen on that same setup only.
   The account password is typed into the server console; it does not reach shell history.

8. Set the realm's public address (what clients connect to after login) and name:

   ```bash
   echo "UPDATE acore_auth.realmlist SET address = '<public address>', name = '<realm name>' WHERE id = 1;" \
     | docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec mysql -uroot'
   ```

   The authserver re-reads `realmlist` every `RealmsStateUpdateDelay` seconds (20 by default).

   Which address a client receives (`Realm::GetAddressForClient`, `src/server/shared/Realms/Realm.cpp`): the
   authserver looks at the source address of the client's connection. A client inside the network
   `localAddress`/`localSubnetMask` receives `localAddress`; every other client receives `address`. (A loopback
   client is a special case, see the source.) The defaults are `127.0.0.1` / `255.255.255.0`, which match no
   remote client, so everybody receives `address`.

   - **Docker Engine on Linux** (rootful, default bridge network): the authserver normally sees the real source
     address of a remote client, so `localAddress` can help. If players on the host's own LAN cannot use the
     public address, set `localAddress` to the host's LAN address and `localSubnetMask` to the LAN's mask; they
     then connect directly. *(Not tested here.)*
   - **Docker Desktop** (tested 2026-12-24 on the owner's Mac): leave both at the defaults. The authserver sees
     every client, from the LAN or from the internet, as Docker Desktop's VM gateway (an address in
     `192.168.65.0/24` by default), so it cannot tell LAN players apart. Everybody receives `address`,
     and LAN players reach it only if the router supports NAT loopback (hairpin NAT). A `localSubnetMask` wide
     enough to include the gateway address would be worse: every player, including those outside, would receive
     the LAN address.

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

*(not executed by the agent when written. The version in release `5444cb1` was rehearsed on 2026-12-24 on a
staging stack under Docker Desktop on a Mac. Changed since and not run: the probe account blocks, the rollback
image tag, the saved logs and the recovery after a failed reopen. Not rehearsed on a Linux host; branches that
run did not take are untested. H1b in §11 is open)*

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
release would be erased. A check that fails **after** the reopen is a different case, with its own recovery ("If a
check fails after the reopen", below).

Check the state at any time: `docker port ac-authserver; docker port ac-worldserver` print nothing while closed,
and `3724/tcp -> ...` / `8085/tcp -> ...` once open.

**Client probe.** `deploy/clientprobe.py` is a headless 3.3.5a (build 12340) client, Python 3 standard library
only. `login HOST PORT ACCOUNT [WORLD]` does what a game client does up to the character screen: SRP6 login on the
authserver, the realm list, world-server authentication (`AUTH_OK`; it sends the advertised realm's ID) and the
character list, whose names it prints. `WORLD` defaults to `realm`, the world address the realm list advertises;
`HOST:PORT` overrides it. It does not enter the world, so it does not replace a game client for gameplay checks
(H1). Exit status:

- 0 only after `AUTH_OK` and a character list that parsed completely. A truncated realm list is a failure.
- 1 when a network or protocol step failed, and only then. It prints `FAILED:` and the reason. Exit 1 alone does
  not mean "closed": a wrong password or an unknown account also ends in 1. Closed is `FAILED:
  ConnectionRefusedError` on the authserver port **and** exit 1.
- 64 for a usage error: an empty `CLIENTPROBE_PASSWORD`, or a bad `HOST`, `PORT`, `ACCOUNT` (an empty
  `$PROBE_ACCT` included) or `WORLD`. These are checked before any connection is opened, so 64 proves nothing
  about the realm.

The procedure uses the probe twice: closed, it must fail with `ConnectionRefusedError` and status 1 (step 8);
reopened, it must pass (step 9). It needs a test account, created in step 5 and deleted in step 9.

The account's password is read from the environment variable `CLIENTPROBE_PASSWORD`. What that protects: the
password is not in the probe's arguments (process list, shell history) and not in the SQL that `mksql` prints (a
salt and a verifier). What it does not: an exported variable is inherited by every process started from that
terminal, and its value appears in trace output if xtrace (`set -x`) is on. Step 5 therefore turns tracing off
before generating it, and step 9 unsets it. The account has level 0 and lives only for the procedure.

`--create-character NAME` and `--delete-character NAME` create and delete a character over the protocol, as the
client's character screen does. Both then read the character list again: `NAME` must be in it after a create and
absent after a delete, or the exit status is 1. They are for staging only ("Rehearsing on staging" in §4), **never for
the live realm**, where the procedure uses plain `login`. The reason was seen on a live realm: if the reply to a
create is cut off, the worldserver's in-memory character cache can miss the new character. The server then ignores a
later `--delete-character` without answering, which the probe reports as `FAILED: ... timed out`, until a worldserver
restart reloads the cache. Tests of the probe itself belong on staging for the same reason.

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

   With Docker Desktop on a Mac there is no `/var/lib/docker` on the host: run `df -h .` only.

2. **Keep the current images** for a fast rollback (no rebuild needed later):

   ```bash
   unset ROLLBACK_TAG
   IMAGE_TAG="$(sed -n 's/^DOCKER_IMAGE_TAG=//p' deploy/.env)"       # reads that one line only
   PREV_SHORT="$(git rev-parse --short=12 "$PREV")"
   if [ -n "$IMAGE_TAG" ] && [ -n "$PREV_SHORT" ]; then
     ROLLBACK_TAG="pre-upgrade-$IMAGE_TAG-$PREV_SHORT"
     for s in db-import worldserver authserver; do
       docker tag "acore/ac-wotlk-$s:$IMAGE_TAG" "acore/ac-wotlk-$s:$ROLLBACK_TAG" || { unset ROLLBACK_TAG; break; }
     done
   fi
   echo "rollback images: ${ROLLBACK_TAG:-NONE - stop here}"
   # expect: rollback images: pre-upgrade-morphdeck-<12 hex digits>
   ```

   The tag names the stack (`DOCKER_IMAGE_TAG` of this checkout's `deploy/.env`) and the release it keeps
   (`$PREV`). A staging stack on the same Docker daemon has another `DOCKER_IMAGE_TAG`, so a rehearsal cannot
   overwrite the main realm's rollback images, and an older kit's images are not overwritten by a later upgrade.
   Step 5 writes both tags into the kit; §4 step 2 and the cleanup in step 9 read them from there.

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
   [ -n "$PREV" ] && [ -n "$IMAGE_TAG" ] && [ -n "$ROLLBACK_TAG" ] && mkdir -m 700 "$KIT" &&
     cp -p deploy/*.sh deploy/clientprobe.py deploy/docker-compose.prod.yml \
       deploy/docker-compose.maintenance.yml "$KIT/" &&
     echo "$PREV" > "$KIT/PREVIOUS_COMMIT" && echo "$IMAGE_TAG" > "$KIT/IMAGE_TAG" &&
     echo "$ROLLBACK_TAG" > "$KIT/ROLLBACK_TAG" && echo "kit: $KIT" || echo "kit NOT complete: stop here" >&2
   # expect: kit: /var/tmp/morphdeck-rollback-<timestamp>   (write the path down)
   ```

   `deploy/.env` is deliberately not copied: it is gitignored, so a checkout never removes it.

   Create the probe's test account (level 0, no characters). Its name is unique to this run. Paste the first
   block (bash or zsh); it only chooses the name and the password:

   ```bash
   set +x                                         # tracing off before the password exists
   PROBE_ACCT="PROBE$(date -u +%m%d%H%M%S)"       # e.g. PROBE1224093015 (3-16 characters of A-Z 0-9 _)
   CLIENTPROBE_PASSWORD="$(openssl rand -hex 16)"
   if [ "${#CLIENTPROBE_PASSWORD}" -eq 32 ]; then export CLIENTPROBE_PASSWORD
   else unset CLIENTPROBE_PASSWORD; echo "password generation failed: stop here" >&2; fi
   ```

   If that printed nothing, create the account. The second block writes the name into `$KIT/PROBE_ACCOUNTS`, the
   list the cleanup deletes from, only after the `INSERT` succeeded:

   ```bash
   PROBE_SQL="$("$KIT/clientprobe.py" mksql "$PROBE_ACCT")" && [ -n "$PROBE_SQL" ] &&
     printf '%s\n' "$PROBE_SQL" |
       docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec mysql -uroot' &&
     echo "$PROBE_ACCT" >> "$KIT/PROBE_ACCOUNTS" && echo "created and recorded: $PROBE_ACCT" ||
     { unset PROBE_ACCT; echo "probe account NOT created, nothing recorded: stop here" >&2; }
   unset PROBE_SQL
   # expect: created and recorded: PROBE<digits>
   ```

   Then check that the probe passes on the open realm:

   ```bash
   "$KIT/clientprobe.py" login 127.0.0.1 3724 "$PROBE_ACCT"; echo "exit $?"
   # expect: login OK / realm <id> '<name>' -> <address> / world login OK (AUTH_OK) /
   #         character list received: 0 character(s): - / exit 0
   ```

   Keep this terminal for the rest of the procedure: the password exists only in its environment (see "Client
   probe" above for what that does and does not protect).

   `mksql` checks the name and prints a single `INSERT`; it never deletes or changes an account. If the name is
   already taken, MySQL rejects the `INSERT` (`Duplicate entry`; `username` has a unique key) and nothing
   changes. The block then prints `NOT created`, records nothing and unsets `PROBE_ACCT`, so that the existing
   account, which is somebody else's, can never reach the cleanup's `account delete`. The same happens when
   `mksql` refuses the name, prints nothing, or the database cannot be reached. After a failure, run the first
   block again for a new name; do not remove the existing account and do not edit `PROBE_ACCOUNTS` by hand.
   `PROBE_ACCOUNTS` holds every probe account this upgrade created, one per line. The control flow of the block
   was checked 2026-12-24 in bash and zsh with stub commands in place of `clientprobe.py` and `docker` (success,
   `mksql` refusing, empty output, duplicate, database down): the name was recorded in the success case only.
   It was not run against a database.

   Without a fourth argument the probe connects to the world address the realm list advertises, as a game client
   does. Run on the host itself, that works only if the host can reach its own advertised address (on a home
   connection: NAT loopback, §2 step 8). If it cannot, pass the world address
   (`... "$PROBE_ACCT" 127.0.0.1:8085`), or run the probe from a machine outside. That machine needs a copy of the
   file and the same password, typed in with `read -rs CLIENTPROBE_PASSWORD; export CLIENTPROBE_PASSWORD`. Nothing
   above displays the password; to carry it over you have to print it yourself
   (`printf '%s\n' "$CLIENTPROBE_PASSWORD"`), on a screen nobody else reads.

6. **Announce and stop the servers.** From the worldserver console (`docker attach ac-worldserver`, detach with
   Ctrl-p Ctrl-q): `announce Realm restarts for an upgrade in 5 minutes.` (repeat as needed). On the tested
   setup (§2 step 7) the console shows only a new `AC>` prompt for it, no confirmation. After the detach, check
   that the worldserver is still running (§2 step 7). Do **not** use `server shutdown`: the containers have
   `restart: unless-stopped`, so Docker would start the old worldserver again. Then:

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
   "$KIT/clientprobe.py" login 127.0.0.1 3724 "$PROBE_ACCT"; echo "exit $?"
   # must FAIL: FAILED: ConnectionRefusedError ... / exit 1
   ```

   The probe line is the "a client cannot reach the realm list" check: it cannot even connect to the authserver.
   Both parts are required: the text `FAILED: ConnectionRefusedError` and exit 1. Any other outcome (`login OK`,
   exit 1 with a different error, or exit 64, which means the probe connected to nothing) means the closure is
   not proven: stop and find out why before going on. If players connect through a router, repeat the
   probe from outside against the public address; there the failure can be a timeout instead of a refusal.

   Compose runs `ac-db-import` to completion before (re)starting the servers (`depends_on: condition:
   service_completed_successfully` in `docker-compose.yml`). `ac-db-import` is the only service that applies
   SQL: its image copies `modules/` (`apps/docker/Dockerfile`, db-import stage), while the worldserver and
   authserver images set `AC_UPDATES_ENABLE_DATABASES=0`.

9. **Check, then reopen:**

   ```bash
   docker logs ac-db-import           # lists the update files applied in this run
   docker logs -f ac-worldserver      # wait for World Initialized (Ctrl-C stops following)
   deploy/smoke.sh --expect M2; echo "exit $?"             # must be 0. If not: stop here, roll back (§4)
   echo "SELECT NOW();" |
     docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec mysql -uroot -N' |
     tee -a "$KIT/REOPEN_TIMES"       # the reopen time, on the database's clock: one line per reopen
   dc up -d                           # reopen = recreate auth/world WITH their ports. Only after smoke passed
   docker port ac-authserver; docker port ac-worldserver   # now 3724/tcp and 8085/tcp
   docker logs -f ac-worldserver      # the reopen restarted it: wait for World Initialized again
   "$KIT/clientprobe.py" login 127.0.0.1 3724 "$PROBE_ACCT"; echo "exit $?"
   # must pass: ... character list received: 0 character(s): - / exit 0
   ```

   Reopening recreates `ac-authserver` and `ac-worldserver` (a few seconds of restart; nobody is online, because
   nobody could connect). Every reopen appends its time to `$KIT/REOPEN_TIMES`, also when this step is repeated
   after a fix: the recovery below needs the **earliest** one, so never overwrite that file.

   - A failure **before** `dc up -d` (`ac-db-import`, `World Initialized`, smoke): do **not** reopen. Roll back
     (§4) while the realm is still closed; no player data is involved.
   - A failure **after** `dc up -d` (a port is missing, or the probe does not exit 0): the realm is open and
     players may already be writing. Do not go to §4 directly: follow "If a check fails after the reopen" below.

   Keep `$KIT`, the `pre-upgrade` backup and the rollback images until the release has run for a while. Then
   remove the images of this kit, and only then delete `$KIT` (set `KIT` again first in a new terminal):

   ```bash
   for s in db-import worldserver authserver; do
     docker image rm "acore/ac-wotlk-$s:$(cat "$KIT/ROLLBACK_TAG")"
   done
   ```

   Once the probe has passed, remove its account and drop the password from the terminal. From the worldserver
   console (`docker attach ac-worldserver`, detach with Ctrl-p Ctrl-q), once for each name that
   `cat "$KIT/PROBE_ACCOUNTS"` lists:

   ```
   account delete <name>
   ```

   On the tested setup (§2 step 7) the console answers `Account deleted: <NAME>`. Delete only names from that
   file: step 5 records a name there only after it created the account. After the detach, check that the
   worldserver is still running (§2 step 7). Then, back in the shell:

   ```bash
   unset CLIENTPROBE_PASSWORD PROBE_ACCT
   ```

   `account delete` also deletes the account's characters. On the live realm the probe account has none. On
   staging, where the probe created one, first delete it the way a client does
   (`... login 127.0.0.1 3724 "$PROBE_ACCT" --delete-character <NAME>`), then delete the account. If that delete
   times out (see "Client probe"), `account delete` still removes the character: it reads the account's characters
   from the database.

   The `pre-upgrade` backup was taken while the account existed. If that backup is restored later (§4), the
   account comes back with the password it had, which this terminal has forgotten by then: §4 step 5 covers that
   case, and §4 ends with the same deletion.

### If a check fails after the reopen

This applies to step 9 above and to §4 step 6: after `dc up -d` (§4: `dck up -d`), a port is not listed or the
probe does not exit 0. The realm is open, so players can log in and write data. A probe failure alone is **not**
grounds for a database rollback: several of its causes are on the probe's side.

1. **Close the realm again at once**, with the same overlay as before. Online players are kicked and saved, as in
   step 6. Closing recreates both containers, and their console logs go with the old containers, so save those
   first (two quick commands; if one fails, close anyway):

   ```bash
   docker logs ac-worldserver > "$KIT/open-worldserver-$(date -u +%H%M%S).log" 2>&1
   docker logs ac-authserver > "$KIT/open-authserver-$(date -u +%H%M%S).log" 2>&1
   dcm up -d                          # in §4: dckm up -d
   ```

   `env/dist/logs/Server.log` and `Errors.log` are overwritten by the start that closes the realm (§7), so the
   two saved files are the only logs of the open window. *(The two `docker logs` lines were added after the
   rehearsal and have not been run.)*

2. **Verify that it is closed:**

   ```bash
   docker port ac-authserver; docker port ac-worldserver   # must print nothing
   "$KIT/clientprobe.py" login 127.0.0.1 3724 "$PROBE_ACCT"; echo "exit $?"
   # must FAIL: FAILED: ConnectionRefusedError ... / exit 1
   # (another error with exit 1, or exit 64: closure not proven)
   ```

3. **Assess what was written while it was open.** Take the **earliest** reopen time since the databases were
   last in a known state: the first line of `$KIT/REOPEN_TIMES` (`cat "$KIT/REOPEN_TIMES"`). A retry of step 9
   adds a line; the earlier windows count too. In §4, take the first line written after the restore of §4
   step 4: the restore discarded what earlier windows wrote.

   ```bash
   T='<earliest reopen time, as printed: YYYY-MM-DD hh:mm:ss>'
   echo "SELECT id, username, joindate, last_login, last_ip FROM acore_auth.account
           WHERE last_login >= '$T' OR joindate >= '$T';
         SELECT guid, account, name, creation_date, FROM_UNIXTIME(logout_time) FROM acore_characters.characters
           WHERE creation_date >= '$T' OR logout_time >= UNIX_TIMESTAMP('$T');" \
     | docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec mysql -uroot -t'
   ```

   The first list is a sample of accounts that logged in on the authserver or were created since `$T`, the second
   of characters that were created or logged out since. The probe account appears in the first list if its
   login got that far; ignore it.

   - **A real account or character is listed:** a player got in. Assume it wrote data: the lists show who was
     there, not what they changed (mail, auctions, guilds, ...).
   - **Nothing else is listed: inconclusive.** It does not show that no player got in. What the queries miss:
     - `last_login` is written only by a full login on the authserver (`LOGIN_UPD_LOGONPROOF`). The world server
       accepts the session key that an earlier authserver login left in `acore_auth.account` and then updates
       `last_ip` only (`WorldSocket::HandleAuthSessionCallback`, `LOGIN_UPD_LAST_IP`); the authserver's
       reconnect path updates nothing. A player can therefore reach the world with an old `last_login`.
     - A character that was deleted during the window has no row left for the second query to find.

   What else to inspect before deciding:

   - **The saved logs of the open window** (point 1):

     ```bash
     grep -E 'Login Character|Create Character|deleted character|authenticated|Authentication failed' \
       "$KIT"/open-worldserver-*.log
     grep -E 'authenticated|tried to login' "$KIT"/open-authserver-*.log
     ```

     With the stock logger settings these logs can confirm a login, not exclude one. The worldserver logs
     errors only (`Logger.root=2`): a refused world login is there (`Authentication failed for account`), but
     `Login Character`, `Create Character` and `deleted character` are info lines of `entities.player` and
     `entities.player.character`, and a successful world authentication is a debug line of `network`. The
     authserver logs at info level: a wrong password is there (`tried to login with invalid password`), a
     successful authentication is a debug line of `server.authserver`. Those lines exist only if the loggers
     were raised in the `.conf` files before the reopen (§7 explains the format).
   - **`acore_auth.account.last_ip`** of every account (`SELECT id, username, last_login, last_ip FROM
     acore_auth.account;`). A successful world login overwrites it with the client's address, without a time.
     A value that differs from what you know of that account (for instance its row in the `pre-upgrade` backup)
     means a login since then; an unchanged value means nothing. Under Docker Desktop every client has the
     same address (§2 step 8), so this shows nothing there.
   - **Characters that disappeared:** compare the `name` column of `acore_characters.characters` with the
     characters you expect, or with the `pre-upgrade` backup. A missing one was deleted during the window.
   - **After a rollback, the restore's `pre-restore` backup** (`var/backups/acore-<timestamp>-pre-restore.sql.gz`).
     `restore.sh` takes it before it overwrites anything, so it is the complete copy of what the databases held
     when the window ended, including everything the checks above cannot show. Keep it until every affected
     player has been heard.

   If nothing shows a player and nothing excludes one, treat the window as possibly written to: say so when you
   announce a rollback.

4. **Only now decide** between fixing forward and rolling back.

   - Read the probe's `FAILED:` line first. Causes that are not defects of the release: `logon challenge refused`
     (the probe account does not exist in this database), `logon proof refused` (the password in this terminal is
     not the account's), a refused or timed-out connection to the world address (the worldserver was still
     loading, or this machine cannot reach the advertised address: pass `127.0.0.1:8085`, §3 step 5). For the
     servers themselves: `docker logs ac-worldserver`, `docker logs ac-authserver`, `env/dist/logs/Errors.log`.
   - **Fix forward** when the cause is one of those, or can be corrected in place (configuration, `realmlist`,
     a missing probe account). Correct it while closed, then repeat step 9 (§4 step 6) from the smoke line. No
     data is lost.
   - **Roll back** (§4) only for a defect of the release that cannot be corrected in place. The restore returns
     every database to the `pre-upgrade` backup, so it **discards every write of the open windows**, those
     found in point 3 and those it could not show. `restore.sh` keeps a copy of them in its `pre-restore`
     backup, but nothing merges them back: tell the affected players before you restore. Start §4 at its
     step 1: point 1 above left the servers running under the maintenance overlay, and `restore.sh` refuses to
     run while `ac-worldserver` or `ac-authserver` is running.
   - If the failure came after §4's own reopen, the old release is already running on the restored data.
     Rolling back again also starts at **§4 step 1** (stop the servers). Steps 2 and 3 change nothing the
     second time; step 4 restores the same `pre-upgrade` backup, with the same loss, and takes another
     `pre-restore` backup.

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

*(not executed by the agent when written. The version in release `5444cb1` was rehearsed on 2026-12-24 on a
staging stack under Docker Desktop on a Mac. Changed since and not run: the probe account blocks, the rollback
image tag, the saved logs and the recovery after a failed reopen. Not rehearsed on a Linux host; branches that
run did not take are untested. H1b in §11 is open)*

**REQUIRED before the first production upgrade: rehearse this whole section on a staging stack** that holds data
restored from a recent backup, including a character you know ("Rehearsing on staging" at the end of this
section), and again whenever the deploy tooling changes. An unrehearsed rollback is not a rollback plan.

Prerequisites, all produced by §3: `$PREV` (previous commit), `$KIT` (rollback kit outside the checkout), the
`acore-<timestamp>-pre-upgrade.sql.gz` backup taken **with `--with-world`** after the servers were stopped, and
ideally the rollback images of §3 step 2 (their tag is in `$KIT/ROLLBACK_TAG`).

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
PREV="$(cat "$KIT/PREVIOUS_COMMIT")"; IMAGE_TAG="$(cat "$KIT/IMAGE_TAG")"; ROLLBACK_TAG="$(cat "$KIT/ROLLBACK_TAG")"
echo "previous commit $PREV, images :$ROLLBACK_TAG -> :$IMAGE_TAG"   # all three must be non-empty
dck() { docker compose --env-file deploy/.env -f docker-compose.yml -f "$KIT/docker-compose.prod.yml" "$@"; }
dckm() { dck -f "$KIT/docker-compose.maintenance.yml" "$@"; }   # closed to players (see §3)
export MORPHDECK_REPO_ROOT="$PWD"                    # kit scripts act on this checkout (deploy/.env, var/backups)
```

`MORPHDECK_REPO_ROOT` stays set in this terminal. Unset it (or close the terminal) when the rollback is done:
`deploy/*.sh` of any checkout would otherwise keep acting on this one.

The realm stays closed from step 1 until the smoke test in step 6 passed: every start uses `dckm`.

Coming from a check that failed **after** a reopen (§3 step 9, or step 6 below): do "If a check fails after the
reopen" (§3) first. This section starts only once that has closed the realm, assessed the writes made while it
was open, and ended in the decision to roll back. It always starts at step 1, also when it is repeated.

1. Stop the servers: `dck stop ac-worldserver ac-authserver` (then check the exit code as in §3 step 6). Do this
   in every case. Rolling back from a failure before the reopen in §3 step 9, or after "If a check fails after
   the reopen", the realm is already closed, but the servers are running under the maintenance overlay, and the
   restore in step 4 refuses while they run.
2. Put the old images back (fast path):

   ```bash
   for s in db-import worldserver authserver; do
     docker tag "acore/ac-wotlk-$s:$ROLLBACK_TAG" "acore/ac-wotlk-$s:$IMAGE_TAG" || break
   done
   ```

   No output means all three were tagged. The tags come from the kit, so they are those of this stack and of
   the release in `$PREV`, not another checkout's. An error (`No such image`) means the rollback images are
   gone: rebuild in step 3.

3. Return the tree to the previous release: `git checkout "$PREV"`. `deploy/.env`, `var/backups/` and `env/dist/`
   are untracked/ignored and survive. If step 2 failed or was skipped (no rollback images), rebuild now:
   `dck build ac-db-import ac-worldserver ac-authserver`.
4. Restore the pre-upgrade backup — all three databases — in **rollback mode**:

   ```bash
   CONFIRM_RESTORE=yes "$KIT/restore.sh" --rollback var/backups/acore-<timestamp>-pre-upgrade.sql.gz
   ```

   `--rollback` checks, before it takes any backup or imports anything, that the dump contains exactly
   `acore_auth`, `acore_characters` and `acore_world` (and is complete: ends in `Dump completed`). A daily backup
   (no `acore_world`) is refused with `REFUSED (--rollback)` and nothing is changed: find the `--with-world`
   `pre-upgrade` file. Only then does it take its own `pre-restore` backup of the same databases (the copy of the
   failed release's data, for forensics) and restore. Its closing hint points to step 6 for the closed start.
5. **Set up the probe credential** now: after the restore, before the first probe. The restored `acore_auth` has
   the accounts of the `pre-upgrade` backup, so the probe account of §3 step 5 is back, with the password it had
   then.

   - Same terminal as §3, `PROBE_ACCT` and `CLIENTPROBE_PASSWORD` still set: nothing to create.
   - Password lost (new terminal, or already unset in §3 step 9): the restored account is unusable, because
     nothing can recover its password. Create a fresh account under a new name: run the first block of §3 step 5
     (`set +x` ... `fi`), then its second block (`PROBE_SQL=...` ... `unset PROBE_SQL`), which must print
     `created and recorded`. The database is running and the servers are stopped, which is fine for the
     `INSERT`. Skip the third block (`login`): the realm is closed. `$KIT/PROBE_ACCOUNTS` now lists both names,
     the restored one and the new one; both are deleted at the end.

   Check before going on (prints the name, never the password):

   ```bash
   set +x; [ -n "$PROBE_ACCT" ] && [ -n "${CLIENTPROBE_PASSWORD:+set}" ] && echo "probe credential: $PROBE_ACCT"
   ```

6. Start **closed**, verify, then reopen:

   ```bash
   dckm up -d
   docker port ac-authserver; docker port ac-worldserver   # must print nothing
   "$KIT/clientprobe.py" login 127.0.0.1 3724 "$PROBE_ACCT"; echo "exit $?"
   # must FAIL: FAILED: ConnectionRefusedError ... / exit 1
   docker logs ac-db-import           # should apply nothing new: the world updates table matches $PREV
   docker logs -f ac-worldserver      # wait for World Initialized (Ctrl-C stops following)
   deploy/smoke.sh; echo "exit $?"    # the old release's smoke test: must be 0. If not: stay closed, find out why
   echo "SELECT NOW();" |
     docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec mysql -uroot -N' |
     tee -a "$KIT/REOPEN_TIMES"       # the reopen time, on the database's clock: one line per reopen
   dck up -d                          # reopen. Only after smoke passed
   docker port ac-authserver; docker port ac-worldserver   # now 3724/tcp and 8085/tcp
   docker logs -f ac-worldserver      # the reopen restarted it: wait for World Initialized again
   "$KIT/clientprobe.py" login 127.0.0.1 3724 "$PROBE_ACCT"; echo "exit $?"
   # must pass: ... character list received ... / exit 0
   ```

   The probe is the kit's copy (§3 step 5), because the old release's `deploy/` may not have it. As in §3
   step 8, "closed" needs both `FAILED: ConnectionRefusedError` and exit 1.

   If a port is missing or the probe fails **after** `dck up -d`, the realm is open: follow "If a check fails
   after the reopen" (§3) with `dckm` / `dck`. Do not restore again on the strength of a probe failure.

   Smoke-test with the **old release's own** `deploy/smoke.sh` if it has one (`deploy/smoke.sh`, as above); the
   kit's copy encodes the new release's content expectations (e.g. the Wind Curl spell) and can fail on a correct
   rollback. If the old release has no smoke script, check `World Initialized`, `docker logs ac-db-import` and a GM
   login through an SSH tunnel to the host before `dck up -d`.

   When the probe has passed, clean up as in §3 step 9: `account delete <name>` for **every** name in
   `$KIT/PROBE_ACCOUNTS` (the restore brought back an account that §3 had already deleted), then
   `unset CLIENTPROBE_PASSWORD PROBE_ACCT`. The rollback images and `$KIT` are removed as in §3 step 9, once
   the rollback has settled.

What a rollback loses: everything players did on the new release (characters, accounts and world data all return
to the moment of the pre-upgrade backup). Nothing between that backup and the upgrade is lost, because the servers
were already stopped when it was taken.

Characters migrations that ran on the new release are undone by the restore together with their rows in
`acore_characters.updates`, so they run again on the next upgrade. That is intended: module SQL must be idempotent
(SPEC-00 §3.3).

### Rehearsing on staging

This is what H1b (§11) asks for. Staging is a separate checkout with its own `deploy/.env` and its own database
volume. The compose files give the containers fixed names (`ac-database`, `ac-worldserver`, ...) and the same
ports, so a staging stack cannot run next to the main realm on one host: the main realm is down for the whole
rehearsal. Announce it, and run nothing below in the main realm's checkout.

Staging's `deploy/.env` must set a `DOCKER_IMAGE_TAG` of its own (for example `staging`), different from the main
realm's. Both stacks use the same Docker daemon: with the same tag, staging's builds would replace the images
the main realm starts from. The rollback tag of §3 step 2 contains `DOCKER_IMAGE_TAG`, so with different tags a
rehearsal also leaves the rollback images of a production kit alone.

The rehearsal must start from data of the **old** release that came out of a backup and contains a character you
know, so that the rollback can be seen to bring that character back.

- **Production still runs the old release:** take `deploy/backup.sh` there, copy the file into staging's
  `var/backups/`, and pick a character you know is in it. Do steps 4 to 6 below with that file (skip step 4 if
  staging was never deployed). Right after the restore, set staging's `realmlist.address` to `127.0.0.1` (§2
  step 8): the dump carries production's address, and the probe would follow it. Wherever the steps check the
  character with `seedprobe`, use SQL instead (`SELECT guid, name FROM acore_characters.characters WHERE name =
  '<name>';`): the probe cannot log in to a player's account.
- **No production data at the old release** (production already runs the new release, or does not exist yet):
  make the backup on staging itself, steps 1 to 6.

1. Check out the old release in the staging checkout and deploy it (§2 steps 1 to 6).
2. Create a seed account with SQL (the probe's `mksql`), then a known character over the protocol (the probe's
   `--create-character`). The probe is the one of the release you will install; the old release may not have
   it. The seed account is separate from the probe account that §3 step 5 creates later, and keeps its own
   password in a variable that is not exported:

   ```bash
   set +x
   SEED_DIR="$(mktemp -d)"; git show '<new release>:deploy/clientprobe.py' > "$SEED_DIR/clientprobe.py"
   SEED_ACCT="SEED$(date -u +%m%d%H%M%S)"
   SEED_PASSWORD="$(openssl rand -hex 16)"
   [ "${#SEED_PASSWORD}" -eq 32 ] || echo "password generation failed: stop here" >&2
   seedprobe() { CLIENTPROBE_PASSWORD="$SEED_PASSWORD" python3 "$SEED_DIR/clientprobe.py" "$@"; }
   SEED_SQL="$(seedprobe mksql "$SEED_ACCT")" && [ -n "$SEED_SQL" ] &&
     printf '%s\n' "$SEED_SQL" |
       docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec mysql -uroot' &&
     echo "seed account created: $SEED_ACCT" ||
     { unset SEED_ACCT; echo "seed account NOT created: stop here" >&2; }
   unset SEED_SQL
   # expect: seed account created: SEED<digits>
   ```

   `SEED_ACCT` stays set only if the `INSERT` succeeded. If the name was taken, or `mksql` or the database
   failed, it is unset: the account of that name is not yours, and step 8 must not delete it. Run the block
   again for a new name. (Same control flow as the block in §3 step 5, checked the same way with stubs.)

   ```bash
   seedprobe login 127.0.0.1 3724 "$SEED_ACCT" --create-character Rehearsal; echo "exit $?"
   # expect: ... character 'Rehearsal' created / character list received: 1 character(s): Rehearsal / exit 0
   ```

   If the create fails or times out, restart the worldserver (`dc restart ac-worldserver`, wait for `World
   Initialized`) before anything else, then look at the list with `seedprobe login 127.0.0.1 3724 "$SEED_ACCT"`
   (see "Client probe" in §3 for why).
3. Stop the servers and take the backup the rehearsal will restore:

   ```bash
   dc stop ac-worldserver ac-authserver
   deploy/backup.sh rehearsal-seed          # note the printed file name; labelled backups are never rotated
   ```

   If the old release has no `deploy/backup.sh`, use the new release's copy from a directory outside the checkout,
   with `MORPHDECK_REPO_ROOT="$PWD"` set for that one command.
4. Wipe **staging's** database volume. Look at what `ac-database` mounts before removing anything, and make sure
   it is not the main realm's volume:

   ```bash
   docker inspect -f '{{range .Mounts}}{{.Destination}} <- {{.Type}} {{.Name}} {{.Source}}{{println}}{{end}}' \
     ac-database                            # the line for /var/lib/mysql names the volume (or the host directory)
   dc down                                  # removes staging's containers; volumes stay
   docker volume rm <that volume name>      # for a host directory instead: delete that directory
   ```

   `var/backups/` is on the host and is not touched.
5. Deploy fresh, still the old release: `dc up -d`, wait for `World Initialized`. `ac-db-import` builds empty
   databases. Check that the seed account is gone: `seedprobe login 127.0.0.1 3724 "$SEED_ACCT"; echo "exit $?"`
   must fail with `FAILED: ... logon challenge refused, error 4` and exit 1. That shows that the account can no
   longer authenticate. It does not look at the character table; for that, `SELECT COUNT(*) FROM
   acore_characters.characters;` must print 0.
6. Restore the backup in normal mode (no `--rollback`: a plain backup has no `acore_world`, and the world database
   was just rebuilt by the same release):

   ```bash
   dc stop ac-worldserver ac-authserver
   CONFIRM_RESTORE=yes deploy/restore.sh var/backups/acore-<timestamp>-rehearsal-seed.sql.gz
   dc up -d && docker logs -f ac-worldserver                # wait for World Initialized
   seedprobe login 127.0.0.1 3724 "$SEED_ACCT"; echo "exit $?"
   # expect: character list received: 1 character(s): Rehearsal / exit 0
   ```

   Staging now holds old-release data restored from a backup, with a known character.
7. Upgrade with §3 and roll back with §4, **exactly as written**, in one terminal, with the kit's
   `clientprobe.py`. Note every step you had to change. After each of the two reopens, and above all after the
   rollback's, check the known character:

   ```bash
   seedprobe login 127.0.0.1 3724 "$SEED_ACCT"; echo "exit $?"   # must list Rehearsal / exit 0
   ```

   After the §4 reopen, that line is the evidence that a restored character survives upgrade and rollback.
8. Clean up: `seedprobe login 127.0.0.1 3724 "$SEED_ACCT" --delete-character Rehearsal`, then
   `account delete <seed account>` from the console, with the name `echo "$SEED_ACCT"` prints (empty: step 2
   created no account, delete nothing). Then `unset SEED_PASSWORD SEED_ACCT`, delete `$SEED_DIR`, and do the
   probe account cleanup of §4 step 6 and the image and kit cleanup of §3 step 9. Take staging down (`dc down`)
   and bring the main realm back up (`dc up -d` in its own checkout).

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

From the console, omit the leading dot (`morphdeck grant purrli <name>`). Every grant and reset that reaches the
database (granted, already owned, confirmed, reset, or not confirmed) is logged under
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
      first production upgrade, and again whenever the deploy tooling changes (§4). **Open.** A run on
      2026-12-24 completed the results listed below for the procedure as written in release `5444cb1`. It does
      not close the item, for two reasons: its harness was loose (see "The harness"), and §3 and §4 were
      changed after it (see "Changed after the run"). **What remains:** one run of the revised §3 and §4, with a
      strict harness.

      **What this item asks for:** one run of §3 and §4 exactly as written, with `deploy/clientprobe.py` from the
      kit, on a staging stack restored from a recent backup that contains a known character ("Rehearsing on
      staging" in §4), with that character's restoration verified after the rollback. The run includes the
      maintenance sequence and its checks:
      `dc stop ac-worldserver ac-authserver` → `deploy/backup.sh --with-world pre-upgrade` → `dcm up -d` →
      `docker port ac-authserver; docker port ac-worldserver` print nothing **and** a 3.3.5a client cannot reach
      the login screen's realm list → `deploy/smoke.sh --expect M2` → `dc up -d` → ports listed, client logs in.
      Then the rollback path: `"$KIT/restore.sh" --rollback <daily backup>` is **refused** with nothing changed,
      `"$KIT/restore.sh" --rollback <pre-upgrade backup>` restores, `dckm up -d` (ports closed), smoke, `dck up -d`.
      The "3.3.5a client" is the headless probe, as §3 step 8 defines the check.

      **A strict harness** for the remaining run: it captures the exit status of every command it relies on; it
      accepts "closed" only as `FAILED: ConnectionRefusedError` together with exit 1; it compares every count it
      reports (update files applied, characters, accounts, rows of `acore_world.updates`) with an expected
      value and stops on a difference; it prints its completion message only if every check passed; and it uses
      the blocks of §3 and §4 unchanged, including the rollback tag and the probe account blocks.

      **Completed so far (run of 2026-12-24).** A script ran "Rehearsing on staging" steps 1 to 8, with §3 and
      §4 inside step 7, in one bash process. Staging had its own checkout, compose project, database volume
      (`wow-game-staging_ac-database`) and image tag. The old release was `d2fc655`, the new one `5444cb1`. The
      main realm was down for the run and was started again afterwards; its `deploy/smoke.sh --expect M2`
      passed. Every probe connected to 127.0.0.1, and the staging realm advertised `127.0.0.1:8085`. Results:
      - Staging steps 1 to 6: `d2fc655` was deployed with §2 steps 1 and 3 to 6 (smoke `--expect M2` passed).
        The seed account was created with SQL (`mksql` of the `5444cb1` probe, piped into the database); the
        character `Rehearsal` was created over the protocol with the same probe. The `rehearsal-seed` backup
        (`acore_auth` and `acore_characters`, 27,194 bytes) was made on staging itself: the "no production data
        at the old release" branch. The mount line named staging's volume, which was removed. After the fresh
        deploy the seed login was refused (`logon challenge refused, error 4`): the seed account could not
        authenticate. The character table was not inspected at that point. The restore in normal mode took its
        `pre-restore` backup first and left `acore_world` untouched; afterwards the seed login listed
        `Rehearsal`.
      - Upgrade (§3): the tree was clean. The probe account was created with the kit's `mksql` and logged in on the
        open realm. The announce of §3 step 6 was typed into the staging console, and the worldserver was still
        running after the detach. Worldserver exit code 0 after the stop. The `pre-upgrade` backup held all
        three databases (79,092,751 bytes). After `dcm up -d`: `docker port` printed nothing and the kit's
        probe failed with `ConnectionRefusedError`, exit 1. `ac-db-import` applied exactly one update file,
        `2026_12_09_00_morphdeck_purrli_combat.sql`. `deploy/smoke.sh --expect M2` passed while closed. A port
        watcher tried to connect to both ports from after the stop until just before the reopen. It logs
        successful connects only, and its files were empty: no successful connect was recorded. The files hold
        no count of the attempts made. After `dc up -d`: both ports published, the probe logged in (exit 0),
        and the seed login listed `Rehearsal`. `account delete` from the console answered `Account deleted:
        <NAME>`, and no probe account was left.
      - Rollback (§4): worldserver exit code 0 after the stop. `"$KIT/restore.sh" --rollback` refused the daily
        backup (`REFUSED (--rollback)`, "Nothing was changed", exit 1); the account names, the character names,
        the row count of `acore_world.updates` and the listing of the backup directory were the same before and
        after. It then restored the `pre-upgrade` backup in rollback mode, taking its own three-database
        `pre-restore` backup first. Row counts after the restore: 1 character, and 2758 rows in
        `acore_world.updates`, the count the old release had after the seed restore. Step 5 took the "password
        lost" branch, because §3 step 9 had unset the password: a second probe account was created, and
        `$KIT/PROBE_ACCOUNTS` listed both names. After `dckm up -d`: `docker port` printed nothing, the probe
        was refused (exit 1), `ac-db-import` applied 0 update files, the old release's plain `deploy/smoke.sh`
        passed, and the port watcher's files were empty again. After `dck up -d`: both ports published and the
        probe logged in (exit 0).
      - **The known character after the rollback:** the seed login printed `1 character(s): Rehearsal`. That
        line was checked in the output (`tee` and `grep`); the probe's exit status was not captured for this
        check. The restored character survived the upgrade and the rollback, and `Afterup`, created on the new
        release, was gone. No row for the `purrli_combat` update file was left in `acore_world.updates`. The
        Purrli `creature_template` row (entry 900001) read type 8, empty `AIName`, `flags_extra` 0; this run
        did not record those values before the upgrade.
      - Cleanup: both probe accounts were deleted from the console (the restore had brought the first one back).
        `Rehearsal` was deleted over the protocol, then the seed account from the console. 0 accounts and 0
        characters were left, staging was taken down, and `MORPHDECK_REPO_ROOT` was unset.

      **The harness** of that run, and why the results above are not a pass of "exactly as written":
      - It treated any exit 1 of the probe as "closed". The output of the run showed `ConnectionRefusedError`
        each time; the harness did not require it.
      - It printed some of the counts above without comparing them with an expected value.
      - Its completion message was unconditional.
      - The final seed check did not capture the exit status (above).

      Stand-ins for interactive steps (same commands, driven by the script):
      - `docker logs -f ac-worldserver` was replaced by polling `docker logs` for `World Initialized`, counted
        only from the container's last start.
      - Console input (the announce and every `account delete`) went through a pty helper that ran
        `docker attach ac-worldserver`, typed the line, and detached with Ctrl-p Ctrl-q. It never sent EOF or
        Ctrl-C. On this setup (Docker Desktop 29.x on macOS) `docker attach` returned exit status 1 on each
        detach, the worldserver stayed running, the prompt was `AC>` and the reply to a delete was `Account
        deleted: <NAME>`. Other Docker versions were not tried; §2 step 7 says to check the worldserver
        instead of the status.

      Choices the text allows:
      - `DOCKER_IMAGE_TAG=staging` in staging's `deploy/.env`, with the tag commands of §3 step 2 and §4 step 2
        adjusted by hand, as their notes then said. The main realm's `:morphdeck` images were not touched.
      - §2 step 2 was skipped: it is for rootful Docker on Linux. The preflight was `df -h .` only (§3 step 1).

      Additions that were not in the runbook when the run was made:
      - A daily backup (`deploy/backup.sh`) taken after the §3 reopen. It is the file whose refusal was checked
        at the start of §4 step 4.
      - The character `Afterup`, created on the new release after the §3 reopen, to show that the rollback
        removes what was written on the new release.
      - A seed login after the wipe in staging step 5. It showed that the seed account could not authenticate.
        That probe line has since been added to staging step 5.

      Limits:
      - Everything ran on the Mac against 127.0.0.1. No check was made from another machine, and the procedure
        was not rehearsed on a Linux host (`sudo deploy/init-dirs.sh`, `df -h /var/lib/docker`).
      - The probe is not the game client and does not enter the world (H1). While closed, it was refused at the
        authserver port, before any login.
      - The announcement of the main realm's downtime, which "Rehearsing on staging" asks for, was not made or
        recorded. The only announce on record is the staging upgrade's (§3 step 6).
      - The stop followed the announce at once, with nobody online: the five-minute wait and the saving of
        online players at the stop were not exercised.
      - The port watcher covers the time after each stop command returned. The seconds while the servers were
        shutting down are not covered by it.
      - "Nothing changed" on the refused restore was checked on the four comparisons named above, not by
        comparing whole databases.
      - Not exercised, because nothing failed or the branch did not apply: "If a check fails after the reopen"
        (§3), the same-terminal branch of §4 step 5, the rebuild in §4 step 3 (no rollback images), a backup
        copied from production with its `realmlist` fix, and an old release without `deploy/backup.sh` or
        `deploy/smoke.sh`.
      - An earlier attempt of this script stopped at its first build, because Docker Desktop was not running.

      **Changed after the run.** Two groups:
      - Corrections made right after the run. Wording only: the exit status of `docker attach` on detach (§2
        step 7), and what the console shows for `announce` and `account delete` (§3 steps 6 and 9). Added
        text: a tag note in §4 step 2 (replaced since, see below). Added command: the post-wipe probe line in
        staging step 5. In `deploy/restore.sh`, the closing hint now names §4 step 6 instead of step 5 (in the
        working tree; §4 step 4 quotes it).
      - Changes after review, **none of them run against Docker**:
        - §3 step 5 and staging step 2: a probe or seed account name is recorded only after its `INSERT`
          succeeded; on a duplicate name nothing is recorded and the variable is unset. Control flow checked
          in bash and zsh with stub commands.
        - §3 steps 2, 5 and 9, §4 preamble and step 2: the rollback images are tagged
          `pre-upgrade-<DOCKER_IMAGE_TAG>-<short commit>` instead of the shared `pre-upgrade`, and the kit
          records both tags (`IMAGE_TAG`, `ROLLBACK_TAG`). Control flow checked the same way.
        - §3 step 9 and §4 step 6: every reopen time is appended to `$KIT/REOPEN_TIMES`.
        - "If a check fails after the reopen": the console logs are saved before the realm is closed again; an
          empty query result is inconclusive; logs, `last_ip` and the `pre-restore` backup are named as
          further evidence; a rollback always starts at §4 step 1.
        - `deploy/clientprobe.py`: usage errors (exit 64) are detected before any connection, exit 1 always
          means a failed network or protocol step, a truncated realm list is rejected, and
          `--create-character` / `--delete-character` verify the final character list.

      **First rehearsal** (2026-12-24, earlier; `d2fc655` → `a62a181` → `d2fc655`, same Mac): the maintenance
      sequence, the refusal of a daily backup, the restore and both reopens passed with an earlier draft of the
      probe. It did not close this item: staging was a fresh deploy with no characters, the probe steps of §3
      and §4 were written afterwards, both reopens ran as `up -d --no-build`, and the announce was skipped. Its
      teardown showed that an exported `MORPHDECK_REPO_ROOT` makes `deploy/*.sh` of another checkout act on the
      wrong one; §4 says to unset it.
- [ ] **H2** Choose and set real secrets (`deploy/.env`; rotate an existing volume per §2), realm name and public
      address (`realmlist`). *Decided 2026-12-06:* the secrets are generated on the production host (§2 step 1) and
      never leave it. The realm address is the host's public address. Neither is recorded in this public repository.
- [ ] **H3** Hosting, DNS, firewall (3724 and 8085 only); acknowledge the unencrypted-protocol caveat. *Host
      decided 2026-12-24:* the owner's Mac (Docker Desktop), after the shared
      Linux host first chosen on 2026-12-06 proved too tight on disk and RAM. Caveat acknowledged: the game
      protocol isn't encrypted in transit. **Open until** the router forwards TCP 3724 and 8085 to the Mac, and a
      client on the home network and a client outside it have both connected. `realmlist.address` carries the
      public address; `localAddress`/`localSubnetMask` stay at their defaults, because under Docker Desktop the
      authserver cannot tell LAN clients from outside ones (§2 step 8). Everybody receives the public address, so
      players on the home network depend on the router supporting NAT loopback (hairpin NAT); that is not
      confirmed yet.
- [x] **H4** Decide whether to graft upstream git history (`UPSTREAM.md` §4). *Decided 2026-12-06: not now.* Core
      updates use the no-history procedure (`UPSTREAM.md` §3); the graft stays available later.
- [x] **H5** Legal/ToS decision on running a 3.3.5a realm. *Decided 2026-12-06 by the owner:* private and
      invite-only. No public listing, advertising or donations. Accounts are created only by a GM from the
      worldserver console (§2 step 7); there is no self-registration. A public realm would reopen this item.
- [x] **H6** Decide the disposition of the external WoWee client checkout (push or archive). *Decided 2026-12-06:
      deferred, not a launch blocker.* The checkout is neither pushed nor archived yet. Nothing deployed depends on
      it; the in-repo WoWee lane (`tools/wowee`, `scripts/morphdeck-wowee`) stays as it is.
