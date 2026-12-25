# SPEC-M3 — Operations, deployment, CI

Prerequisites: M0 done (M1/M2 not required; the smoke script degrades by milestone, §6).
Closes D4 (documented), D11 (CI), D12.

## 1. Files

Create:

```
deploy/docker-compose.prod.yml
deploy/docker-compose.maintenance.yml
deploy/docker-compose.staging.yml
deploy/.env.example
deploy/backup.sh
deploy/restore.sh
deploy/smoke.sh
deploy/lib.sh
deploy/init-dirs.sh
deploy/clientprobe.py
docs/prod-readiness/RUNBOOK.md
UPSTREAM.md
.github/workflows/morphdeck.yml
```

Modify:

```
.gitignore                (add /deploy/.env and /var/backups is already covered by /var/*)
demo/run-demo.sh
demo/DEMO_SCRIPT.md
docs/morphdeck/macos-launch.md, docs/morphdeck/docker-dbimport-troubleshooting.md   (only literal passwords)
modules/mod-morphdeck/conf/morphdeck.conf.dist   (production notes block)
```

Do not modify `docker-compose.yml`. Its header says to use an override, and it is an upstream file that the next
upstream update will replace. (It already carries one local change, `AC_UPDATES_EXCEPTION_SHUTDOWN_DELAY`, from
commit `32b5720`; move that line into `deploy/docker-compose.prod.yml` and note in `UPSTREAM.md` that the base
file still has it until the next upstream sync. Do not revert the base file in this push — it is in use.)

Shell scripts: bash, `set -euo pipefail`, 2-space indent, run from any cwd (resolve the repo root from
`BASH_SOURCE`), no secrets in arguments or output.

## 2. Production compose profile

Usage (documented in the runbook, wrapped by nothing — operators type it):

```
docker compose --env-file deploy/.env -f docker-compose.yml -f deploy/docker-compose.prod.yml up -d --build
```

`deploy/docker-compose.prod.yml` overrides, per service:

| Service | Override |
|---|---|
| `ac-database` | `ports: !reset []` (not published; other containers reach it on `ac-network`). `environment: MYSQL_ROOT_PASSWORD: ${DOCKER_DB_ROOT_PASSWORD:?set DOCKER_DB_ROOT_PASSWORD in deploy/.env}`. |
| `ac-db-import` | The three `AC_*_DATABASE_INFO` values re-declared with `${DOCKER_DB_ROOT_PASSWORD:?...}` (no `:-password` fallback); `AC_UPDATES_EXCEPTION_SHUTDOWN_DELAY: "10000"`. |
| `ac-worldserver` | Same three DB info values with `:?`. `ports: !override` with only `${DOCKER_WORLD_EXTERNAL_PORT:-8085}:8085` (SOAP 7878 not published). Environment: `AC_SOAP_ENABLED: "0"`, `AC_RA_ENABLE: "0"`, `AC_MORPH_DECK_ENABLE: "${MORPHDECK_ENABLE:-1}"`. `logging: driver: json-file, options: {max-size: "20m", max-file: "5"}`. |
| `ac-authserver` | `AC_LOGIN_DATABASE_INFO` with `:?`. Same `logging` block. |

Notes for the implementer:

- `!reset` / `!override` need Docker Compose ≥ 2.24. State that requirement at the top of the file and in the
  runbook. Validate with `docker compose ... config` (does not build or start anything; allowed without build
  authorisation) and check that the rendered `ac-database` has no `ports` and `ac-worldserver` has one.
