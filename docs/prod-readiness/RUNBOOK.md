# MorphDeck realm — operations runbook

Scope: one AzerothCore 3.3.5a realm with `mod-morphdeck`, run with Docker Compose from this repository.
Spec: `SPEC-M3-ops-deployment.md`. Upstream provenance and core updates: `UPSTREAM.md`.

**Execution status of the commands in this document.** Only these were executed by the agent that wrote it
(2026-12-06, Docker Compose v5.2.0, no stack running): the `docker compose ... config` validations in §1, the
`bash -n` / `shellcheck` checks of `deploy/*.sh`, `deploy/{backup,restore,smoke}.sh` against a **mocked**
`docker` binary, and `deploy/init-dirs.sh` as a non-root user against scratch directories (its `sudo`/`chown` path
was not run). Every other command is marked *(not executed by the agent)* per section; run it yourself the first
time with care. Later, §3, §4 and "Rehearsing on staging" were rehearsed on a staging stack (Docker Desktop on
a Mac): on 2026-12-24 as written in release `7b10554`, on 2026-12-25 as written in release `203ae3c`, after a
revision (reopen gate, closed check, staging overlay, probe credential after a restore), and the same day as
written in release `5dc255f`. That last run has the drills against the stack: the gate failing in four ways
and a retry after the correction, two closures that must not count as proven, and "If a check fails after the
reopen" three times, each followed by a rollback. New in it: `engine_check` against the Mac's engine, and a
`dck up -d` that failed after a passed gate, followed by the four steps of "Repeating the gate line" (§3
step 9, second case). Every check of that run passed, and it covers every criterion of H1b, which is closed
for release `5dc255f`. What the run showed, where its script differs from the text, and what was not exercised
(a Linux host, among others) is recorded under H1b in §11.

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
   `ac-authserver` and `ac-worldserver`. If the download fails (`ac-client-data-init` exits non-zero), run
   `dc up -d` again; it retries the download. The downloader writes its version marker only after the
   download, the unzip and the removal of the archive have all succeeded (`apps/installer/includes/functions.sh`,
   the `&&` chain that ends in `echo "INSTALLED_VERSION=$VERSION" > "$dataVersionFile"`), so a failed run does
   not count as installed. *(The failure was seen once, 2026-12-25, in an aborted H1b attempt. The saved
   transcript of that attempt shows only `FAIL §2 step 3`; the operator observed curl error 92 at the time, and
   no log of it was kept. The retry on the same checkout was not run: the next attempt started from a fresh
   checkout and completed.)*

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

*(not executed by the agent when written. Rehearsed as written in release `5dc255f` on 2026-12-25, on a staging
stack under Docker Desktop on a Mac: every check of the run passed, with nobody online. That run included the
gate functions, the closed check in step 8, the record in step 7 and the gated reopen in step 9. As drills in
step 9 it also showed the gate failing on the smoke command, on a failing timestamp query, on a timestamp query
that succeeds but prints an HTML table, and on the append, a retry of the gate line after the correction, and
`closed_check` rejecting a failed `docker port` and a world-only refusal. "If a check fails after the reopen"
ran three times as a drill, once after this section's reopen. The repeat after a failed `up -d` (step 9,
"Repeating the gate line", second case) ran once in that run, in §4 step 6 with `dckm` and `dck`, not with
this section's `dcm` and `dc`. Not run against a stack: a fix forward after a reopen, and a query that prints
nothing or two lines. Not rehearsed on a Linux host; branches that run did not take are untested. Record,
deviations and limits: H1b in §11)*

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
and `3724/tcp -> ...` / `8085/tcp -> ...` once open. Empty output alone proves nothing: a `docker port` that
fails (no such container, Docker not reachable) prints nothing on standard output too. The check counts only
if both commands also exited 0, which `closed_check` ("Gate functions" below) tests.

