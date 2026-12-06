# SPEC-M3 — Operations, deployment, CI

Prerequisites: M0 done (M1/M2 not required; the smoke script degrades by milestone, §6).
Closes D4 (documented), D11 (CI), D12.

## 1. Files

Create:

```
deploy/docker-compose.prod.yml
deploy/.env.example
deploy/backup.sh
deploy/restore.sh
deploy/smoke.sh
deploy/lib.sh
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

`deploy/lib.sh`: shared helpers — repo root, load `deploy/.env` if present (for `BACKUP_DIR`, `BACKUP_KEEP` only),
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

`deploy/restore.sh <file>`:

1. Refuse to run unless `ac-worldserver` and `ac-authserver` are stopped (check `docker ps`), and unless the
   environment variable `CONFIRM_RESTORE=yes` is set. Print what will be overwritten and exit 1 otherwise.
2. Take an automatic `backup.sh pre-restore` first (with `--with-world` when the dump contains `acore_world`).
3. `gzip -dc "$file" | db_exec mysql -uroot`.
4. Print the row counts of `acore_characters.characters` and the three `character_morphdeck_*` tables.

Scheduling is the operator's (cron line given in the runbook: daily `backup.sh`). No container/cron is added.

## 5. Runbook (`docs/prod-readiness/RUNBOOK.md`)

Sections, each with exact commands:

1. **Prerequisites** — Docker + Compose ≥ 2.24, ~10 GB disk for client data, ports 3724/8085 open, nothing else.
2. **First deploy** — copy `.env.example`, set the password, `up -d --build`, wait for `World Initialized`
   (`docker logs -f ac-worldserver`), run `deploy/smoke.sh`, create the first account and GM from the worldserver
   console (`docker attach ac-worldserver`; `account create <name> <pass>`; `account set gmlevel <name> 3 -1`;
   detach with Ctrl-p Ctrl-q), set the realm address
   (`UPDATE acore_auth.realmlist SET address = '<public address>' WHERE id = 1;` via `db_exec`).
3. **Upgrade** — the order matters and is the whole point of this section (revised after review: a snapshot taken
   while the realm still accepts writes, before a multi-minute build, loses that progress on rollback):
   1. record the previous commit; tag the current images `:pre-upgrade`
   2. update the working tree and `docker compose ... build ac-db-import ac-worldserver ac-authserver` while the
      old stack still serves
   3. copy `deploy/*.sh` + the prod and maintenance overlays to a rollback kit outside the checkout
   4. announce; `docker compose ... stop ac-worldserver ac-authserver` (SIGTERM saves all players; prod overlay sets
      `stop_grace_period: 2m`)
   5. `deploy/backup.sh --with-world pre-upgrade`
   6. `docker compose ... -f deploy/docker-compose.maintenance.yml up -d` — started **closed**: the maintenance
      overlay resets the published ports of auth/world (`ports: !reset []`), so smoke can run but no client can
      connect until step 7 reopens. Compose runs `ac-db-import` to completion before starting the worldserver
      (VERIFIED `depends_on: service_completed_successfully`), and `ac-db-import` is what applies module SQL
      (VERIFIED: the db-import image copies `modules/`; worldserver images set `AC_UPDATES_ENABLE_DATABASES=0`).
   7. `docker logs ac-db-import` shows the new files applied; `deploy/smoke.sh`; then reopen with `up -d` without
      the maintenance overlay — only if smoke passed.
   Call out: SQL changes take effect only after rebuilding `ac-db-import`; config-only changes need only a
   worldserver restart (or `.reload config` from the console).
4. **Rollback** — using the rollback kit's scripts and overlay (`MORPHDECK_REPO_ROOT` points them at the checkout):
   stop world/auth; re-tag the `:pre-upgrade` images (or check out and rebuild); check out the previous commit;
   `CONFIRM_RESTORE=yes "$KIT/restore.sh" --rollback <pre-upgrade file>`, which refuses any dump that is not exactly
   characters + auth + world before touching anything, then restores all three; start closed (maintenance
   overlay); smoke; reopen. Newer world rows are **not** inert (DB-driven quests, rewards, loot, gossip, command levels), so
   the world DB must come back from the pre-upgrade dump. Rehearsing the rollback on staging is required.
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
11. **HUMAN launch checklist** — H1–H6 from the roadmap.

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
`.github/workflows/*.yml`), so nothing runs on `apocys/wow-game` today. Do not edit those files (upstream-owned);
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
| M3-3 | `bash -n` on both scripts; with a running stack (authorisation needed): `deploy/backup.sh test` creates a file > 1 KB ending in `Dump completed`; `ps`/shell history show no password; `restore.sh` without `CONFIRM_RESTORE` refuses; full restore into the running demo DB is **not** performed by the agent (destructive) — report as HUMAN-verified item. |
| M3-4 | Runbook has all eleven sections; every command in it was either executed or is marked `(not executed by the agent)`. |
| M3-5 | With a running stack: `deploy/smoke.sh` → `SMOKE OK`; then `DELETE FROM acore_world.module_string WHERE module = 'mod-morphdeck' AND id = 1` → smoke fails naming that check; re-insert the row by re-piping the M0 strings file → smoke passes again. (This mutation is on rebuildable world data and is restored by the idempotent SQL; do it only with stack authorisation.) |
| M3-6 | Workflow file parses; `lint` job commands run locally and pass; `build-test` reported as written, not executed, unless a build was authorised (then run its commands locally). |
| M3-7 | `UPSTREAM.md` contains the fingerprint, the mechanically produced deviation list with zero unexplained entries, and both procedures. |