- The base file declares `environment` as a list for `ac-database` and a map elsewhere; compose merges both forms
  by key. Confirm in the `config` output that no `password` literal remains anywhere:
  `docker compose ... config | grep -c "password"` must only match the operator's own value, so run the check with
  `DOCKER_DB_ROOT_PASSWORD=sentinel-xyz` and assert that `;password;` (the default's shape inside the DSN) does
  not appear.
- With `DOCKER_DB_ROOT_PASSWORD` unset, `docker compose ... config` must fail with the `:?` message (M3-1).
- Env names: `SOAP.Enabled` → `AC_SOAP_ENABLED`, `Ra.Enable` → `AC_RA_ENABLE` (conversion rule VERIFIED in
  `src/common/Configuration/Config.cpp`; keys VERIFIED in `worldserver.conf.dist:422,451`, both already default
  to 0 — the override pins them so a mounted conf cannot silently turn them on).

Also in the prod file, added after review: `ac-worldserver` gets `stop_grace_period: 2m` (on SIGTERM it kicks and
saves every online player; Docker's default 10 s would kill it mid-save), and the `ac-database` healthcheck passes
the password through `MYSQL_PWD` instead of the `mysql` command line.

**Maintenance overlay.** `deploy/docker-compose.maintenance.yml`, layered after the prod file, sets
`ports: !reset []` on `ac-authserver` and `ac-worldserver`: the whole stack runs, `deploy/smoke.sh` works (it needs
no published port), and no client can connect. Upgrade and rollback run under it until smoke has passed (§5).

**Staging overlay.** `deploy/docker-compose.staging.yml`, layered after the prod file on a staging stack only,
republishes both game ports on `127.0.0.1` (`ports: !override`). With the maintenance overlay layered after it,
both ports are still closed. `docker compose config` shows `127.0.0.1:3724` and `127.0.0.1:8085` for prod +
staging, and no published port for prod + staging + maintenance. Use: §5 item 4. The overlay sets the publication
address only. Who can reach a port published on 127.0.0.1 depends on the Docker installation: Docker documents
that in releases older than 28.0.0, hosts within the same L2 segment can reach ports published to localhost
(<https://docs.docker.com/engine/network/port-publishing/#publishing-ports>). §5 item 4 carries the resulting
prerequisite for Linux.

**Host directories.** `deploy/init-dirs.sh` (run with `sudo`, rootful Docker on Linux only) creates the bind-mount
sources `env/dist/etc`, `env/dist/etc/modules` and `env/dist/logs` owned by the container user, and `BACKUP_DIR`
owned by the caller, mode 0700. Without it the daemon creates them as root and `ac-db-import` fails.

**DB user.** The stack connects as MySQL `root`. Decision for this push: keep root, because (a) `ac-db-import`
needs to create databases on first run, and (b) the DB is not reachable from outside the compose network in the
prod profile. A least-privilege `acore` user is recorded in the runbook as a follow-up with the exact grants
(`ALL ON acore_auth.*, acore_characters.*, acore_world.*`), not implemented now.

**Existing volumes.** `MYSQL_ROOT_PASSWORD` is only applied when the data directory is first initialised. The
live demo volume was created with `password`. The runbook must give the rotation procedure:

1. `docker compose ... stop ac-worldserver ac-authserver`
2. `docker exec -it ac-database mysql -uroot -p` (prompts; nothing on the command line), then
   `ALTER USER 'root'@'%' IDENTIFIED BY '<new>'; ALTER USER 'root'@'localhost' IDENTIFIED BY '<new>'; FLUSH PRIVILEGES;`
3. Put the same value in `deploy/.env`, then `up -d` with the prod files.

This is a HUMAN step (H2); the agent documents it and does not run it.

`deploy/.env.example` (committed; `deploy/.env` is gitignored):

```
# Copy to deploy/.env and fill in. Never commit deploy/.env.
DOCKER_DB_ROOT_PASSWORD=
DOCKER_WORLD_EXTERNAL_PORT=8085
DOCKER_AUTH_EXTERNAL_PORT=3724
DOCKER_IMAGE_TAG=morphdeck
MORPHDECK_ENABLE=1
BACKUP_DIR=./var/backups
BACKUP_KEEP=14
```

`DOCKER_IMAGE_TAG=morphdeck` so locally built images are not tagged `acore/...:master` and cannot be confused
with, or overwritten by, a pulled upstream image that lacks the module.

## 3. Removing hardcoded passwords (D12)

- `demo/run-demo.sh`: delete `MYSQL_PW="password"`. Replace the query with
  `docker exec ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" mysql -uroot acore_characters -e "..."'` — the
  container already has the password in its own environment (VERIFIED: compose sets `MYSQL_ROOT_PASSWORD` on
  `ac-database`), so the host script never handles it. The selected columns must drop `card_name` (removed in M0).
- `demo/DEMO_SCRIPT.md`, `docs/morphdeck/*.md`: replace every `-ppassword` with the same `sh -c 'MYSQL_PWD=...'`
  form. Do not rewrite the documents otherwise.
- Verification: `grep -rnE "\-ppassword|MYSQL_PW=|:-password" demo docs/morphdeck deploy scripts tools` → no
  match. (`docker-compose.yml` itself still has `:-password` defaults; that is the upstream dev default, is
  overridden by the prod file, and is out of scope to change.)

## 4. Backups

`deploy/lib.sh`: shared helpers — repo root (overridden by `MORPHDECK_REPO_ROOT`, so that a copy of the scripts
outside the checkout, the rollback kit of §5, acts on the checkout's `deploy/.env` and `var/backups`), load
`deploy/.env` if present (for `BACKUP_DIR`, `BACKUP_KEEP` only),
`require_container ac-database`, and `db_exec()` which runs
`docker exec -i ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec "$@"' sh "$@"`.

`deploy/backup.sh [--with-world] [label]`:

1. `mkdir -p "$BACKUP_DIR"`; take a per-`BACKUP_DIR` lock (`flock`, else a `mkdir` lock with stale-pid recovery)
   held through dump and rotation; then file name `acore-<UTC yyyymmddThhmmssZ>[-label].sql.gz`.
2. `db_exec mysqldump -uroot --single-transaction --quick --routines --databases acore_characters acore_auth
   [acore_world] | gzip > "$tmp"` (`$tmp` from `mktemp` in `BACKUP_DIR`; `acore_world` only with `--with-world`,
   used for the pre-upgrade backup), then publish with a hard link (fails, never overwrites, if the name exists)
   only if the pipeline succeeded (`pipefail`) and the file is larger than 1 KB and its last
   line (via `gzip -dc | tail -1`) contains `Dump completed`. Otherwise delete the temp file and exit non-zero.
3. `chmod 600` the dump (it contains account verifier hashes).
4. Retention: keep the newest `BACKUP_KEEP` files matching `acore-*.sql.gz` **without a label**; never delete
   labelled files (those are pre-upgrade snapshots).
5. Print the path and size.

Daily backups skip `acore_world` (rebuilt from the repo's SQL); the pre-upgrade backup must include it
(`--with-world`), because a rollback has to return world content to the old release. Say so in the runbook.

`deploy/restore.sh [--rollback] <file>`:

1. Refuse to run unless `ac-worldserver` and `ac-authserver` are stopped (check `docker ps`), and unless the
   environment variable `CONFIRM_RESTORE=yes` is set. Print what will be overwritten and exit 1 otherwise.
2. Before touching anything, check that the dump is complete (ends in `Dump completed`) and that its database set
   is one of the two `backup.sh` produces: `acore_auth acore_characters`, or those two plus `acore_world`. Refuse
   any other set. With `--rollback`, accept only the three-database set (`REFUSED (--rollback)`, nothing changed).
3. Take an automatic `backup.sh pre-restore` of the same databases (with `--with-world` when the dump contains
   `acore_world`).
4. `gzip -dc "$file" | db_exec mysql -uroot`.
5. Print the row counts of `acore_characters.characters`, the three `character_morphdeck_*` tables and
   `acore_world.updates`.

Scheduling is the operator's (cron line given in the runbook: daily `backup.sh`). No container/cron is added.

## 5. Runbook (`docs/prod-readiness/RUNBOOK.md`)

Sections, each with exact commands:

1. **Prerequisites** — Docker + Compose ≥ 2.24; about 10 GB of free disk in total for a host that receives
   prebuilt images (building on the host needs about 10 GB more, transient); about 3 GB of RAM; ports 3724/8085
   open; `python3` (standard library) only for the optional client probe; nothing else. Firewall notes for Docker
   Engine on Linux and Docker Desktop on a Mac.
2. **First deploy** — generate `deploy/.env` from `.env.example` with a random password that is never printed
   (the runbook's subshell block; it refuses to overwrite an existing file), `sudo deploy/init-dirs.sh` (rootful
   Docker on Linux), `up -d --build`, copy `morphdeck.conf.dist` to `morphdeck.conf` in the container and restart
   the worldserver, wait for `World Initialized` (`docker logs -f ac-worldserver`), run `deploy/smoke.sh`, create
   the first account and GM from the worldserver console (`docker attach ac-worldserver`;
   `account create <name> <pass>`; `account set gmlevel <name> 3 -1`; detach with Ctrl-p Ctrl-q, then check that
   the worldserver is still running), set the realm address and name
   (`UPDATE acore_auth.realmlist SET address = '<public address>', name = '<realm name>' WHERE id = 1;` piped
   into the database container), schedule backups.
3. **Upgrade** — the order matters and is the whole point of this section (revised after review: a snapshot taken
   while the realm still accepts writes, before a multi-minute build, loses that progress on rollback). The step
   numbers are the runbook's:
   1. preflight: record the previous commit (`PREV="$(git rev-parse HEAD)"`), clean tree, free disk
   2. keep the current images under a tag that names this stack and this release:
      `ROLLBACK_TAG="pre-upgrade-$IMAGE_TAG-$PREV_SHORT"`, where `IMAGE_TAG` is the `DOCKER_IMAGE_TAG` line of
      `deploy/.env` and `PREV_SHORT` is `git rev-parse --short=12 "$PREV"`; then, for `db-import`, `worldserver`
      and `authserver`, `docker tag "acore/ac-wotlk-$s:$IMAGE_TAG" "acore/ac-wotlk-$s:$ROLLBACK_TAG"`. If a value
      is empty or a tag fails, `ROLLBACK_TAG` stays unset and the procedure stops. There is no shared
      `:pre-upgrade` tag: a staging stack on the same daemon (it has another `DOCKER_IMAGE_TAG`) or a later
      upgrade would overwrite it.
   3. fetch and check out the release
   4. `docker compose ... build ac-db-import ac-worldserver ac-authserver` while the old stack still serves
   5. stage the rollback kit outside the checkout (`$KIT`, mode 700), only if `PREV`, `IMAGE_TAG` and `ROLLBACK_TAG` are
      all non-empty: `deploy/*.sh`, `deploy/clientprobe.py`, the prod, maintenance and staging overlays, and the
      one-line files `PREVIOUS_COMMIT`, `IMAGE_TAG` and `ROLLBACK_TAG`. Then create the probe's test account (§5.1): its
      name is appended to `$KIT/PROBE_ACCOUNTS` only after its `INSERT` succeeded, and the probe must pass on the open
      realm (exit 0).
   6. announce; `docker compose ... stop ac-worldserver ac-authserver` (SIGTERM saves all players; prod overlay sets
      `stop_grace_period: 2m`); the worldserver's exit code must be 0. Not `server shutdown`: `restart:
      unless-stopped` would start the old worldserver again.
   7. `deploy/backup.sh --with-world pre-upgrade`; on success, write the probe account's name to
      `$KIT/BACKUP_PROBE_ACCOUNT`: the one probe account this backup contains with a password the terminal holds
   8. `docker compose ... -f deploy/docker-compose.maintenance.yml up -d` — started **closed**: the maintenance
      overlay resets the published ports of auth/world (`ports: !reset []`), so smoke can run but no client can
      connect until step 9 reopens. Closed is proven only by all of (the runbook's `closed_check`): `docker port
      ac-authserver` and `docker port ac-worldserver` both exit 0 and print nothing (a failing `docker port`
      prints nothing too), and the probe's output starts with `FAILED: auth-connect: ConnectionRefusedError`
      **and** it exits 1. `FAILED: world-connect: ...` means the authserver answered: not closed.
      Compose runs `ac-db-import` to completion before starting the worldserver
      (VERIFIED `depends_on: service_completed_successfully`), and `ac-db-import` is what applies module SQL
      (VERIFIED: the db-import image copies `modules/`; worldserver images set `AC_UPDATES_ENABLE_DATABASES=0`).
   9. `docker logs ac-db-import` shows the new files applied; `World Initialized`; then the gated reopen, one
      command line: `reopen_gate deploy/smoke.sh --expect M2 && dc up -d`. The gate returns 0 only if the smoke
      command exited 0, the database's `SELECT NOW();` succeeded and returned exactly one `YYYY-MM-DD hh:mm:ss`
      line, and `reopen <that time>` was appended to `$KIT/REOPEN_TIMES` (never overwritten). No other form of
      the reopen exists, also on a repeat after a fix. After the reopen: both ports listed, `World Initialized`
      again, and the probe passes (exit 0).
   Cleanup, once the probe has passed: `account delete <name>` from the console for every name in
   `$KIT/PROBE_ACCOUNTS` and for no other name, then `unset CLIENTPROBE_PASSWORD PROBE_ACCT`. Once the release has
   run for a while: `docker image rm "acore/ac-wotlk-$s:$(cat "$KIT/ROLLBACK_TAG")"` for the three images, and
   only then delete `$KIT`.
   A failure **before** the reopen (db-import, `World Initialized`, the gate): do not reopen; roll back (item 4) while
   closed, unless only the gate's timestamp or append failed, which is corrected in place: check that `ac-database`
   reports `healthy`, then run the gate line again. If the `up` after a passed gate itself failed, a `reopen` line
   exists and the servers may not be running: close again with the maintenance overlay and prove it, wait for `World
   Initialized`, check `healthy`, then run the gate line again (runbook step 9, "Repeating the gate line"). A failure
   **after** the reopen (a port missing, the probe not exiting 0) is a different case, because players may already be
   writing; the runbook's "If a check fails after the reopen" applies:
   1. save `docker logs` of the worldserver and the authserver into `$KIT` (`open-worldserver-<time>.log`,
      `open-authserver-<time>.log`), then close again with the maintenance overlay (`up -d`)
   2. verify closed, as in step 8 (`closed_check`: the `auth-connect` refusal, exit 1, both `docker port`
      statuses 0 with no output)
   3. assess what was written since the **earliest** reopen of the current data: the first `reopen` line of
      `$KIT/REOPEN_TIMES` after the last `restore` line (item 4 step 4 writes one per restore), or the first
      `reopen` line if there is none: accounts by `last_login`/`joindate`, characters by
      `creation_date`/`logout_time`. An empty result is inconclusive; the saved logs, `account.last_ip`, missing
      characters and (after a rollback) the `pre-restore` backup are further evidence.
   4. only then decide. Fix forward when the cause is on the probe's side or can be corrected in place, and repeat step
      9 from its gate line, so the gate applies again in full. Roll back only for a defect of the release that cannot be
      corrected in place: it discards every write of the open windows, so tell the affected players first. A probe
      failure alone is not grounds for a restore. A rollback always starts at item 4's step 1.
   Call out: SQL changes take effect only after rebuilding `ac-db-import`; config-only changes need only a
   worldserver restart (or `.reload config` from the console).
4. **Rollback** — using the rollback kit's scripts, overlays and probe (`MORPHDECK_REPO_ROOT` points the scripts at
   the checkout; unset it afterwards). `PREV`, `IMAGE_TAG` and `ROLLBACK_TAG` are read back from the kit
   (`cat "$KIT/PREVIOUS_COMMIT"`, `"$KIT/IMAGE_TAG"`, `"$KIT/ROLLBACK_TAG"`); all three must be non-empty. Steps,
   numbered as in the runbook:
   1. stop world/auth, in every case: the restore refuses while they run, also under the maintenance overlay
   2. put the old images back: `docker tag "acore/ac-wotlk-$s:$ROLLBACK_TAG" "acore/ac-wotlk-$s:$IMAGE_TAG"` for
      `db-import`, `worldserver` and `authserver`
   3. `git checkout "$PREV"`; if the rollback images are gone (`No such image` in step 2), rebuild the three images
   4. `CONFIRM_RESTORE=yes "$KIT/restore.sh" --rollback <pre-upgrade file>`, which refuses any dump that is not
      exactly characters + auth + world before touching anything, then restores all three. After a successful
      restore, append `restore <UTC time>` to `$KIT/REOPEN_TIMES`: the boundary for the recovery's step 3.
   5. set up the probe credential, in full after **every** restore (also when item 4 is repeated). The restore
      leaves exactly the accounts of the `pre-upgrade` backup: the upgrade's step 5 account is back with its
      old password, and every probe account created later is erased, including the fresh one of an earlier
      pass of this step, whose name and password the terminal may still hold.
      - Reconcile: `$KIT/PROBE_ACCOUNTS` keeps only its names that exist in `acore_auth.account` now. The list
        can only shrink, so the cleanup still deletes only accounts the procedure created and that exist.
      - Valid credential: only if `PROBE_ACCT` equals `$KIT/BACKUP_PROBE_ACCOUNT` and the password is still
        set. Otherwise unset both variables and create a fresh account with the blocks of the upgrade's
        step 5 (recorded only after its `INSERT` succeeded).
   6. start closed (maintenance overlay) and prove it as in the upgrade's step 8; then the gated reopen with the
      **old release's own** smoke script (the kit's copy expects the new release's content): `reopen_gate
      deploy/smoke.sh && dck up -d`; ports listed; probe passes. A failure after this reopen goes through "If a
      check fails after the reopen" as well; a second rollback restarts at step 1 and redoes step 5. Then, in
      this step and nowhere else, delete every account in `$KIT/PROBE_ACCOUNTS`, unset the two variables, and
      remove the rollback images and `$KIT` as in the upgrade's cleanup once the rollback has settled.
   Newer world rows are **not** inert (DB-driven quests, rewards, loot, gossip, command levels), so the world DB
   must come back from the pre-upgrade dump. Rehearsing the rollback on staging is required (H1b, item 11); the
   runbook's "Rehearsing on staging" gives the procedure. Staging's `deploy/.env` sets its own
   `DOCKER_IMAGE_TAG`, so neither its builds nor its rollback tag touch the main realm's images.
   **Staging publishes on 127.0.0.1 only.** A staging database restored from a production backup holds real
   accounts, and the stack uses the main realm's ports. Every compose command on staging (`dc`, `dcm`, `dck`,
   `dckm`) therefore layers `deploy/docker-compose.staging.yml`, in the order prod, staging, then maintenance
   where the stack is closed. Staging runs the old release, which does not have the file: it is taken from the
   new release (`git show '<new release>:deploy/docker-compose.staging.yml'`, like the probe) and, for the
   rollback, from the kit. This is set up before the first `up` and before any restore, in the synthetic-seed
   branch too. After each start that opens staging, `docker port` must list exactly two publications, both on
   127.0.0.1. **Linux prerequisite:** before staging restores a production backup, it must run Docker Engine
   28.0.0 or later with the default isolation of the bridge network, because older releases let hosts on the
   same L2 segment reach ports published to localhost (source in §2). The runbook gives the check
   (`engine_check`): it reads `docker version --format '{{.Server.Version}}'` and passes only for a stable
   `MAJOR.MINOR.PATCH` version, digits only, of 28.0.0 or later. An older, pre-release, unreadable or
   unrecognised version, and a failing `docker version`, return non-zero with a message. The check does not
   read the bridge isolation, which stays part of the prerequisite. If the check fails, rehearse with the
   synthetic seed only. The loopback checks of the rehearsals were made under Docker Desktop on a Mac and
   stand for that setup; Linux was not rehearsed. `engine_check` ran once against a real engine, that Mac's
   (item 11): the pass case only. The seed character and seed account are deleted at the end
   only in the synthetic-seed branch; with a production backup no account is deleted and staging's database
   volume is removed.
5. **Backup and restore** — §4, the cron line, off-host copy advice.
6. **Configuration** — table of every `MorphDeck.*` key, default, env name; how to disable the module at runtime
   (`MORPHDECK_ENABLE=0` then recreate the worldserver container).
7. **Logs** — `env/dist/logs/Server.log`, `Errors.log`, `docker logs`. To get module logs into their own file,
   add to the mounted `worldserver.conf` (or as env): `Appender.MorphDeck=2,4,0,MorphDeck.log,a` and
   `Logger.module.morphdeck=4,Console MorphDeck` (format VERIFIED against `worldserver.conf.dist:675-700`; VERIFY
   the numeric log level for INFO in that file's comments). GM command audit: enable the stock
   `Logger.commands.gm` line.
8. **Commands and account levels** — the table from SPEC-M0 §4.8 plus `.morphdeck deck`.
9. **The one rule for content changes** — never edit an applied SQL file; add a new one (SPEC-00 §3.1), with the
   Purrli-regression example.
10. **Known limits** — single realm; root DB user (with the follow-up grants); slice only covers Northshire and
    Valley of Trials; WoW protocol is unencrypted at the transport level; not load-tested.
11. **HUMAN launch checklist** — H1–H6 from the roadmap, plus **H1b**: rehearse items 3 and 4 end to end on a
    staging stack restored from a backup that contains a known character, with the kit's probe. Required before
    the first production upgrade and again whenever the deploy tooling changes. **Status: done for release
    `5dc255f` on 2026-12-25; every criterion is shown against the stack.** A
    scripted run on 2026-12-24 took items 3 and 4 as written in release `7b10554` and
    passed, but a review found four serious defects in the procedure. Items 3, 4 and 5.1 carry the fixes:
    the gated reopen; "closed" as the `auth-connect` refusal with checked `docker port` statuses; staging on
    127.0.0.1 only; and the probe credential, `PROBE_ACCOUNTS` and the `restore` marker after every restore.
    Three runs of 2026-12-25 for release `203ae3c` followed (passing paths; failure cases; the one missing
    drill) and closed the item for that release. Release `5dc255f` opened it again: its text added the
    repeat after a failed `up` (item 3) and a stricter `engine_check` (item 4), and neither had run against
    a stack. The recorded run of 2026-12-25 for `5dc255f` (Docker Desktop on a Mac, nobody online, strict
    script, every check passed: 114 `PASS` lines, then the completion message) is the `203ae3c` run again
    with both added. The raw logs of the three runs before it were lost when the Mac's temporary folder was
    cleared at a reboot; this run's script and logs, kept by the owner outside the repository, are the
    evidence for `5dc255f`.
    Per criterion of the runbook's H1b entry:
    1. `reopen_gate` failed on the smoke command, on the timestamp query (database paused), on a timestamp
       query that exited 0 and printed one line of HTML (a `mysql` client option file written in
       `ac-database`, removed afterwards) and on the append (`REOPEN_TIMES` read-only), each leaving the
       realm closed (`closed: proven`) with no `reopen` line; the retry after the correction passed with
       `SMOKE OK`; five passed gates in all, four followed by a completed `up`. The format check ran on
       the real client's output, not a stub's;
    2. `closed_check` proved thirteen closures, and did not prove one on a failed `docker port` or on a
       world-only refusal (`FAILED: world-connect`);
    3. the seven scheduled `staging_ports` checks printed `127.0.0.1 only` (three starts, four reopens); the
       extra worldserver restart of the world-only drill and the failed `up` had no port check; the main
       realm was back on all interfaces at the end;
    4. three rollbacks, each after a recovery drill (points 1 to 4, with the all-account `last_ip` query):
       step 5 took `probe credential valid`, the fresh-account branch and the erased-credential branch once
       each; `REOPEN_TIMES` read `reopen restore reopen reopen restore reopen restore reopen`.

    The two steps exercised for the first time:
    - `engine_check` (item 4) ran as written against the real engine and printed `engine 29.6.1: 28.0.0 or
      later`, status 0. The prerequisite is written for Linux and this was Docker Desktop's engine on a Mac:
      only the pass case on a real `docker version` is shown.
    - The repeat after a failed `up` (item 3), in the first rollback at item 4 step 6: a listener on
      127.0.0.1:3724 made `dck up -d` fail after a passed gate (`ports are not available: ... bind: address
      already in use`), `ac-authserver` was left `created`, and the `reopen` line stayed in `REOPEN_TIMES`.
      With the listener removed, the steps ran as written: close with the maintenance overlay and `closed:
      proven`, `World Initialized`, `ac-database` healthy, then the gate line, which passed with `SMOKE OK`
      and reopened. The next recovery took the failed `up`'s `reopen` line as its start time.

    The known character and the world baselines were compared after every rollback. The character list of
    recovery point 3 was printed during each recovery and compared with the baseline only after the rollback
    that followed. Four port watchers ran, one from each stop: they had 100, 106, 116 and 118 attempts before
    their cutoffs, and none connected. Not watched: the interval from a recovery's closure to the next stop,
    and in the first rollback the interval from the start of the listener drill to the reopen (about 15 s),
    because the listener would have counted as an open port. In that interval the failed `up` had started
    `ac-worldserver` without the maintenance overlay; whether its port answered was not measured.
    An earlier run had exposed one gap, now in item 3: `up -d` is refused until `ac-database` reports
    healthy (`depends_on` with `condition: service_healthy`). Item 3 therefore gives two repeats of the gate
    line. If only the gate's timestamp query or append failed: correct the cause, check `healthy`, re-run
    the gate line. If the `up` after a passed gate failed: a `reopen` line was written and the game
    containers may not be running, so close again and prove it, wait for `World Initialized`, check
    `healthy`, then re-run the gate line. Both repeats have now run against a stack, the second with the
    rollback's commands only and with a port conflict as the cause. H1b opens again for any release that
    changes `deploy/`. It also opens again for any change to items 3 or 4 or the staging section that alters
    what the operator does or what counts as passing: a command, a step, a prerequisite, an expected output
    or a criterion, wherever in the section it is written. Only an edit that leaves both unchanged, such as
    a rehearsal record or a status note, does not reopen it. Not exercised: a
    timestamp query that prints nothing or two lines (stub commands only), a fix forward after a reopen, the
    second repeat with the upgrade's commands or an unhealthy database, `engine_check` on Linux and its
    failing cases on a real engine, the production-backup branch, the rebuild without rollback images, a
    Linux host. The review's medium
    findings are recorded as known limits in the runbook's H1b entry and are not fixed (owner's decision).
    H3 carries one known limit of the chosen host: one outage was observed on the owner's Mac (Docker Desktop
    and the realm stopped, and stayed down until Docker Desktop was started again; cause unknown; no
    independent realm-availability alert was configured). The
    runbook's known limits give the recommended checks. H3 stays open.

### 5.1 Client probe (`deploy/clientprobe.py`)

A headless 3.3.5a (build 12340) client, Python 3 standard library only, used by items 3 and 4 as the "can a client
get in" check. It does not enter the world, so it does not replace a game client for gameplay checks (H1).

- `login HOST PORT ACCOUNT [WORLD]`: SRP6 login on the authserver, realm list, world-server authentication
  (`AUTH_OK`) and the character list. `WORLD` defaults to `realm` (the advertised address); `HOST:PORT` overrides.
  `ACCOUNT` is 1 to 17 characters of `A-Z a-z 0-9 _` (the core's `MAX_ACCOUNT_STR`).
- `mksql ACCOUNT`: prints one `INSERT` that creates a level-0 account (3-16 characters of `A-Z 0-9 _`). It never
  deletes or changes an account; a taken name makes the `INSERT` fail, and then nothing is recorded.
- Exit 0 only after `AUTH_OK` and a completely parsed character list. Exit 1 when, and only when, a network or
  protocol step failed. It prints `FAILED: <stage>: <error>`, with the stage `auth-connect` (TCP connection to
  the authserver), `auth` (login, realm list), `world-connect` (TCP connection to the world address) or `world`
  (world authentication, character list). Exit 1 alone does not mean "closed": closed is exactly `FAILED:
  auth-connect: ConnectionRefusedError` with exit 1. `world-connect` means the authserver answered, so the realm
  is not closed. Exit 64 for a usage error, detected before any connection is opened, so it proves nothing about
  the realm: a bad `HOST` (unmatched brackets included), `PORT`, `ACCOUNT` or `WORLD`, an empty password, or
  `--create-character` together with `--delete-character`.
- The password comes from the environment variable `CLIENTPROBE_PASSWORD`, never from an argument. The runbook
  turns tracing off (`set +x`) before generating it and unsets it in the cleanup.
- `--create-character NAME` / `--delete-character NAME` (one per call) verify the final character list. Staging
  only, never the live realm: a cut-off create reply can leave the worldserver's character cache without the
  new character.

## 6. Smoke script (`deploy/smoke.sh`)

Read-only checks against a running stack; exits non-zero on the first failure with a one-line reason. Uses
`db_exec mysql -uroot -N -B -e`.

1. Containers `ac-database`, `ac-authserver`, `ac-worldserver` are running; `ac-db-import` exited 0
   (`docker inspect -f '{{.State.ExitCode}}'`).
2. `docker logs ac-worldserver` contains `World Initialized` (VERIFY the exact string against a current log; the
   existing `demo/run-demo.sh` greps the same text).
3. Module loaded: the worldserver log lists `mod-morphdeck` in its module list (VERIFY the start-up line format),
   and `SELECT COUNT(*) FROM acore_world.updates WHERE state = 'MODULE' AND name LIKE '%morphdeck%'` ≥ the number
   of files in `modules/mod-morphdeck/data/sql/db-world/`; same for `acore_characters`.
4. M0 assertions: `creature_template` 900001 present; 900000/910001 absent; `character_morphdeck_cards` has no
   `card_name` column; `wind_curl_energy_ts` column exists; `module_string` has ids 1–11.
5. M1 assertions (run only if `quest_template` 900301 exists; otherwise print `M1 content not installed, skipped`):
   the nine queries from SPEC-M1 §6.3.
6. M2 assertions (only if item 900203 exists): the three queries from SPEC-M2 §9.
7. Error scan: `docker logs ac-worldserver 2>&1 | grep -E "9002(0[1-3])|90030[01]|9000(0[1-3])|9004(00|01)"`
   restricted to lines that also contain `ERROR` or `error` → must be empty.
8. Print `SMOKE OK (M0[, M1][, M2])`.

A `--expect M2` flag turns "skipped" into failure, for use after a full deploy.

## 7. CI (`.github/workflows/morphdeck.yml`)

Every upstream workflow is gated with `if: github.repository == 'azerothcore/azerothcore-wotlk'` (VERIFIED across
`.github/workflows/*.yml`), so nothing runs on this fork today. Do not edit those files (upstream-owned);
add one new workflow.

```yaml
name: morphdeck
on:
  pull_request:
  push:
    branches: [master, main]
  workflow_dispatch:
permissions:
  contents: read
concurrency:
  group: ${{ github.workflow }}-${{ github.ref }}
  cancel-in-progress: true
```

Jobs:

1. `lint` (ubuntu-24.04, always): checkout with `fetch-depth: 2` (the frozen-file check diffs against `HEAD`; in
   CI compare against the PR base instead: `git diff --quiet "${{ github.event.pull_request.base.sha || 'HEAD~1' }}" -- <frozen files>`
   — pass the base ref to `lint.sh` through an env var `MORPHDECK_FROZEN_BASE`, defaulting to `HEAD` locally),
   `python3 --version`, `bash modules/mod-morphdeck/tools/lint.sh`, `bash -n deploy/*.sh demo/run-demo.sh`,
   `DOCKER_DB_ROOT_PASSWORD=ci docker compose -f docker-compose.yml -f deploy/docker-compose.prod.yml config -q`.
2. `build-test` (ubuntu-24.04, clang-18): runs when the diff touches `modules/mod-morphdeck/**`, `src/**`,
   `CMakeLists.txt`, `deps/**` or the workflow itself (use a `paths-filter` step or `on.pull_request.paths` on a
   second workflow trigger; `workflow_dispatch` always runs it). Steps: install the build dependencies the
   upstream action installs — read `.github/actions/linux-build/action.yml` and reuse that composite action if
   its inputs allow enabling tests and it has no upstream-only assumptions; otherwise replicate its apt list.
   Use ccache with `actions/cache`. Configure
   `-DBUILD_TESTING=ON -DMODULES=static -DSCRIPTS=static -DNOPCH=0 -DCMAKE_BUILD_TYPE=Release -DTOOLS_BUILD=none`
   (VERIFY flag names in `conf/dist/config.cmake`), build target `unit_tests`, run
   `./src/test/unit_tests --gtest_filter='Morphdeck*'`. Timeout 120 minutes.

   A cold build of the core is long. That is accepted for this job; it is path-filtered so documentation PRs do
   not pay for it.

No docker-stack job in CI (needs client data download and >30 min); `deploy/smoke.sh` is the operator's check.

The agent cannot observe a CI run from this session unless the orchestrator pushes. Report the workflow as
*written, not executed*; validate what can be validated locally (YAML parses:
`python3 -c "import yaml,sys; yaml.safe_load(open('.github/workflows/morphdeck.yml'))"` if PyYAML is present,
and each `run:` line executed by hand where it does not build).

## 8. Upstream provenance (`UPSTREAM.md`, D4)

The repo is a flat copy of `azerothcore/azerothcore-wotlk` imported in commit `bee8f6c`, with no upstream history.
Rewriting or grafting history needs state-changing git and a decision about published history → HUMAN (H4).
The agent's deliverable is the document that makes either path safe:

1. **Fingerprint.** Record, from the working tree: the highest file names in `data/sql/updates/db_world/`,
   `db_characters/`, `db_auth/`; the content of `acore.json` version fields; `src/cmake` revision hints if any.
   These pin the upstream commit to within a day. (As of writing, `db_world` contains `2026_06_16_00.sql`.)
2. **Local deviations from upstream** — the complete list, so an update is a tree replace plus this list:
   - `modules/mod-morphdeck/**` (ours)
   - `.gitignore` (two lines)
   - `docker-compose.yml` (one env line, commit `32b5720`)
   - `README.md`, `CLAUDE.md` if modified (check `git log --oneline -- <file>`)
   - `.github/workflows/morphdeck.yml`, `deploy/**`, `docs/**`, `design/**`, `demo/**`, `dist/**`, `content/**`,
     `scripts/morphdeck-wowee/**`, `tools/wowee/**`, `UPSTREAM.md` (ours, no upstream counterpart)
   Produce the list mechanically: `git diff --stat bee8f6c HEAD -- . ':!modules/mod-morphdeck' ':!docs' ...` and
   read it; anything under `src/`, `data/`, `apps/`, `deps/`, `conf/` in that output is a deviation that must be
   listed and justified (expected: none).
3. **Update procedure without history** (works today): in a scratch clone of upstream at the target commit, copy
   its tree over ours excluding the deviation list, review `git status`, re-apply the `docker-compose.yml` line
   if still needed, then: re-run `tools/lint.sh`; re-check every `VERIFIED` API in SPEC-00/M0/M2 that the diff
   touches (`PlayerScript.h`, `ScriptedGossip.h`, `DatabaseWorkerPool.h`, `Spell.h`, `Chat.h`,
   `UpdateFetcher.cpp`); grep new `data/sql/updates/db_world/*.sql` for `ALTER TABLE` on any table our SQL inserts
   into (SPEC-00 §3.3) and for IDs in our ranges (SPEC-00 §2); build; unit tests; smoke.
4. **Graft procedure (HUMAN, optional)**: add the upstream remote, identify the commit from the fingerprint,
   create a merge that records it as a second parent without changing the tree (`merge -s ours
   --allow-unrelated-histories`), after which ordinary `git merge upstream/master` works. Written as
   instructions only; the agent does not run it.

## 9. Production notes in `morphdeck.conf.dist`

Append a short comment block: safe defaults are the shipped defaults; env-var names for each key; "to disable
MorphDeck without rebuilding set `MorphDeck.Enable = 0`: content stays in the world, hooks and the Wind Curl item
become inert, the quest remains completable"; pointer to the runbook.

## 10. Verification

| Criterion | Check (all runnable without a build unless marked) |
|---|---|
| M3-1 | `docker compose -f docker-compose.yml -f deploy/docker-compose.prod.yml config` fails without the password; with `DOCKER_DB_ROOT_PASSWORD=sentinel-xyz` it succeeds, `ac-database` has no published port, `ac-worldserver` publishes only 8085, and the output contains no `;password;`. |
| M3-2 | The grep in §3 returns nothing. |
| M3-3 | `bash -n` on the `deploy/*.sh` scripts; with a running stack (authorisation needed): `deploy/backup.sh test` creates a file > 1 KB ending in `Dump completed`; `ps`/shell history show no password; `restore.sh` without `CONFIRM_RESTORE` refuses; full restore into the running demo DB is **not** performed by the agent (destructive) — report as HUMAN-verified item. |
| M3-4 | Runbook has all eleven sections; every command in it was either executed or is marked `(not executed by the agent)`. |
| M3-5 | With a running stack: `deploy/smoke.sh` → `SMOKE OK`; then `DELETE FROM acore_world.module_string WHERE module = 'mod-morphdeck' AND id = 1` → smoke fails naming that check; re-insert the row by re-piping the M0 strings file → smoke passes again. (This mutation is on rebuildable world data and is restored by the idempotent SQL; do it only with stack authorisation.) |
| M3-6 | Workflow file parses; `lint` job commands run locally and pass; `build-test` reported as written, not executed, unless a build was authorised (then run its commands locally). |
| M3-7 | `UPSTREAM.md` contains the fingerprint, the mechanically produced deviation list with zero unexplained entries, and both procedures. |