**Client probe.** `deploy/clientprobe.py` is a headless 3.3.5a (build 12340) client, Python 3 standard library
only. `login HOST PORT ACCOUNT [WORLD]` does what a game client does up to the character screen: SRP6 login on the
authserver, the realm list, world-server authentication (`AUTH_OK`; it sends the advertised realm's ID) and the
character list, whose names it prints. `WORLD` defaults to `realm`, the world address the realm list advertises;
`HOST:PORT` overrides it. It does not enter the world, so it does not replace a game client for gameplay checks
(H1). Exit status:

- 0 only after `AUTH_OK` and a character list that parsed completely. A truncated realm list is a failure.
- 1 when a network or protocol step failed, and only then. It prints `FAILED: <stage>: <error>`. The stage says
  how far the probe got:
  - `auth-connect`: the TCP connection to the authserver port failed. Nothing answered.
  - `auth`: the authserver answered, and the login or the realm list failed (unknown account, wrong password).
  - `world-connect`: the authserver completed the login and sent the realm list; the TCP connection to the world
    address then failed.
  - `world`: the world server answered, and its authentication or the character list failed.

  Exit 1 alone does not mean "closed". Closed is exactly a first output line that starts with `FAILED:
  auth-connect: ConnectionRefusedError`, **and** exit 1. `FAILED: world-connect: ConnectionRefusedError` is the
  opposite: the authserver answered a client, so the realm is **not** closed.
- 64 for a usage error: an empty `CLIENTPROBE_PASSWORD`; a bad `HOST` (unmatched brackets included), `PORT`,
  `ACCOUNT` or `WORLD`; or `--create-character` together with `--delete-character`. `ACCOUNT` is 1 to 17
  characters of `A-Z a-z 0-9 _` (17 is the core's `MAX_ACCOUNT_STR`), so an empty `$PROBE_ACCT` is a usage error
  too. These are checked before any connection is opened, so 64 proves nothing about the realm.

The procedure uses the probe twice: closed, it must fail with `FAILED: auth-connect: ConnectionRefusedError` and
status 1 (step 8); reopened, it must pass (step 9). It needs a test account, created in step 5 and deleted in
step 9.

The account's password is read from the environment variable `CLIENTPROBE_PASSWORD`. What that protects: the
password is not in the probe's arguments (process list, shell history) and not in the SQL that `mksql` prints (a
salt and a verifier). What it does not: an exported variable is inherited by every process started from that
terminal, and its value appears in trace output if xtrace (`set -x`) is on. Step 5 therefore turns tracing off
before generating it, and step 9 unsets it. The account has level 0 and lives only for the procedure.

`--create-character NAME` and `--delete-character NAME` create and delete a character over the protocol, as the
client's character screen does, one of them per call. Both then read the character list again: `NAME` must be
in it after a create and absent after a delete, or the exit status is 1. They are for staging only ("Rehearsing
on staging" in §4), **never for the live realm**, where the procedure uses plain `login`. The reason was seen on
a live realm: if the reply to a create is cut off, the worldserver's in-memory character cache can miss the new
character. The server then ignores a later `--delete-character` without answering, which the probe reports as
`FAILED: world: ... timed out`, until a worldserver restart reloads the cache. Tests of the probe itself belong
on staging for the same reason.

Secondary, optional layer (not a substitute): `UPDATE acore_auth.realmlist SET allowedSecurityLevel = 1 WHERE id =
1;` lets only accounts of level ≥ 1 log in (the authserver re-reads it every `RealmsStateUpdateDelay` s). It lives in
`acore_auth`, so a restore (§4 step 4) puts back the value from the dump, and it must be reset to 0 by hand when
reopening; the port overlay has neither problem.

**Gate functions.** Steps 8 and 9, §4 step 6 and "If a check fails after the reopen" use two shell functions.
Paste this block once in every terminal that runs one of those steps (bash or zsh). It only defines them:

```bash
closed_check() {
  CLOSED_PORTS="$(docker port ac-authserver && docker port ac-worldserver)"; CLOSED_PORTS_RC=$?
  CLOSED_PROBE="$("$KIT/clientprobe.py" login 127.0.0.1 3724 "$PROBE_ACCT")"; CLOSED_PROBE_RC=$?
  printf 'docker port: status %s, output "%s"\n' "$CLOSED_PORTS_RC" "$CLOSED_PORTS"
  printf '%s\nprobe: exit %s\n' "$CLOSED_PROBE" "$CLOSED_PROBE_RC"
  if [ "$CLOSED_PORTS_RC" -eq 0 ] && [ -z "$CLOSED_PORTS" ] && [ "$CLOSED_PROBE_RC" -eq 1 ]; then
    case "$CLOSED_PROBE" in
      "FAILED: auth-connect: ConnectionRefusedError"*) echo "closed: proven"; return 0 ;;
    esac
  fi
  echo "closure NOT proven: stop here" >&2; return 1
}
reopen_gate() {
  [ "$#" -gt 0 ] && [ -d "$KIT" ] || { echo "reopen gate FAILED: no smoke command or no kit" >&2; return 1; }
  "$@" || { echo "reopen gate FAILED: smoke test exited $?. Do NOT reopen" >&2; return 1; }
  GATE_TIME="$(echo "SELECT NOW();" |
    docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec mysql -uroot -N')" ||
    { echo "reopen gate FAILED: the timestamp query failed. Do NOT reopen" >&2; return 1; }
  case "$GATE_TIME" in
    [0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]\ [0-9][0-9]:[0-9][0-9]:[0-9][0-9]) ;;
    *) echo "reopen gate FAILED: not one timestamp line: '$GATE_TIME'. Do NOT reopen" >&2; return 1 ;;
  esac
  printf 'reopen %s\n' "$GATE_TIME" >> "$KIT/REOPEN_TIMES" ||
    { echo "reopen gate FAILED: could not append to REOPEN_TIMES. Do NOT reopen" >&2; return 1; }
  echo "reopen gate passed: $GATE_TIME"
}
```

- `closed_check` returns 0 and prints `closed: proven` only if all of this holds: both `docker port` commands
  exited 0, they printed nothing, the probe exited 1, and the probe's output starts with `FAILED: auth-connect:
  ConnectionRefusedError`. It prints the statuses and the probe's output either way. Any other result prints
  `closure NOT proven`: `login OK`, another stage (`world-connect` above all), another error, exit 64, or a failed
  `docker port`.
- `reopen_gate <smoke command>` runs the smoke command and returns 0 only if three things succeeded: the smoke
  command exited 0; `SELECT NOW()` succeeded and returned exactly one line of the form `YYYY-MM-DD hh:mm:ss`; and
  the line `reopen <that time>` was appended to `$KIT/REOPEN_TIMES`. Only then does it print `reopen gate
  passed`. The reopen command is always written `reopen_gate ... && dc up -d` on one line, so it cannot run after
  a failed gate, also when a whole block is pasted.

`$KIT/REOPEN_TIMES` is the procedure's log of open windows, on the database's clock, never overwritten and never
edited by hand. A line `reopen <time>` is written by each passed gate, just before the reopen. A line `restore
<time>` is written by §4 step 4 after each restore (host clock, UTC; only its position in the file matters).

The control flow of both functions was checked 2026-12-25 in bash and zsh with stub commands in place of
`docker`, `clientprobe.py` and the smoke script. `closed_check`: refused at `auth-connect`, refused at
`world-connect`, `login OK`, another error with exit 1, exit 64, ports listed, and a failing `docker port`; only
the first printed `closed: proven`. `reopen_gate`: all three succeed, the smoke command fails, the query fails,
the query prints nothing or two lines, and the append fails; the reopen stub ran in the first case only. Against
a stack (H1b run for release `5dc255f`, 2026-12-25, §11): `closed: proven` thirteen times and `reopen gate
passed` five times, once before a `dck up -d` that failed (step 9, "Repeating the gate line");
`reopen_gate` failed on the smoke command (`false`), on the timestamp query (database paused), on a query that
exited 0 and printed one line of HTML (a `mysql` client option file in the container) and on the append
(read-only file), each time with no reopen and no `reopen` line; `closed_check` did not prove a closure with a
failing `docker port` and with a world-only refusal. The other cases above ran with stubs only, the query that
prints nothing or two lines among them.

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
       deploy/docker-compose.maintenance.yml deploy/docker-compose.staging.yml "$KIT/" &&
     echo "$PREV" > "$KIT/PREVIOUS_COMMIT" && echo "$IMAGE_TAG" > "$KIT/IMAGE_TAG" &&
     echo "$ROLLBACK_TAG" > "$KIT/ROLLBACK_TAG" && echo "kit: $KIT" || echo "kit NOT complete: stop here" >&2
   # expect: kit: /var/tmp/morphdeck-rollback-<timestamp>   (write the path down)
   ```

   `deploy/.env` is deliberately not copied: it is gitignored, so a checkout never removes it.
   `docker-compose.staging.yml` is used on a staging stack only ("Rehearsing on staging" in §4); the live realm
   never layers it.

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
   The H1b run of 2026-12-24 (§11) ran it against a database for the success case and for a duplicate name,
   with the same outcome.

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
   deploy/backup.sh --with-world pre-upgrade &&
     echo "$PROBE_ACCT" > "$KIT/BACKUP_PROBE_ACCOUNT" && [ -s "$KIT/BACKUP_PROBE_ACCOUNT" ] &&
     echo "backup taken; probe account in it: $(cat "$KIT/BACKUP_PROBE_ACCOUNT")" ||
     echo "backup NOT taken or probe account NOT recorded: stop here" >&2
   # expect: the backup's file name, then: backup taken; probe account in it: PROBE<digits>
   ```

   Note the printed file name. `$KIT/BACKUP_PROBE_ACCOUNT` names the probe account that this backup contains,
   with the password this terminal holds now. After a restore of this backup it is the only probe account
   whose password can still be valid (§4 step 5).

8. **Apply, closed to players:**

   ```bash
   dcm up -d
   closed_check
   # expect: docker port: status 0, output "" / FAILED: auth-connect: ConnectionRefusedError: ... /
   #         probe: exit 1 / closed: proven
   ```

   `closed_check` ("Gate functions" above) is the "a client cannot reach the realm list" check: the probe
   cannot even connect to the authserver, and Docker publishes neither port. Go on only after `closed: proven`.
   `closure NOT proven` means stop and find out why. The cases: `login OK`; `FAILED: world-connect: ...` (the
   authserver answered, so the realm is open at least on 3724); another error with exit 1; exit 64 (the probe
   connected to nothing); a `docker port` status other than 0 (empty output then says nothing); or a port
   listed. If players connect through a router, repeat the probe from outside against the public address.
   There the failure can be a timeout instead of a refusal, still at the `auth-connect` stage; any other stage
   means that something answered.

   Compose runs `ac-db-import` to completion before (re)starting the servers (`depends_on: condition:
   service_completed_successfully` in `docker-compose.yml`). `ac-db-import` is the only service that applies
   SQL: its image copies `modules/` (`apps/docker/Dockerfile`, db-import stage), while the worldserver and
   authserver images set `AC_UPDATES_ENABLE_DATABASES=0`.

9. **Check, then reopen:**

   ```bash
   docker logs ac-db-import           # lists the update files applied in this run
   docker logs -f ac-worldserver      # wait for World Initialized (Ctrl-C stops following)
   ```

   The gate and the reopen, as one line. `dc up -d` recreates auth and world **with** their ports, and runs
   only if the gate passed:

   ```bash
   reopen_gate deploy/smoke.sh --expect M2 && dc up -d
   # expect: SMOKE OK (M0, M1, M2) / reopen gate passed: <YYYY-MM-DD hh:mm:ss> / the containers recreated
   ```

   If it printed `reopen gate FAILED`, nothing was reopened and no reopen was recorded: stop here, see the
   first point below. Only after `reopen gate passed`:

   ```bash
   docker port ac-authserver; docker port ac-worldserver   # now 3724/tcp and 8085/tcp
   docker logs -f ac-worldserver      # the reopen restarted it: wait for World Initialized again
   "$KIT/clientprobe.py" login 127.0.0.1 3724 "$PROBE_ACCT"; echo "exit $?"
   # must pass: ... character list received: 0 character(s): - / exit 0
   ```

   Reopening recreates `ac-authserver` and `ac-worldserver` (a few seconds of restart; nobody is online, because
   nobody could connect). Every passed gate appends `reopen <time>` to `$KIT/REOPEN_TIMES`, also when this step
   is repeated after a fix: the recovery below needs the **earliest** one, so never overwrite that file. A
   repeat always starts at the gate line, never at a bare `dc up -d`.

   - A failure **before** `dc up -d` (`ac-db-import`, `World Initialized`, or `reopen gate FAILED`: the smoke
     test, the timestamp or the append): do **not** reopen. For the smoke test, `ac-db-import` or `World
     Initialized`, roll back (§4) while the realm is still closed; no player data is involved. If only the
     timestamp query or the append failed, the release is not at fault: see the first case below.
   - A failure **of** `dc up -d` itself, after `reopen gate passed` (Compose prints an error, for example
     `dependency failed to start: container ac-database is unhealthy`): see the second case below.
   - A failure **after** `dc up -d` (a port is missing, or the probe does not exit 0): the realm is open and
     players may already be writing. Do not go to §4 directly: follow "If a check fails after the reopen" below.

   **Repeating the gate line.** The two cases need different steps. In §4 step 6, read `dck` for `dc` and
   `dckm` for `dcm`, and use that step's gate line.

   - **Only the gate's timestamp query or its append failed.** The gate printed `reopen gate FAILED`, no `up`
     ran, no `reopen` line was written, and the servers are still running closed. Correct the cause (database
     container, kit directory). Check that the database reports healthy:

     ```bash
     docker inspect -f '{{.State.Health.Status}}' ac-database
     ```

     It must print `healthy`. Then run the gate line again (`reopen_gate deploy/smoke.sh --expect M2 && dc up -d`). The
     health check matters because `ac-db-import`, `ac-authserver` and `ac-worldserver` depend on `ac-database` with
     `condition: service_healthy` (`docker-compose.yml`): while it reports `unhealthy`, the `dc up -d` after the passed
     gate is refused, which is the next case. *(In the H1b run for `5dc255f` (§11) the database had been paused for the
     timestamp drill; the check printed `healthy` before the retry, and the retry passed.)*
   - **The `dc up -d` after a passed gate failed.** The gate has already appended a `reopen` line, and Compose
     may have recreated the game containers before it stopped. Count that line as a window that was possibly
     open: leave it in `$KIT/REOPEN_TIMES`, where it only moves the start time of a later recovery earlier.
     The servers may not be running either, and the gate's smoke test needs both. So waiting for `healthy`
     and repeating the gate line is not enough. In this order:

     1. Close again and prove it:

        ```bash
        dcm up -d
        closed_check
        ```

        Go on only after `closed: proven`, with the output that step 8 shows. If `dcm up -d` fails as well, correct what
        Compose reports (for an unhealthy database, wait until the check of point 3 prints `healthy`) and run both lines
        again.
     2. Wait for `World Initialized` (Ctrl-C stops following):

        ```bash
        docker logs -f ac-worldserver
        ```

     3. Check that the database reports healthy:

        ```bash
        docker inspect -f '{{.State.Health.Status}}' ac-database
        ```

        It must print `healthy`.
     4. Run the gate line again, with the same expected output as above:

        ```bash
        reopen_gate deploy/smoke.sh --expect M2 && dc up -d
        ```

     *(Seen 2026-12-25 in aborted H1b attempt 3: shortly after the database had been paused for a drill, `dc
     up -d` was refused after a passed gate with the error quoted above, and it left `ac-authserver` and
     `ac-worldserver` in the state `Created`, not running. These four steps were written afterwards.
     Their blocks carry no `#` comment. Their lines were fed 2026-12-25 to an
     interactive bash and to an interactive zsh without `interactive_comments`, with stub commands: each
     stub received the arguments as written, and the stub `dc up -d` ran only after a passing stub gate.
     Against a stack they ran once, in the H1b run for release `5dc255f` (§11), in the form of §4 step 6:
     `dckm`, `dck` and that step's gate line. A listener on 127.0.0.1:3724 made `dck up -d` fail after a
     passed gate, with `ports are not available: ... bind: address already in use`. Compose had started
     `ac-worldserver` before it stopped, and `ac-authserver` was left `created`. After the listener was
     removed, step 1 ended in `closed: proven`, the world initialized, the database reported `healthy`,
     and the gate line passed and reopened. The `reopen` line of the failed `up` stayed in the file, and
     the next recovery took it as its start time. No port watcher ran from the failed `up` to that
     closure. Not run against a stack: these steps with `dcm` and `dc`, an unhealthy database as the
     cause, and a `dcm up -d` that fails as well.)*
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
   file: step 5 records a name there only after it created the account, and §4 step 5 removes the names that a
   restore erased. After the detach, check that the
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
   case, and §4 step 6 ends with the same deletion.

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

   On staging, `dcm` and `dckm` are the staging definitions ("Rehearsing on staging" in §4).

   `env/dist/logs/Server.log` and `Errors.log` are overwritten by the start that closes the realm (§7), so the
   two saved files are the only logs of the open window. *(The two `docker logs` lines ran three times, in the
   drills of the H1b run for `5dc255f` (§11), once with `dcm` and twice with `dckm`: each time both files were
   written and not empty.)*

2. **Verify that it is closed:**

   ```bash
   closed_check
   # expect: docker port: status 0, output "" / FAILED: auth-connect: ConnectionRefusedError: ... /
   #         probe: exit 1 / closed: proven
   ```

   As in step 8: only `closed: proven` counts. `FAILED: world-connect: ...` means the authserver still answers
   clients, and a `docker port` status other than 0 means the empty output says nothing. Exit 64 means this
   terminal has no probe credential, so the probe showed nothing: get one first (§4 step 5 after a restore).

3. **Assess what was written while it was open.** Take the **earliest** reopen time since the databases were
   last in a known state: the first `reopen` line of `$KIT/REOPEN_TIMES` after the last `restore` line, or the
   first `reopen` line of the file if there is no `restore` line. A retry of step 9 adds a `reopen` line; the
   earlier windows count too. Each restore (§4 step 4) adds a `restore` line: it discarded what the windows
   before it wrote, so they no longer count.

   ```bash
   cat "$KIT/REOPEN_TIMES"
   T="$(awk '$1 == "restore" { t = "" } $1 == "reopen" && t == "" { t = $2 " " $3 } END { print t }' \
     "$KIT/REOPEN_TIMES")"
   case "$T" in
     [0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]\ [0-9][0-9]:[0-9][0-9]:[0-9][0-9])
       echo "first reopen since the current restore: $T" ;;
     *) unset T; echo "no reopen recorded since the last restore: stop and read REOPEN_TIMES" >&2 ;;
   esac
   ```

   Only if that printed a time:

   ```bash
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

   - Read the probe's `FAILED:` line first; its stage says where it stopped. Causes that are not defects of the
     release: `FAILED: auth: ... logon challenge refused` (the probe account does not exist in this database),
     `FAILED: auth: ... logon proof refused` (the password in this terminal is not the account's), `FAILED:
     world-connect: ...` with a refused or timed-out connection (the worldserver was still loading, or this
     machine cannot reach the advertised address: pass `127.0.0.1:8085`, §3 step 5). After a restore, the first
     two are what a probe credential erased by that restore looks like: redo §4 step 5. For the servers
     themselves: `docker logs ac-worldserver`, `docker logs ac-authserver`, `env/dist/logs/Errors.log`.
   - **Fix forward** when the cause is one of those, or can be corrected in place (configuration, `realmlist`,
     a missing probe account). Correct it while closed, then repeat step 9 (§4 step 6) from its gate line
     (`reopen_gate ... && dc up -d`; in §4 `... && dck up -d`). The gate applies in full on every repeat: no
     reopen without a passed smoke test, a valid timestamp and a recorded `reopen` line. No data is lost.
     The two cases of "Repeating the gate line" (§3 step 9) apply to this repeat as well:
     - **Only the gate's timestamp query or its append failed:** correct the cause, check that `ac-database`
       reports `healthy` (the `docker inspect` line there), then run the gate line again. Do the same
       health check before the first repeat if the database container was stopped, restarted or paused
       during the correction.
     - **The `dc up -d` (`dck up -d`) after a passed gate failed:** a `reopen` line was written, so that
       window counts as possibly open. Close again with `dcm up -d` (in §4: `dckm up -d`) and prove it with
       `closed_check`, wait for `World Initialized`, check that `ac-database` reports `healthy`, and only
       then run the gate line again. Point 3 above already takes the earliest `reopen` line, so the
       assessment covers that window.
   - **Roll back** (§4) only for a defect of the release that cannot be corrected in place. The restore returns
     every database to the `pre-upgrade` backup, so it **discards every write of the open windows**, those
     found in point 3 and those it could not show. `restore.sh` keeps a copy of them in its `pre-restore`
     backup, but nothing merges them back: tell the affected players before you restore. Start §4 at its
     step 1: point 1 above left the servers running under the maintenance overlay, and `restore.sh` refuses to
     run while `ac-worldserver` or `ac-authserver` is running.
   - If the failure came after §4's own reopen, the old release is already running on the restored data.
     Rolling back again also starts at **§4 step 1** (stop the servers). Steps 2 and 3 change nothing the
     second time; step 4 restores the same `pre-upgrade` backup, with the same loss, takes another
     `pre-restore` backup and writes another `restore` line. That restore also erases every probe account
     created after the `pre-upgrade` backup, the one from the previous pass of §4 step 5 included, while this
     terminal still holds its name and password. Do §4 step 5 again in full: it drops that credential and
     the erased names.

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

*(not executed by the agent when written. Rehearsed as written in release `5dc255f` on 2026-12-25, on a staging
stack under Docker Desktop on a Mac: every check of the run passed, with nobody online. The section ran three
times in that run, each time from step 1 after a drill of "If a check fails after the reopen": first after the
upgrade's reopen, then after its own reopen, twice. So the `restore` line of step 4 and step 5 each ran three
times, with the staging overlay. Step 6 completed three reopens, one in each pass. Its gate passed four times
and the closure was proven four times: once in each pass, and once more each in the first pass, where an `up`
failed after a passed gate and the repeat closed again, proved the closure and reopened. Step 5 took each of its
branches once: `probe credential valid`, a fresh account from a new terminal, and a credential erased by the
restore. In the first pass the `dck up -d` of step 6 was made to fail after a passed gate (a listener held
127.0.0.1:3724), and the second case of "Repeating the gate line" (§3 step 9) followed as written and
reopened; no port watcher ran during that repeat. Not run: the rebuild in step 3 and a failing gate in step 6
(the gate's failures were shown in §3 step 9). The refused restore was compared on sampled values only, and so
was the world database after each rollback. Not rehearsed on a Linux host; branches that run did not take are
untested. Record, deviations and limits: H1b in §11)*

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

In a new terminal, also paste the "Gate functions" block of §3 (`closed_check`, `reopen_gate`). On a **staging**
stack, replace `dck` and `dckm` now with the staging definitions ("Rehearsing on staging", step 7), before any
other command of this section.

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
   CONFIRM_RESTORE=yes "$KIT/restore.sh" --rollback var/backups/acore-<timestamp>-pre-upgrade.sql.gz && {
     printf 'restore %s\n' "$(date -u +%Y-%m-%dT%H:%M:%SZ)" >> "$KIT/REOPEN_TIMES" &&
       echo "restore recorded in REOPEN_TIMES" ||
       echo "restored, but NOT recorded: repeat the printf line alone before step 5" >&2; }
   # expect: ... Restore complete ... / restore recorded in REOPEN_TIMES
   ```

   The `restore` line marks the boundary in `$KIT/REOPEN_TIMES`: `reopen` lines above it belong to windows whose
   writes this restore discarded. "If a check fails after the reopen" (§3) reads the first `reopen` line below
   the last `restore` line. Nothing is recorded when `restore.sh` refuses or fails.

   `--rollback` checks, before it takes any backup or imports anything, that the dump contains exactly
   `acore_auth`, `acore_characters` and `acore_world` (and is complete: ends in `Dump completed`). A daily backup
   (no `acore_world`) is refused with `REFUSED (--rollback)` and nothing is changed: find the `--with-world`
   `pre-upgrade` file. Only then does it take its own `pre-restore` backup of the same databases (the copy of the
   failed release's data, for forensics) and restore. Its closing hint points to step 6 for the closed start.
5. **Set up the probe credential** now: after **every** restore, before the first probe. Do all of this step
   again each time step 4 ran, also when §4 is repeated. The restored `acore_auth` holds exactly the accounts of
   the `pre-upgrade` backup. So:

   - The probe account of §3 step 5 is back, with the password it had then. Its name is in
     `$KIT/BACKUP_PROBE_ACCOUNT` (§3 step 7).
   - Every probe account created **after** that backup is gone. That includes the fresh account of an earlier
     pass of this step. Its name and password may still be set in this terminal; they are worth nothing now.

   First reconcile `$KIT/PROBE_ACCOUNTS` with the database (it is running; the servers are stopped). The block
   keeps the names of the list that exist as accounts now, and drops the others:

   ```bash
   PRESENT="$(echo "SELECT username FROM acore_auth.account;" |
     docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec mysql -uroot -N')" &&
     [ -n "$PRESENT" ] && [ -s "$KIT/PROBE_ACCOUNTS" ] && {
       printf '%s\n' "$PRESENT" | grep -Fx -f "$KIT/PROBE_ACCOUNTS" > "$KIT/PROBE_ACCOUNTS.new"
       [ "$?" -le 1 ]; } && mv "$KIT/PROBE_ACCOUNTS.new" "$KIT/PROBE_ACCOUNTS" &&
     echo "probe accounts present after the restore: $(tr '\n' ' ' < "$KIT/PROBE_ACCOUNTS")" ||
     echo "PROBE_ACCOUNTS NOT reconciled: stop here" >&2
   unset PRESENT
   # expect: probe accounts present after the restore: PROBE<digits>
   ```

   The list can only shrink here: a name is in the result only if it was in the list before (so §3 step 5 or
   this step created that account) and the account exists now. The cleanup in step 6 therefore still deletes
   only accounts that the procedure created and that exist.

   Then decide whether this terminal's credential survived the restore. Only the backup's own account can:

   ```bash
   set +x
   BACKUP_ACCT="$(cat "$KIT/BACKUP_PROBE_ACCOUNT")"
   if [ -n "$BACKUP_ACCT" ] && [ "$PROBE_ACCT" = "$BACKUP_ACCT" ] && [ -n "${CLIENTPROBE_PASSWORD:+set}" ]; then
     echo "probe credential valid after the restore: $PROBE_ACCT"
   else
     unset PROBE_ACCT CLIENTPROBE_PASSWORD
     echo "no valid probe credential: create a fresh account"
   fi
   ```

   - `probe credential valid`: same terminal as §3, and `PROBE_ACCT` is still the account of §3 step 5 with its
     password. Nothing to create.
   - `no valid probe credential`: the password is lost (new terminal, or unset in §3 step 9), or the terminal
     held an account that the restore erased. The block has unset both variables. Create a fresh account under
     a new name: run the first block of §3 step 5 (`set +x` ... `fi`), then its second block (`PROBE_SQL=...`
     ... `unset PROBE_SQL`), which must print `created and recorded`. As in §3 step 5, the name is recorded
     only after its `INSERT` succeeded. Skip the third block (`login`): the realm is closed.
     `$KIT/PROBE_ACCOUNTS` now lists the restored name and the new one; both exist, and both are deleted at the
     end of step 6.

   Check before going on (prints the name, never the password):

   ```bash
   set +x; [ -n "$PROBE_ACCT" ] && [ -n "${CLIENTPROBE_PASSWORD:+set}" ] &&
     grep -Fxq "$PROBE_ACCT" "$KIT/PROBE_ACCOUNTS" && echo "probe credential: $PROBE_ACCT" ||
     echo "NO usable probe credential: redo this step" >&2
   ```

   The control flow of the three blocks was checked 2026-12-25 in bash and zsh with stub commands: a list with
   an erased name, an empty account list, a failing query, a missing list; and a credential that is the
   backup's, a different name, no password, and no `BACKUP_PROBE_ACCOUNT` file. Against a database (H1b run
   for `5dc255f`, §11) they ran three times: with the backup's credential still in the terminal (`probe
   credential valid`), with a list that held only the restored name and no credential in the terminal, and
   with a list that held an erased name while the terminal still held its credential.

6. Start **closed**, verify, then reopen:

   ```bash
   dckm up -d
   closed_check
   # expect: docker port: status 0, output "" / FAILED: auth-connect: ConnectionRefusedError: ... /
   #         probe: exit 1 / closed: proven
   docker logs ac-db-import           # should apply nothing new: the world updates table matches $PREV
   docker logs -f ac-worldserver      # wait for World Initialized (Ctrl-C stops following)
   ```

   Go on only after `closed: proven` (§3 step 8 lists what else can come out, and why `world-connect` is not
   closed). Then the gate and the reopen, as one line; `dck up -d` runs only if the gate passed:

   ```bash
   reopen_gate deploy/smoke.sh && dck up -d
   # expect: the old release's smoke result / reopen gate passed: <YYYY-MM-DD hh:mm:ss> / containers recreated
   ```

   If it printed `reopen gate FAILED`, nothing was reopened: stay closed and find out why. If the gate passed
   and `dck up -d` itself failed, a `reopen` line was written and the servers may not be running: follow the
   second case of "Repeating the gate line" (§3 step 9) with `dckm`, `dck` and this step's gate line. Only
   after `reopen gate passed` and a completed `dck up -d`:

   ```bash
   docker port ac-authserver; docker port ac-worldserver   # now 3724/tcp and 8085/tcp
   docker logs -f ac-worldserver      # the reopen restarted it: wait for World Initialized again
   "$KIT/clientprobe.py" login 127.0.0.1 3724 "$PROBE_ACCT"; echo "exit $?"
   # must pass: ... character list received ... / exit 0
   ```

   The probe is the kit's copy (§3 step 5), because the old release's `deploy/` may not have it. The gate is
   the one of §3 step 9: smoke exit 0, one valid timestamp line, and the `reopen` line appended. A repeat of
   this step after a fix starts at the gate line, never at a bare `dck up -d`.

   If a port is missing or the probe fails **after** `dck up -d`, the realm is open: follow "If a check fails
   after the reopen" (§3) with `dckm` / `dck`. Do not restore again on the strength of a probe failure. If that
   recovery does end in another rollback, it starts at step 1, and step 5 is done again in full after the
   restore: the fresh account that step 5 created this time will be gone.

   Smoke-test with the **old release's own** `deploy/smoke.sh` if it has one (`deploy/smoke.sh`, as above); the
   kit's copy encodes the new release's content expectations (e.g. the Wind Curl spell) and can fail on a correct
   rollback. If the old release has no smoke script, check `World Initialized`, `docker logs ac-db-import` and a GM
   login through an SSH tunnel to the host; `reopen_gate` still needs a command, so pass `true` in its place
   (`reopen_gate true && dck up -d`): the timestamp and the `reopen` line are then still required.

   When the probe has passed, clean up **here**, as in §3 step 9: `account delete <name>` for **every** name in
   `$KIT/PROBE_ACCOUNTS` (the restore brought back an account that §3 had already deleted; step 5 removed the
   names the restore erased), then `unset CLIENTPROBE_PASSWORD PROBE_ACCT`. This is the only place that deletes
   the probe accounts after a rollback, on staging too. The rollback images and `$KIT` are removed as in §3
   step 9, once the rollback has settled.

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

**Staging publishes its game ports on 127.0.0.1 only.** A staging stack answers on the main realm's ports, and a
staging database restored from a production backup holds real players' accounts. Every compose command on
staging therefore layers `deploy/docker-compose.staging.yml` after the production override: it binds 3724 and
8085 to the host's loopback, whatever `realmlist.address` says. The maintenance overlay, layered after it,
still closes both ports. This applies from the first `up` on, in both branches below, and before any backup
from production is restored. Step 0 sets it up.

**What the loopback publication gives depends on the Docker installation.** The overlay fixes the address the
ports are published on, and `staging_ports` (step 0) checks that address. Neither tests who can reach it.

- **Docker Desktop on a Mac**, which the rehearsals used: the loopback checks recorded in §11 were made there
  and stand for that setup. None of them was made from another machine.
- **Docker Engine on Linux** (not rehearsed): Docker documents that in releases older than 28.0.0, hosts
  within the same L2 segment (for example, hosts connected to the same network switch) can reach ports
  published to localhost. Source: <https://docs.docker.com/engine/network/port-publishing/#publishing-ports>.
  On such an engine the overlay does not keep a machine on the same network segment away from staging's
  ports.

**Prerequisite on Linux, before staging restores a production backup:** Docker Engine 28.0.0 or later, with the
default isolation of the bridge network. The same page describes that default: the gateway mode `nat`, in which
a port published on a loopback address cannot be reached by remote hosts, and no daemon option
`allow-direct-routing`. The compose files of this repository set no gateway mode. Check the engine first:

```bash
engine_check() {
  ENGINE="$(docker version --format '{{.Server.Version}}')" || {
    echo "engine check FAILED: docker version failed. Do NOT restore a production backup here" >&2
    return 1
  }
  case "$ENGINE" in
    *[!0-9.]* | *.*.*.* | .* | *. | *..*) ENGINE_MAJOR="" ;;
    *.*.*) ENGINE_MAJOR="${ENGINE%%.*}" ;;
    *) ENGINE_MAJOR="" ;;
  esac
  if [ -z "$ENGINE_MAJOR" ]; then
    echo "engine check FAILED: '$ENGINE' is not a stable MAJOR.MINOR.PATCH version." \
      "Do NOT restore a production backup here" >&2
    return 1
  fi
  if [ "$ENGINE_MAJOR" -lt 28 ]; then
    echo "engine check FAILED: $ENGINE is older than 28.0.0. Do NOT restore a production backup here" >&2
    return 1
  fi
  echo "engine $ENGINE: 28.0.0 or later"
}
engine_check
# expect: engine <version>: 28.0.0 or later
```

`engine_check` returns 0 and prints that line only for a stable release: three groups of digits,
`MAJOR.MINOR.PATCH`, with `MAJOR` 28 or higher. Everything else returns 1 with `engine check FAILED` on
standard error: an older release, a pre-release such as `28.0.0-rc.1`, a version with a suffix that a
distribution package may add, an empty or unreadable value, and a failing `docker version`. Then upgrade the
engine first, or rehearse with the synthetic seed only (the second branch below), which puts no production
account on staging. If the engine is a 28.0.0 or later release whose version string the check does not
recognise, the check still fails: decide from the engine's release notes, not from this function. The check
reads the version only. It does not read the gateway mode or the daemon options: that part of the
prerequisite is not checked by this block. *(Checked 2026-12-25 in
bash and zsh on a Mac with a stub `docker`. Status 0 with the pass line: 28.0.0, 28.1.2, 29.0.0 and 100.0.0.
Status 1 with a message and no pass line: 27.5.1, 9.9.9, `28.0.0-rc.1`, `28.0.0+dfsg1`, `28.0`,
`unknown`, an empty string, two lines, and a `docker version` that exits 1 after printing `28.0.0`. Against a
real engine it ran once, as written, in the H1b run for release `5dc255f` (§11): under Docker Desktop on a Mac
it printed `engine 29.6.1: 28.0.0 or later` with status 0. The prerequisite is written for Linux and that
engine was a Mac's, so this shows the pass case on a real `docker version` and nothing more; the failing cases
ran with the stub only. Not run on a Linux host, and nothing here tested from a second machine whether a
loopback port can be reached.)*

Staging's `deploy/.env` must set a `DOCKER_IMAGE_TAG` of its own (for example `staging`), different from the main
realm's. Both stacks use the same Docker daemon: with the same tag, staging's builds would replace the images
the main realm starts from. The rollback tag of §3 step 2 contains `DOCKER_IMAGE_TAG`, so with different tags a
rehearsal also leaves the rollback images of a production kit alone.

The rehearsal must start from data of the **old** release that came out of a backup and contains a character you
know, so that the rollback can be seen to bring that character back.

- **Production still runs the old release:** take `deploy/backup.sh` there, copy the file into staging's
  `var/backups/`, and pick a character you know is in it. Do step 0, then steps 4 to 6 below with that file
  (skip step 4 if staging was never deployed). Step 5's `staging_ports` check must have printed `127.0.0.1
  only` before the restore in step 6; on Linux the engine check above must have passed too. Right after the
  restore, set staging's `realmlist.address` to `127.0.0.1` (§2 step 8): the dump carries production's address,
  and the probe would follow it. Wherever the steps check the
  character with `seedprobe`, use SQL instead (`SELECT guid, name FROM acore_characters.characters WHERE name =
  '<name>';`): the probe cannot log in to a player's account.
- **No production data at the old release** (production already runs the new release, or does not exist yet):
  make the backup on staging itself, steps 0 to 6. This is the synthetic-seed branch.

0. **Both branches, first:** in the staging checkout, in the terminal that will run the whole rehearsal, and
   before any `dc` command. Do **not** paste the `dc`/`dcm` definitions from the top of this document here. The
   staging checkout is at the old release, which has neither the probe nor the staging overlay, so both come
   from the release you will install (`git fetch` it first):

   ```bash
   unset STAGING_OVERLAY
   SEED_DIR="$(mktemp -d)" &&
     git show '<new release>:deploy/clientprobe.py' > "$SEED_DIR/clientprobe.py" &&
     git show '<new release>:deploy/docker-compose.staging.yml' > "$SEED_DIR/docker-compose.staging.yml" &&
     [ -s "$SEED_DIR/clientprobe.py" ] && [ -s "$SEED_DIR/docker-compose.staging.yml" ] &&
     STAGING_OVERLAY="$SEED_DIR/docker-compose.staging.yml" && echo "staging overlay: $STAGING_OVERLAY" ||
     echo "staging overlay NOT ready: stop here" >&2
   dc() {
     [ -s "$STAGING_OVERLAY" ] || { echo "dc: no staging overlay, nothing run" >&2; return 1; }
     docker compose --env-file deploy/.env -f docker-compose.yml -f deploy/docker-compose.prod.yml \
       -f "$STAGING_OVERLAY" "$@"
   }
   dcm() { dc -f deploy/docker-compose.maintenance.yml "$@"; }
   staging_ports() {
     STAGING_PUB="$(docker port ac-authserver && docker port ac-worldserver)" ||
       { echo "staging ports NOT checked: docker port failed. Close: dcm up -d" >&2; return 1; }
     printf '%s\n' "$STAGING_PUB"
     [ "$(printf '%s\n' "$STAGING_PUB" | grep -c -- '-> 127\.0\.0\.1:')" -eq 2 ] &&
       [ "$(printf '%s\n' "$STAGING_PUB" | grep -vc -- '-> 127\.0\.0\.1:')" -eq 0 ] &&
       echo "staging ports: 127.0.0.1 only" ||
       { echo "staging ports NOT 127.0.0.1 only: close now (dcm up -d; in §4 dckm up -d)" >&2; return 1; }
   }
   # expect: staging overlay: <temporary directory>/docker-compose.staging.yml
   ```

   The order of the files is fixed: `docker-compose.yml`, the production override, the staging overlay, and
   the maintenance overlay last where the stack is closed (`dcm`). `dc` refuses to run without the overlay
   file. `staging_ports` passes only if `docker port` succeeded for both containers and listed exactly two
   publications, both on 127.0.0.1. Run it after **every** start that opens staging: steps 1, 5 and 6, and
   both reopens in step 7. If it fails, close staging and find out why before anything else. *(Checked
   2026-12-25 in bash and zsh with a stub `docker`: two loopback lines pass; a line on another address, one
   line only, no output and a failing `docker port` do not. `docker compose config` with the three files
   showed `127.0.0.1:3724` and `127.0.0.1:8085`, and no published port with the maintenance overlay added.
   Against a stack, in the H1b run for `5dc255f` (§11), the seven scheduled `staging_ports` checks passed
   (three starts, four reopens). The extra worldserver restart of the world-only drill had no port check,
   and neither had the `dck up -d` that failed in the listener drill after it had started `ac-worldserver`.
   The failing cases were not run there.)*
1. Check out the old release in the staging checkout and deploy it (§2 steps 1 to 6), with the `dc` of step 0.
   Then `staging_ports` must print `staging ports: 127.0.0.1 only`.
2. Create a seed account with SQL (the probe's `mksql`), then a known character over the protocol (the probe's
   `--create-character`). The probe is the one of the release you will install; the old release may not have
   it. The seed account is separate from the probe account that §3 step 5 creates later, and keeps its own
   password in a variable that is not exported:

   ```bash
   set +x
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
   databases. `staging_ports` must print `staging ports: 127.0.0.1 only`; do not restore anything before it
   does. Synthetic-seed branch: check that the seed account is gone: `seedprobe login 127.0.0.1 3724
   "$SEED_ACCT"; echo "exit $?"`
   must fail with `FAILED: auth: ... logon challenge refused, error 4` and exit 1. That shows that the account can no
   longer authenticate. It does not look at the character table; for that, `SELECT COUNT(*) FROM
   acore_characters.characters;` must print 0.
6. Restore the backup in normal mode (no `--rollback`: a plain backup has no `acore_world`, and the world database
   was just rebuilt by the same release):

   ```bash
   dc stop ac-worldserver ac-authserver
   CONFIRM_RESTORE=yes deploy/restore.sh var/backups/acore-<timestamp>-rehearsal-seed.sql.gz
   dc up -d && docker logs -f ac-worldserver                # wait for World Initialized
   staging_ports
   seedprobe login 127.0.0.1 3724 "$SEED_ACCT"; echo "exit $?"
   # expect: staging ports: 127.0.0.1 only
   # expect: character list received: 1 character(s): Rehearsal / exit 0
   ```

   Staging now holds old-release data restored from a backup, with a known character. (With a production
   backup, the `seedprobe` line is the SQL check of the first branch above.)
7. Upgrade with §3 and roll back with §4, **exactly as written**, in one terminal, with the kit's
   `clientprobe.py`. Note every step you had to change. Two things are specific to staging. `dc` and `dcm`
   stay the ones of step 0. And right after pasting the §4 preamble, replace its `dck` and `dckm` with these,
   which add the kit's copy of the staging overlay in the same order:

   ```bash
   dck() {
     [ -s "$KIT/docker-compose.staging.yml" ] || { echo "dck: no staging overlay, nothing run" >&2; return 1; }
     docker compose --env-file deploy/.env -f docker-compose.yml -f "$KIT/docker-compose.prod.yml" \
       -f "$KIT/docker-compose.staging.yml" "$@"
   }
   dckm() { dck -f "$KIT/docker-compose.maintenance.yml" "$@"; }
   ```

   After each of the two reopens (§3 step 9, §4 step 6), first check the ports, then the known character,
   above all after the rollback's reopen:

   ```bash
   staging_ports
   seedprobe login 127.0.0.1 3724 "$SEED_ACCT"; echo "exit $?"   # must list Rehearsal / exit 0
   # expect: staging ports: 127.0.0.1 only, then the character list
   ```

   After the §4 reopen, that line is the evidence that a restored character survives upgrade and rollback.
8. Clean up. The probe accounts are not deleted here: §4 step 6 did that, before this step.
   - **Synthetic-seed branch only** (step 2 created the seed; `echo "$SEED_ACCT"` prints its name): `seedprobe
     login 127.0.0.1 3724 "$SEED_ACCT" --delete-character Rehearsal`, then `account delete <seed account>` from
     the console with that name. If `SEED_ACCT` is empty, step 2 created no account: delete nothing. Then `unset
     SEED_PASSWORD SEED_ACCT`.
   - **Production-backup branch:** there is no seed account and nothing to delete over the protocol. The
     accounts and characters in staging's database are real players' data: delete no account from the console.
     After `dc down` below, remove staging's database volume as in step 4, so that no copy of them stays on the
     staging stack.
   - Both branches: the image and kit cleanup of §3 step 9. Take staging down (`dc down`, still with the `dc`
     of step 0), and only then delete `$SEED_DIR` and close this terminal. Bring the main realm back up in
     its own checkout from a **new** terminal, with the `dc` from the top of this document (`dc up -d`): the
     staging `dc` would publish the main realm on 127.0.0.1 only.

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
- **Hosting on a Mac with Docker Desktop (H3): the realm can go down unnoticed.** One outage was observed on
  the owner's Mac on 2026-12-24, during the H1b work: Docker Desktop and the realm stopped, and stayed down
  until Docker Desktop was started again. The host log shows a request to quit Docker Desktop from its GUI
  close to the VM's power-off message (`service pl061 failed: poweroff requested`), and Docker Desktop
  exiting with `ExitBadState`. The owner is not sure whether they quit it, so the cause is unknown. An
  earlier rehearsal attempt was aborted because the Docker daemon was unreachable; that shows nothing more
  than that. Whatever the cause, the consequence is the same. When Docker Desktop is not running, no container runs
  and nothing listens on 3724 or 8085: players get a refused connection. No independent realm-availability
  alert was configured, so nobody is told.
  The containers stay down until Docker Desktop is started again. They have `restart: unless-stopped`, so
  they are expected to start with it; confirm with `deploy/smoke.sh` (not tested as a recovery here).
  Recommended, none of it set up yet:
  - **A check from outside the Mac**, on a schedule, that alerts somebody. Either a TCP check on the
    authserver port (`nc -z <realm address> 3724`), or `deploy/clientprobe.py login` with a level-0 test
    account from another machine (§3 step 5 says how to carry the probe and its password over). The TCP
    check shows that something listens; the probe also shows that auth, realm list and world answer.
    A check that runs on the Mac itself is silent when the Mac is.
  - **Docker Desktop started at login:** the option in its General settings that starts it when you sign
    in. It acts at login, not at boot: after a reboot nothing starts until that user is logged in.
  - **A way to start it again without the desktop:** `open -a Docker` from a terminal or an SSH session
    of the logged-in user starts the application. Recent Docker Desktop versions also have a `docker
    desktop` command group (start, restart, status); check `docker desktop --help` on the installed
    version before relying on it. A scheduled job on the Mac that runs `docker info` and starts Docker
    Desktop when that fails would automate this; none has been written or tested here.
  - Neither of the last two tells anybody that the realm was down, and backups do not run while Docker is
    down (`deploy/backup.sh` needs the database container). The outside check is the part that matters.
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
- [x] **H1b** Rehearse the upgrade (§3) and rollback (§4) end to end on a staging stack. **Required** before the
      first production upgrade, and again whenever the deploy tooling changes (§4). **Done for release
      `5dc255f` on 2026-12-25**, on Docker Desktop on a Mac, with nobody online: one recorded run shows
      every criterion below against the staging stack, and the two steps that the record for `203ae3c`
      left open. The item opens again for any release that changes `deploy/`. It also opens again for any
      change to §3, §4 or the staging section that alters what the operator does or what counts as passing:
      a command, a step, a prerequisite, an expected output or a criterion, wherever in the section it is
      written. Only an edit that leaves both unchanged, such as a rehearsal record or a status note, does
      not reopen it. The edits that record this run change status notes only.

      **Summary.** A strict scripted run took "Rehearsing on staging", §3, "If a check fails after the
      reopen" and §4 as written in release `5dc255f`, and added drills for the failure cases that the
      criteria below name. Every check of the script passed (114 `PASS` lines, then the completion message;
      exit 0). The run's record follows: the criteria, what the run completed for each one, the two newly
      exercised steps, the other results, every difference between the script and the text, what was not
      exercised, and the known limits.

      **Why the item was open for `5dc255f`, and what remains.** Release `5dc255f` changed no file under
      `deploy/`. It added text to §3 step 9 (the repeat after a failed `up`: "Repeating the gate line",
      second case) and made the `engine_check` of the staging section stricter. Neither had run against a
      stack. This run has both (below), and it repeats every drill of the run for `203ae3c`. Nothing
      remains for the criteria. Two things qualify the result. In rollback pass 1 the interval from the
      start of the listener drill to the reopen had no port watcher, and in that interval the failed `dck
      up -d` had started `ac-worldserver` without the maintenance overlay. And everything under "Not
      exercised by the run" is still unrehearsed.

      **Where the evidence is.** The run's script, its transcript and its logs (port watchers, compose
      output, restores, builds) are kept by the owner in a folder outside this repository. The raw logs of
      the three runs before it, the recorded run for `203ae3c` among them, were in the Mac's temporary
      folder, which was cleared when the Mac rebooted on 2026-12-25: they are no longer available. The
      harness was rebuilt from the same versions for this run. This run is the evidence for `5dc255f`;
      what is said below about earlier runs rests on the records written at the time.

      **The criteria.** They were committed with release `203ae3c` and are unchanged:
      1. **Gated reopen** (§3 step 9, §4 step 6, `reopen_gate`). With the smoke command failing, with the
         timestamp query failing or returning something other than one `YYYY-MM-DD hh:mm:ss` line, and with
         the append to `$KIT/REOPEN_TIMES` failing: no `up` runs, the ports stay closed and no `reopen` line
         is written. With all three succeeding: `reopen gate passed`, one `reopen` line, ports published. The
         same on a repeat of the gate line after a fix.
      2. **Closed check** (§3 step 8, §4 step 6, recovery point 2, `closed_check`). `closed: proven` only with
         `FAILED: auth-connect: ConnectionRefusedError`, exit 1, and both `docker port` commands exiting 0
         with no output. Not proven when only the world port is closed (`FAILED: world-connect: ...`) and
         when `docker port` fails.
      3. **Staging on loopback.** Every staging command layers `docker-compose.staging.yml` (`dc`, `dcm`,
         `dck`, `dckm` of the staging section). After each start that opens staging, `staging_ports` prints
         `127.0.0.1 only`; under the maintenance overlay both ports are closed. The first such check passes
         before any restore.
      4. **Probe credential across a repeated rollback** (§4 steps 4 and 5). After the first restore, the
         "no valid probe credential" branch creates a fresh account. The rollback is then repeated from §4
         step 1: the second restore erases that account, step 5 drops its name from `$KIT/PROBE_ACCOUNTS` and
         its credential from the terminal, and a new one is created. `$KIT/REOPEN_TIMES` has one `restore`
         line per restore, and the recovery's `awk` line returns the first `reopen` after the last one. The
         same-terminal branch (`probe credential valid`) is shown once. The cleanup deletes exactly the names
         left in `$KIT/PROBE_ACCOUNTS`, each of which exists.

      **Evidence per criterion (run of 2026-12-25 for `5dc255f`).** All four criteria are met. All of this
      is against the staging stack, not against stub commands. The gate drills ran in §3 step 9, between
      the closed start of step 8 and the reopen.
      1. **Gated reopen.**
         - Smoke command failing: the gate line ran with `false` as the smoke command. It printed `reopen
           gate FAILED: smoke test exited 1. Do NOT reopen`, and the `dc up -d` after `&&` did not run.
         - Timestamp query failing: `ac-database` was paused and `reopen_gate true` ran. `docker exec` was
           refused, and the gate printed `reopen gate FAILED: the timestamp query failed. Do NOT reopen`.
           In this drill the line was `reopen_gate true && echo REOPENED`, without `dc up -d`; nothing
           after `&&` ran.
         - Append failing: `$KIT/REOPEN_TIMES` was made read-only and the gate line ran with `true` as the
           smoke command. The shell printed `Permission denied`, the gate printed `reopen gate FAILED:
           could not append to REOPEN_TIMES. Do NOT reopen`, and `dc up -d` did not run.
         - Timestamp query succeeding with other output: a client option file,
           `/etc/mysql/conf.d/zz-drill.cnf` with the two lines `[mysql]` and `html`, was written in
           `ac-database`. The gate's own query command, run by itself, then exited 0 and printed one line,
           `<TABLE BORDER=1><TR><TR><TD><time></TD></TR></TABLE>`. The gate line `reopen_gate true && dc up
           -d` printed `reopen gate FAILED: not one timestamp line: '<TABLE ...>'. Do NOT reopen`, and `dc
           up -d` did not run. The file was removed, and the same query printed one timestamp line again
           (compared with the pattern). The gate's format check therefore ran on what the real `mysql`
           client printed in the real container, not on a stub's output.
         - After each of the four failures `$KIT/REOPEN_TIMES` held no line (0 before and after), and
           `closed_check` printed `closed: proven`.
         - Retry after the correction (database unpaused and healthy again, file writable, option file
           removed): the gate line
           as written, `reopen_gate deploy/smoke.sh --expect M2 && dc up -d`, printed `SMOKE OK (M0, M1,
           M2)` and `reopen gate passed: <time>`, and the `up` ran. `REOPEN_TIMES` then held exactly one
           `reopen` line, and `staging_ports` listed both ports.
         - The gate passed four more times, in §4 step 6 (the old release's `deploy/smoke.sh`, `dck`): once
           at the reopen of each rollback pass, and once more in pass 1, before the `dck up -d` that the
           listener drill made fail (below). For all five passed gates the script required the `SMOKE OK`
           text and the gate message; for the four reopens also the completed `up`, and for the fifth a
           failed one.
      2. **Closed check.**
         - `closed: proven` was printed thirteen times: §3 step 8, after each of the four gate failures,
           once more after the `docker port` drill, at recovery point 2 of each of the three recoveries, in
           §4 step 6 of each of the three passes, and after the `dckm up -d` that closed staging again in
           the listener drill. Each time the output showed `docker port: status 0, output ""`, `FAILED:
           auth-connect: ConnectionRefusedError` and `probe: exit 1`.
         - A failed `docker port`: `ac-authserver` was renamed while staging was closed. `closed_check`
           printed `docker port: status 1`, the same `auth-connect` refusal and exit 1, and `closure NOT
           proven: stop here`. The failed `docker port` was the only condition that differed from a proven
           closure. After the name was restored, it proved the closure again.
         - A world-only refusal: on the open staging realm the worldserver was stopped while the authserver
           kept answering. `closed_check` printed `login OK`, the realm line, `FAILED: world-connect:
           ConnectionRefusedError`, `probe: exit 1` and `closure NOT proven: stop here`. In that state
           `docker port` also listed the authserver's port, so two conditions of the function rejected at
           once; the run does not separate them.
      3. **Staging on loopback.** Every staging compose command went through the `dc`/`dcm` of staging
         step 0 or the `dck`/`dckm` of staging step 7. `staging_ports` printed two publications on 127.0.0.1
         and `staging ports: 127.0.0.1 only` seven times, at the seven checks the procedure schedules: after
         the starts of staging steps 1, 5 and 6 (the first two before any restore) and after each of the
         four reopens. Two more starts had no port check: the `dc start ac-worldserver` that ended the
         world-only drill, and the `dck up -d` that failed in the listener drill after it had started
         `ac-worldserver` (below). Under the maintenance overlay `docker port` printed nothing (item 2).
         At the end the main realm was started with the standard definition; `docker port` listed 3724
         and 8085 on all interfaces again.
      4. **Probe credential across a repeated rollback.** §4 ran three times. Each pass restored the same
         `pre-upgrade` backup and printed `restore recorded in REOPEN_TIMES`; after each restore the
         reconcile left only the backup's account in `$KIT/PROBE_ACCOUNTS`.
         - Pass 1, same terminal: it came straight from the §3 reopen, which the drill treats as failed, so
           the terminal still held the credential of the account that is in the backup. The decision block
           printed `probe credential valid after the restore: <name>`; no account was created, and the
           probe logged in with that credential after the reopen.
         - Pass 2, new terminal: both variables were unset beforehand. The block printed `no valid probe
           credential`; a fresh account was created and recorded, and the list then held two names.
         - Pass 3, erased credential: the restore erased the fresh account of pass 2 while the process
           still held its name and password. The reconcile dropped the name; the block printed `no valid
           probe credential` and unset both variables (checked empty); a new account was created and
           recorded.
         - The order differs from the criterion's wording: the first restore took the `valid` branch, the
           second the fresh one and the third the erased one. All three branches ran.
         - Each of the three recoveries read `$T` from the file as it then stood (`reopen`; `reopen restore
           reopen reopen`; `reopen restore reopen reopen restore reopen`). Each time `$T` was the first
           `reopen` after the last `restore`, compared with a second computation. In the second recovery
           that was the line of the gate whose `up` had failed, 12 s before the line of the real reopen:
           the earlier start time that §3 step 9 describes. At the end the file read `reopen restore
           reopen reopen restore reopen restore reopen` (compared).
         - The cleanup of §4 step 6 ran once, after pass 3. It deleted the two names left in the list from
           the console, each with the reply `Account deleted: <NAME>`; no `PROBE%` account was left
           (compared with 0).
      **The two steps exercised for the first time (same run).**
      - **`engine_check`** ran as written, after staging step 0 and before any restore, against the real
        engine: Docker Desktop on the Mac. It printed `engine 29.6.1: 28.0.0 or later` with status 0; the
        script required the status and the form of that line. The prerequisite is written for Linux, and
        this was a Mac's engine: the run shows the function passing on what a real `docker version`
        prints, and nothing about a Linux host or about who can reach a loopback port. The failing cases
        ran with a stub `docker` only. The run restored no production backup (synthetic-seed branch).
      - **The repeat after a failed `up`** ("Repeating the gate line", second case), in rollback pass 1 at
        §4 step 6, so with `dckm`, `dck` and that step's gate line:
        - Staging was closed and proven closed, `ac-db-import` had applied nothing, and the world was
          initialized. A listener was then started on 127.0.0.1:3724 (a Python socket).
        - The gate line `reopen_gate deploy/smoke.sh && dck up -d` printed `SMOKE OK (M0, M1, M2)` and
          `reopen gate passed: <time>`, and `dck up -d` failed: `Error response from daemon: ports are
          not available: exposing port TCP 127.0.0.1:3724 -> 127.0.0.1:0: listen tcp4 127.0.0.1:3724:
          bind: address already in use`. `ac-authserver` was left in the state `created`. The gate's
          `reopen` line stayed in `$KIT/REOPEN_TIMES` (`reopen restore reopen`, compared).
        - Compose's output shows `ac-worldserver` started before the error. That `up` ran without the
          maintenance overlay, so the world port was presumably published on 127.0.0.1 until step 1
          below. The script read neither the worldserver's state nor its ports at that point. This is
          the "possibly open" window of the text, and the reason why step 1 closes before anything else.
        - The listener was removed (checked: nothing answered on 3724). Then the four steps as written.
          Step 1: `dckm up -d` completed and `closed_check` printed `closed: proven`. Step 2: `World
          Initialized` appeared in the log of the recreated worldserver. Step 3: `ac-database` reported
          `healthy`. Step 4: the gate line printed `SMOKE OK (M0, M1, M2)` and `reopen gate passed:
          <time>`, and `dck up -d` completed.
        - Afterwards `staging_ports` printed `127.0.0.1 only`, the probe logged in, the seed login
          listed `Rehearsal`, and the world baselines matched, as in the other passes.
        - Not shown by this drill: the same steps with `dcm` and `dc` (§3 step 9); an unhealthy database
          as the cause, which is the case seen in aborted attempt 3, so the check of step 3 had nothing
          to wait for; and a `dckm up -d` that fails as well.
      **What this item asks for:** one run of §3 and §4 exactly as written, with `deploy/clientprobe.py` from the
      kit, on a staging stack restored from a recent backup that contains a known character ("Rehearsing on
      staging" in §4), with that character's restoration verified after the rollback. The run includes the
      maintenance sequence and its checks: stop → `deploy/backup.sh --with-world pre-upgrade` → `dcm up -d` →
      `closed_check` prints `closed: proven` → `reopen_gate deploy/smoke.sh --expect M2 && dc up -d` → ports
      listed, the probe logs in. Then the rollback path: `"$KIT/restore.sh" --rollback <daily backup>` is
      **refused** with nothing changed, `"$KIT/restore.sh" --rollback <pre-upgrade backup>` restores, §4 step 5,
      `dckm up -d`, `closed_check`, `reopen_gate deploy/smoke.sh && dck up -d`. The "3.3.5a client" of the
      closed check is the headless probe, as §3 step 8 defines it.

      **A strict harness:** it captures the exit status of every command it relies on; it accepts "closed" only
      as `closed: proven` from `closed_check` (`FAILED: auth-connect: ConnectionRefusedError`, exit 1, and
      `docker port` exiting 0 with no output); it compares every count it reports with an expected value and
      stops on a difference; it prints its completion message only if every check passed; and it uses the
      blocks of §3 and §4 unchanged, including the gate functions, the rollback tag and the probe account
      blocks.

      **Why several runs were needed.** The run of 2026-12-24 for release `7b10554` passed, and a review
      confirmed its results. The same review found four serious defects in the procedure itself, which that
      run could not show because nothing failed in it. §3, §4 and the staging section were revised for them
      on 2026-12-25 (release `203ae3c`): (1) the gated reopen, (2) the staged closed check, (3) staging on
      127.0.0.1 only, (4) the probe credential, `PROBE_ACCOUNTS` and the `restore` marker after every
      restore. Three runs of the revised procedure followed, each answering a review of the one before:
      the passing paths, then the failure cases, then the one drill still missing (a timestamp query that
      succeeds with other output). The last of them closed the item for `203ae3c`. Its review also asked
      for the stricter engine check and for separate steps after a failed `up`. Both are text of release
      `5dc255f`, which opened the item again. The run recorded here is the `203ae3c` run again, in full,
      against the text of `5dc255f`, with those two steps added. The owner's scope for closing this item:
      fix the four defects, record the review's medium findings as known limits (below), and pass one
      strict run of the revised procedure.

      **The run.** A script ran "Rehearsing on staging" steps 0 to 8 in one bash process on the owner's Mac
      (Docker Desktop), with nobody online. Step 7 held §3 with its drills, a recovery, and then §4 three
      times with a recovery after the first and the second pass. The script ends with exit 1 at the first
      check that fails; a failure also leaves a marker file, which the script looks for before it prints its
      completion message. Every SQL query of the script itself goes through one helper that fails on any
      MySQL error. Staging was a fresh clone with its own `deploy/.env`, compose project, database volume
      (`wow-game-staging_ac-database`) and image tag (`staging`). The old release was `d2fc655`, the new one
      `5dc255f`. Every probe connected to 127.0.0.1, and the staging realm advertised `127.0.0.1:8085`. For
      each probe and smoke result below, the script required the exit status and the quoted text together.

      Five attempts were aborted on 2026-12-25, before the recorded run for `203ae3c`. None of them is
      part of any result, and their logs are gone; they stay listed because the text refers to them:
      1. the `dc up -d` of the reopen failed after a passed gate; compose output was not logged at that time;
      2. the main realm was not running, so the announce into its console failed at the first step;
      3. `dc up -d` after the passed gate refused with `dependency failed to start: container ac-database
         is unhealthy`, shortly after the database-pause drill (this led to the health check now in §3
         step 9);
      4. the watcher counted samples taken after the reopen: a timing error of the harness, corrected by
         judging only samples before the gate's reopen time;
      5. the client-data download of §2 step 3 failed. The saved transcript shows only `FAIL §2 step 3`;
         the operator observed curl error 92 (an HTTP/2 stream that was not closed cleanly) at the time.

      Other results of the run:
      - Staging steps 0 to 6 (synthetic-seed branch): the overlay and the probe were taken from `5dc255f`
        with `git show`. `d2fc655` was deployed with §2 steps 1 and 3 to 6; smoke `--expect M2` passed. The
        seed account was created with SQL and the character `Rehearsal` over the protocol (`1 character(s):
        Rehearsal`, exit 0). `deploy/backup.sh rehearsal-seed` exited 0 (27,196 bytes). The mount line named
        staging's volume, which was removed. After the fresh deploy the seed login failed with `logon
        challenge refused, error 4` and exit 1, and the character count was 0. The restore in normal mode
        exited 0; afterwards the seed login listed `Rehearsal`.
      - Baselines before §3: 2758 rows in `acore_world.updates`, the `CHECKSUM TABLE` value of
        `acore_world.creature_template`, 0 rows for the `purrli_combat` file, and the character list
        `Rehearsal`.
      - Upgrade (§3): the tree was clean. Step 2 printed `rollback images: pre-upgrade-staging-<12 hex
        digits>`, and the three images had the same IDs under both tags. The kit was staged, the probe
        account was created and recorded, and the kit's probe passed on the open realm. The announce was
        typed into the staging console. Worldserver exit code 0 after the stop. The step 7 block printed
        `backup taken; probe account in it: <name>` (79,092,781 bytes; the dump's `CREATE DATABASE`
        statements named exactly the three databases). `ac-db-import` applied exactly one update file,
        `2026_12_09_00_morphdeck_purrli_combat.sql`. After the reopen: the probe logged in (`0
        character(s): -`, exit 0), `acore_world.updates` had 2759 rows, and the seed login listed
        `Rehearsal`.
      - **The recoveries** (drills, not real failures: the probe had passed each time). The script treated
        the §3 reopen and the reopens of rollback passes 1 and 2 as failed, and followed "If a check fails
        after the reopen" each time. Point 1: both `docker logs` lines ran, the two saved files were not
        empty, and `dcm up -d` (after §3) or `dckm up -d` (after §4) closed staging. Point 2: `closed:
        proven`. Point 3: the `awk` block, the time-filtered SQL, the two log `grep` lines and the `last_ip`
        query over every account ran as written. After the §3 reopen the account query listed the seed
        and the probe account, and the character query listed `Afterup`. After each rollback reopen the
        account query listed the two accounts that the run's own checks had logged in, and the character
        query listed nothing. The all-account query listed every account with its last login and the
        Docker network's gateway address; in the third recovery it showed three accounts, one more than
        the time-filtered query, because the backup's probe account had not logged in since the restore.
        These lists, the character list among them, were printed during each recovery and compared with
        nothing at that moment. The character list was compared with the baseline later, after the
        rollback that followed (see "The known character" below).
        The two `grep` lines over the saved logs printed nothing in all three recoveries, although logins
        were in each window. That agrees with what point 3 says about the stock logger settings. Point 4:
        the decision was fixed in advance: roll back.
      - Rollback (§4), each of the three passes: the preamble values came from the kit. Worldserver exit
        code 0 after the stop; the three `:staging` images had the IDs of the rollback tag; the tree went
        back to `d2fc655`. The `pre-upgrade` backup was restored in rollback mode; its output shows a
        three-database `pre-restore` backup taken first, ends in `Restore complete` and points to §4
        step 6. After `dckm up -d`, `ac-db-import` applied 0 update files. After the reopen the probe
        logged in (exit 0).
      - The refused restore, in pass 1 only: `"$KIT/restore.sh" --rollback` refused a daily backup
        (`REFUSED (--rollback)`, "Nothing was changed", exit 1), with the same sampled state before and
        after (account names, character names, row count of `acore_world.updates`, checksum of
        `creature_template`, listing of the backup directory).
      - **The known character after each rollback pass:** the seed login printed `1 character(s):
        Rehearsal` with exit 0. `Afterup`, created on the new release after the §3 reopen (`2 character(s):
        Rehearsal, Afterup`), was gone: the character list read with SQL after the rollback equalled the
        baseline.
      - **The world database after each rollback pass:** `acore_world.updates` had 2758 rows again, the
        `purrli_combat` count was 0 and the checksum of `creature_template` was the baseline's, each
        compared with its baseline.
      - Closed windows: four watchers ran, one from the return of each stop command (the upgrade with its
        drills, and the three rollback passes). Each tried to connect to 3724 and 8085 on 127.0.0.1 about
        once a second and was judged on the attempts made before its cutoff. For the upgrade and for
        rollback passes 2 and 3 the cutoff was the time that the next passed gate printed. Before their
        cutoffs the watchers had 100 attempts (upgrade) and 106, 116 and 118 attempts (rollback passes 1
        to 3), and none connected. The script required at least 10 attempts and no connect. The upgrade
        window includes all four gate drills. Not every closed interval was watched:
        - In pass 1 the watcher was stopped just before the listener started, because the listener itself
          would have answered on 3724. Its cutoff was the time read at that moment. From there to the
          reopen of pass 1, about 15 s by the printed times, nothing watched the ports. That interval
          holds the failed `dck up -d`, the `ac-worldserver` it started, and the closing `dckm up -d`.
          `closed_check` proved the closure once in it, after the `dckm up -d`.
        - From the closure at point 1 of a recovery to the stop of the next pass no watcher ran;
          `closed_check` proved the closure there.
      - Cleanup (staging step 8): `Rehearsal` was deleted over the protocol, then the seed account from the
        console; 0 accounts and 0 characters were left (compared). The rollback images and the kit were
        removed, staging was taken down, and `MORPHDECK_REPO_ROOT` was unset. The main realm was started
        again; its `deploy/smoke.sh --expect M2` passed.

      **Differences between the script and the text of `5dc255f`.** The script's blocks were compared with
      "Rehearsing on staging" (with `engine_check`), §2 steps 1 to 6, the gate functions, §3, "Repeating
      the gate line", "If a check fails after the reopen" and §4. The function bodies and the pasted
      blocks are the text's, except where listed here.

      Stand-ins for interactive steps:
      - `docker logs -f ac-worldserver` was replaced by polling `docker logs` for `World Initialized`,
        counted only from the container's last start.
      - Console input (both announces and every `account delete`) went through a pty helper that ran
        `docker attach ac-worldserver`, typed the line and detached with Ctrl-p Ctrl-q, never with EOF or
        Ctrl-C. The script checked the helper's own exit status, that `docker attach` ended with status 1
        as §2 step 7 describes, the reply text of each `account delete`, and that the worldserver was still
        running. `announce` got no reply, so a broadcast could not be checked.
      - Everything ran in one non-interactive bash process, not as blocks pasted into a terminal. The
        runbook blocks ran without `set -u` and without `pipefail`, as in an interactive shell. zsh was
        not used. `KIT` was not set again in the §4 preamble and the gate functions were defined once,
        before staging step 1, because nothing ran in a second terminal. The "new terminal" before pass 2
        was an `unset` of the two credential variables.
      - §4 steps 1 to 6 were wrapped in a shell function that ran three times.
      - The main realm was brought back by the same process, through a separate function with the
        standard `dc` definition from the top of this document, not from a new terminal.

      Choices the text allows or requires:
      - `DOCKER_IMAGE_TAG=staging` was set in staging's `deploy/.env` with `sed`.
      - §2 step 2 was skipped (Docker Desktop). The preflight was `df -h .` only; its output was printed
        and not compared with a threshold, because the text gives none.
      - Placeholders were filled in: the two releases, the backup files (found by their label with `ls`),
        the volume name (read with a second `docker inspect` template), and the account names.
      - The image and kit cleanup of §3 step 9 ran at the end, where staging step 8 puts it.
      - After each reopen the script ran `staging_ports` in place of the bare `docker port ac-authserver;
        docker port ac-worldserver` line of §3 step 9 and §4 step 6. Staging step 7 asks for
        `staging_ports` there; the bare line itself was not run.
      - `true` was the smoke command in the two timestamp drills and in the append drill. §4 step 6 names
        `reopen_gate true` for an old release without a smoke script; here it kept the smoke test out of
        the drill.

      Changes to commands:
      - The `; echo "exit $?"` after probe and smoke commands was replaced by a wrapper that requires the
        status and a text. Other commands were followed by an assertion.
      - Several blocks ran inside a command substitution so that their output could be checked:
        `engine_check`, the step 7 block of §3, `closed_check`, the gate line (`reopen_gate ... && dc up
        -d`, kept on one line, with an added `&& echo REOPENED`), the restore block of §4 step 4, the
        credential check of §4 step 5 and the queries of recovery point 3. Variables that those blocks
        set (`ENGINE`, `GATE_TIME`, `CLOSED_*`) therefore did not reach the main shell; nothing later
        reads them. The reopen time for the watcher was read from the gate's printed message, except in
        pass 1 (see "Closed windows" above).
      - The gate line of the database-pause drill had no `dc up -d` (item 1 above). The other three
        failing gates ran the full line.
      - Two assignments (`CRED=valid`, `CRED=fresh`) were added inside the decision block of §4 step 5, so
        that the script could compare the branch taken.
      - A `sleep 1` was added before the first block of §3 step 5 when §4 step 5 repeats it, so that the
        new probe name cannot fall in the same second as an earlier one.
      - Output was redirected: builds and restores wrote to files; the output of every `up -d` was
        appended to a log file, and that of `stop`, `start`, `restart` and `down` was discarded; the
        output of `deploy/backup.sh` was reduced to its last lines, `docker logs ac-db-import` to its
        `Applying update` lines (counted), and the `grep` lines of recovery point 3 to their last three
        matches.
      - `git checkout` ran with its output discarded. The `cp -n` of §2 step 4 ran unchanged; `cp` in the
        container printed a warning that `-n` is not portable.
      - Before step 0 the script removed any earlier staging checkout and cloned the repository again, in
        place of the `git fetch` that step 0 mentions.

      Additions that are not in the text:
      - **The gate drills** in §3 step 9, before the reopen: `false` as the smoke command; `docker pause
        ac-database` around one gate call, then `docker unpause`; `touch` and `chmod a-w` on
        `$KIT/REOPEN_TIMES` around one gate call, then `chmod u+w`. The `touch` created the file empty
        before the first passed gate; in the text the first passed gate creates it.
      - **The HTML client-config drill**, the fourth gate drill: `docker exec -u root ac-database` wrote
        `/etc/mysql/conf.d/zz-drill.cnf` (`[mysql]`, `html`) and removed it after one gate call. The
        gate's query command also ran by itself before the gate call (exit 0 and a line starting with
        `<TABLE` required) and after the removal (one timestamp line required). While the file was in
        place, the script ran no other SQL: only the gate, the line count of `REOPEN_TIMES` and
        `closed_check`. The procedure has no such step; the file only made the unchanged query print
        something else.
      - **Waiting for the database before the retry:** after the unpause, a loop waited until `docker
        inspect` reported `ac-database` as `healthy`; before the retry the script slept 20 s and waited for
        `healthy` again. Without that wait the reopen's `dc up -d` was refused in aborted attempt 3. §3
        step 9 now tells the operator to check this.
      - **The closed-check drills:** `docker rename ac-authserver` and back while staging was closed; and,
        after the §3 reopen, `dc stop ac-worldserver`, `closed_check`, `dc start ac-worldserver`, with a
        wait for `World Initialized`. `staging_ports` was not run after that restart of the worldserver:
        it is not one of the seven scheduled checks.
      - **The listener drill** in §4 step 6 of pass 1, after the closed start: a Python process bound
        127.0.0.1:3724 and listened, so that the `dck up -d` after the passed gate failed. It was killed
        afterwards, and the script checked that nothing answered on 3724. The port watcher of that pass
        was stopped before the listener started. The four steps of "Repeating the gate line" followed
        as written, with the stand-in for `docker logs -f` in step 2. Nothing had to be diagnosed: the
        cause was the drill's own listener.
      - `engine_check` after staging step 0. The staging section asks for it on Linux, before a
        production backup is restored; this run was on a Mac and restored none.
      - **The recovery drills.** Three reopens were treated as failed although their checks passed;
        recovery points 1 to 4 followed as written, and §4 ran from step 1 each time.
      - Because the §3 reopen is treated as failed, the last part of §3 step 9 was not run: the probe
        account was not deleted and its credential not unset. That is what let pass 1 take the `probe
        credential valid` branch. The probe account cleanup of §4 step 6 was skipped after passes 1 and 2
        for the same reason and ran once, after pass 3.
      - The `world-connect` check from the probe itself, with the world address `127.0.0.1:1`.
      - The character `Afterup`, created on the new release after the §3 reopen.
      - A daily backup (`deploy/backup.sh`, 27,742 bytes) taken after the §3 reopen: the file whose
        refusal was checked at the start of §4 step 4 in pass 1. This item asks for that check; §4 does
        not.
      - The baselines before §3 and their comparison after the upgrade and after each rollback pass; the
        database names in the `pre-upgrade` dump.
      - A check that the volume's name starts with staging's project name before it was removed; the
        pattern of the rollback tag; the image IDs after §3 step 2 and §4 step 2; the contents of
        `PROBE_ACCOUNTS` after each change; a second computation of the reopen time, compared with `$T`;
        the line count and the sequence of `REOPEN_TIMES`; the counts of leftover accounts and
        characters; the port watcher and its cutoff (the gate's reopen time, except in rollback pass 1,
        where it was the time just before the listener started); the main realm's smoke test and
        published ports at the end.
      - The announcement that the staging section asks for: `announce The realm goes down for maintenance
        in 1 minute.` was typed into the main realm's console before that realm was taken down. The
        section does not give the wording.

      **Not exercised by the run.** Still checked with stub commands only, or not at all:
      - `reopen_gate` with a timestamp query that succeeds and prints nothing, or two lines. The run
        showed one malformed output only: a single line of HTML with the time inside it.
      - `reopen_gate` with no smoke command or no kit. The failing gates ran in §3 step 9 only, not in §4
        step 6; the function is the same.
      - "Repeating the gate line" beyond the two repeats shown: the second case with `dcm` and `dc` in §3
        step 9, with an unhealthy database as the cause, or with a closing `up` that fails as well; and
        the first case in §4 step 6.
      - `engine_check` on a Linux host, and its failing cases against a real engine (stub `docker` only).
        The gateway mode and the daemon options of the prerequisite, which the function does not read.
      - `closed_check` with `login OK` and both servers up, with exit 64, and with a listed port alone.
        The world-only drill did not separate the `world-connect` text from the listed port.
      - `staging_ports` on a non-loopback publication or a failing `docker port`; `restored, but NOT
        recorded`; `PROBE_ACCOUNTS NOT reconciled`; the "stop here" branches of the account blocks.
      - A fix forward after a failed check **after** a reopen. Both repeats of the gate line ran before a
        completed reopen; every recovery drill ended in a rollback.
      - The production-backup branch of the staging section: a backup copied from production, its
        `realmlist` fix, the SQL check of the known character and the volume removal at the end.
      - The rebuild in §4 step 3 (no rollback images), and an old release without `deploy/backup.sh` or
        `deploy/smoke.sh`.
      - A Linux host (`sudo deploy/init-dirs.sh`, `df -h /var/lib/docker`, the engine prerequisite of the
        staging section), a check from another machine, and zsh. The console prompt and replies were
        seen under Docker Desktop on a Mac only, and so were the loopback publications.
      - A real failure after a reopen. The drills followed the recovery on a healthy stack: no player was
        online, nothing had to be diagnosed, and the decision of point 4 was fixed in advance.
      - Online players: the wait after an announce and the saving of players at the stop.
      - The probe's usage errors (exit 64). The probe is not the game client and does not enter the world
        (H1).

      Limits of what the run's checks show:
      - The port watcher reported no successful connect in this run, and the attempts after each cutoff
        were not judged. Two kinds of interval had no watcher: from a recovery's closure to the next
        stop, and in pass 1 from the start of the listener drill to the reopen. In the second, the
        failed `up` had started `ac-worldserver` without the maintenance overlay; whether its port
        answered then was not measured. The watcher's ability to report an open port was seen only in
        aborted attempt 4, which counted one successful connect after the reopen, and whose log is
        gone. "Closed" rests on `closed_check`. The `rc=` field of the watcher's log lines is always 0
        and says nothing. The seconds while the servers were shutting down are not covered by it.
      - "Nothing changed" on the refused restore and the return of the world database rest on sampled
        values (listed above), not on whole-database comparisons. One update file separated the two
        releases.
      - Which image each running container used was not read. For `ac-db-import` it follows from the
        update files applied (1 after the upgrade, 0 after each rollback pass). For the worldserver and
        the authserver it rests on the image IDs behind the tags and on `up -d` recreating the containers.
      - Printed without a comparison: the `df` output, the mount listing, and the lists of recovery
        point 3. Its character list was printed during the recovery; the comparison with the baseline was
        made after the rollback, on a separate SQL read.

      **Known limits, recorded 2026-12-25 and not fixed.** The review rated these as medium. The owner
      decided to record them and not to change the procedure for them. They do not block this item; read
      the results above with them in mind.
      - Harness checks that can pass on empty output or that do not see a failure, as found in the script
        of the 2026-12-24 run:
        - the statuses of the timestamp query and of the tag loops are not checked by the harness (in the
          2026-12-25 scripts the query is inside `reopen_gate`, and the tag loops are followed by a
          comparison of image IDs; the loops' own statuses are still not read);
        - a failure while taking a comparison snapshot does not propagate (the 2026-12-25 scripts stop on
          it);
        - the console helper's own exit status is not checked (the 2026-12-25 scripts check it);
        - the port watcher has no control run against an open port (unchanged; see the limits above);
        - some listings are printed without a check (unchanged, see above).
      - zsh needs `setopt interactive_comments` for the blocks with inline `#` comments. Without it, an
        interactive zsh passes the comment words to the command. The gate, check and credential lines added
        on 2026-12-25 carry no comment on a command line; their `# expect:` lines stand alone. The blocks of
        "Repeating the gate line" (§3 step 9) carry no comment at all.
      - Blocks that still do not stop on their own after a failure: the kit values read in the §4 preamble
        (the `echo` shows them, nothing tests them), the retag in §4 step 2 leading to the rebuild in step 3,
        and staging step 2, whose `--create-character` line runs whether or not the seed account was created.
      - §3 step 5: if the `INSERT` succeeds and the append to `$KIT/PROBE_ACCOUNTS` then fails, the block
        prints `NOT created` although the account exists. No name is recorded, so the cleanup will not
        delete that account.
      - In the recovery ("If a check fails after the reopen"), the evidence is attributed to snapshots (the
        state when the queries run, the saved logs), not to a particular open window.
      - Two kits for the same stack and the same previous release share one rollback image tag
        (`pre-upgrade-<image tag>-<commit>`): removing the images of one kit removes them for the other.
      - The probe checks the length of the realm list's two trailer bytes, not their values.

      **Earlier runs** (same Mac, each `d2fc655` → new release → `d2fc655`), one sentence each, from the
      records written at the time. The raw logs of the first three listed are no longer available (see
      "Where the evidence is"):
      - `203ae3c`, 2026-12-25, the recorded run for that release: every check passed (106 `PASS` lines)
        with the four gate drills, twelve proven closures and three rollback passes, but without
        `engine_check` and without the repeat after a failed `up`.
      - `203ae3c`, 2026-12-25, strict script with failure drills: every check passed (103 `PASS` lines),
        but one case of criterion 1 was missing, the timestamp query that succeeds with other output.
      - `203ae3c`, 2026-12-25, strict script without failure drills: every check passed on the passing
        paths only, with three passed gates, four proven closures and two rollback passes.
      - `7b10554`, 2026-12-24, strict script: every check passed and a review confirmed the results, but
        the procedure had the four defects above, which a run without a failure could not show.
      - `7b10554`, 2026-12-24, earlier script: the sequence passed, but a query in the refused-restore
        comparison failed unnoticed and some statuses and counts were not checked.
      - `5444cb1`, 2026-12-24: the sequence passed for the procedure as it then stood, but any exit 1 of
        the probe counted as closed and the completion message was unconditional.
      - `a62a181`, 2026-12-24: the maintenance sequence, the refusal, the restore and both reopens passed
        on a fresh deploy with no characters, before the probe steps existed; its teardown is why §4 says
        to unset `MORPHDECK_REPO_ROOT`.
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
      confirmed yet. **Known limit of this host, recorded 2026-12-25:** one outage was observed on
      2026-12-24: Docker Desktop and the realm stopped, and stayed down until Docker Desktop was started
      again. The cause is unknown (the host log shows a GUI quit request near the VM's power-off message;
      the owner is not sure whether they quit it). When Docker Desktop stops, for whatever reason, the
      realm stays down, unnoticed, until it is started again. Recommended before launch: a
      scheduled check from another machine (a TCP check on 3724, or `deploy/clientprobe.py`), Docker Desktop
      set to start at login, and a known way to start it again remotely. Details: §10. This does not
      change the condition above; H3 stays open.
- [x] **H4** Decide whether to graft upstream git history (`UPSTREAM.md` §4). *Decided 2026-12-06: not now.* Core
      updates use the no-history procedure (`UPSTREAM.md` §3); the graft stays available later.
- [x] **H5** Legal/ToS decision on running a 3.3.5a realm. *Decided 2026-12-06 by the owner:* private and
      invite-only. No public listing, advertising or donations. Accounts are created only by a GM from the
      worldserver console (§2 step 7); there is no self-registration. A public realm would reopen this item.
- [x] **H6** Decide the disposition of the external WoWee client checkout (push or archive). *Decided 2026-12-06:
      deferred, not a launch blocker.* The checkout is neither pushed nor archived yet. Nothing deployed depends on
      it; the in-repo WoWee lane (`tools/wowee`, `scripts/morphdeck-wowee`) stays as it is.
