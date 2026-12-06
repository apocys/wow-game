# Upstream provenance

This repository is a **flat copy** of [`azerothcore/azerothcore-wotlk`](https://github.com/azerothcore/azerothcore-wotlk)
imported in commit `bee8f6c` ("Import AzerothCore base and MorphDeck adaptation design", 2026-07-10), on top of two
planning-only commits (`ef7577b`, `276a6fd`). Upstream git history was not imported, so `git merge` from upstream
does not work yet. This file lets you (a) identify the upstream commit, (b) update the core without history today,
and (c) optionally graft history later (HUMAN decision H4).

## 1. Fingerprint of the imported upstream tree

Recorded 2026-12-06 from the working tree (read-only git).

| Item | Value |
|---|---|
| Highest `data/sql/updates/db_world/` | `2026_07_06_00.sql` (1363 files) |
| Highest `data/sql/updates/db_characters/` | `2026_06_24_00.sql` (18 files) |
| Highest `data/sql/updates/db_auth/` | `2026_06_01_00.sql` (15 files) |
| `data/sql/updates/pending_db_*` | empty (only `create_sql.sh`) |
| `acore.json` | `"name": "azerothcore-wotlk"`, `"version": "17.0.0-dev"` |
| `src/cmake` revision hints | none in the tree (`genrev.cmake` / `revision.h.in.cmake` derive the revision from git at build time) |
| Import commit date | 2026-07-10 |

Git **tree** hashes are exact fingerprints: an upstream commit whose subtree hash equals one of these has
byte-identical content. Unchanged by any local commit since the import (`bee8f6c` = `HEAD` for each):

| Path | Tree hash |
|---|---|
| `deps` | `974e8adf50148cdfb7917c48fb94dc118b933ed4` |
| `apps` | `abe65160269bfbbd78a075c28eb2741cda30b3d7` |
| `conf` | `644afa737e92cd3cb1ffbf2980eb0c031d702825` |
| `src/common` | `3dc970df3a8c0909dd7e3f8ddcb65bcef8c36f93` |
| `src/server/game` | `fa87a1b86623313537fe698f40b33306ab6f2039` |
| `data/sql/base` | `f7289c82a47cda551c11a2b2bb4194914ad14cc5` |
| `data/sql/updates/db_world` | `c7946653bdc3f5f84634ac59a3b1bef100bd5969` |
| `data/sql/updates/db_characters` | `6dfb655de89117c965021ea3845b7b4e3ced77a7` |
| `data/sql/updates/db_auth` | `c34cf53aa9e50b9c23b8f7b76a9eaa80f063a8d6` |
| `src` at `bee8f6c` (before the two local `src/` changes below) | `6c578b1d428228c884172fce143dfbc1e39b5ad7` |

The upstream commit is the one, on or shortly after 2026-07-06, whose `data/sql/updates/db_world` tree hash is
`c7946653…` — see §4 for the command.

## 2. Local deviations from upstream

An update is "replace the tree with upstream's, then re-apply this list". Produced mechanically with:

```bash
git diff --stat bee8f6c HEAD -- . ':!modules/mod-morphdeck' ':!docs' ':!design' ':!demo' ':!dist' \
  ':!content' ':!scripts/morphdeck-wowee' ':!tools/wowee'
git log --oneline -- <file>          # for each upstream-owned file in that output
```

State at `HEAD` = `4499dee`, plus the files this production-readiness push adds or edits (marked *push*).

### 2.1 Upstream files modified locally

| File | Change | Commit | Justification / action at upstream sync |
|---|---|---|---|
| `docker-compose.yml` | +2 lines: `AC_UPDATES_EXCEPTION_SHUTDOWN_DELAY: "10000"` on `ac-db-import` | `32b5720` | The same value now lives in `deploy/docker-compose.prod.yml`. The base file **still carries it** until the next upstream sync; at the sync take upstream's file unchanged (do not re-add the line). |
| `src/tools/dbimport/dbimport.conf.dist` | +7 lines: `Updates.ExceptionShutdownDelay = 10000` with comment | `a9a2ee5` | The key is real (`src/server/database/Updater/DBUpdater.cpp`, also in `worldserver.conf.dist`). Redundant with the compose env. Take upstream's file; re-add only if upstream's dbimport conf lacks the key and you want it for non-docker runs. |
| `src/server/scripts/Custom/custom_script_loader.cpp` | new file (26 lines, empty `AddCustomScripts()`) | `d6e0c92` | `Custom/*` is gitignored upstream; the Docker build needs this loader to exist. Keep (upstream has no file at this path, so a tree copy does not conflict; make sure the copy does not delete it). |
| `.gitignore` | +2 lines `external/` (WoWee downloads, `97255a0`); *push*: `!/modules/mod-morphdeck`, `!/modules/mod-morphdeck/**`, `/deploy/.env` | `97255a0`, *push* | Re-apply all of them in the CUSTOM section / after `!/modules/*.cmake`. Without the module lines new module files are silently untracked. |
| `.gitattributes` | +6 lines: `*.png/*.glb/*.jpg/*.blend binary` | `6aef3e4` | Re-apply (binary art assets). |
| `README.md` | replaced at import by the MorphDeck README (`ef7577b`, `276a6fd`, `8b9b1ad`) | — | Ours. Keep ours. |
| `data/sql/demozone/*.sql` (2 files) | added | `a17ffb4`, `8fde367` | Deleted by this push (M0, D5). Expected: none left. |

`CLAUDE.md` came with the import and no later commit touched it (`git log -- CLAUDE.md` = `bee8f6c` only):
treat it as upstream's; diff it at the sync and keep any local agent rules you add later.

Under `src/`, `data/`, `apps/`, `deps/`, `conf/`: **no other deviation** (the diff above lists only the
`Custom` loader, the dbimport conf and the two demozone files being deleted).

### 2.2 Paths with no upstream counterpart (ours)

Never overwritten by an upstream tree copy; exclude them from any "delete what upstream doesn't have" step.

- `modules/mod-morphdeck/**` — the module (first commit `ef7577b`)
- `deploy/**` (*push*), `.github/workflows/morphdeck.yml` (*push*), `UPSTREAM.md` (*push*)
- `docs/**` (upstream uses `doc/`, which is untouched), `design/**`
- `demo/**`, `dist/**`, `content/**`, `assets/**`
- `scripts/morphdeck-wowee/**`, `scripts/morphdeck-status-watchdog.sh`, `tools/wowee/**`
- `Makefile` (WoWee asset pipeline targets, `68c5466`)

## 3. Update procedure without history (works today)

*(Not executed by the agent.)* Needs only ordinary commits.

1. Back up the realm: `deploy/backup.sh pre-core-update` (`docs/prod-readiness/RUNBOOK.md` §3).
2. In a scratch directory, clone upstream at the target commit:

   ```bash
   git clone https://github.com/azerothcore/azerothcore-wotlk.git /tmp/ac-upstream
   git -C /tmp/ac-upstream checkout <target-commit>
   ```

3. Copy upstream's tree over ours, excluding `.git` and everything in §2.2 and the files to keep from §2.1:

   ```bash
   rsync -a --delete \
     --exclude=.git --exclude=/modules/mod-morphdeck --exclude=/deploy --exclude=/docs --exclude=/design \
     --exclude=/demo --exclude=/dist --exclude=/content --exclude=/assets --exclude=/scripts/morphdeck-wowee \
     --exclude=/scripts/morphdeck-status-watchdog.sh --exclude=/tools/wowee --exclude=/Makefile \
     --exclude=/UPSTREAM.md --exclude=/README.md --exclude=/.github/workflows/morphdeck.yml \
     --exclude=/src/server/scripts/Custom/custom_script_loader.cpp \
     --exclude=/env --exclude=/var --exclude=/build --exclude=/conf/*.conf \
     --exclude=/external --exclude=/.claude --exclude=/.env* \
     /tmp/ac-upstream/ ./
   ```

   (Check the exclude list against §2 first; `--delete` removes files upstream deleted.)
4. Review `git status` / `git diff --stat`. Re-apply the `.gitignore` and `.gitattributes` lines from §2.1.
   Do **not** re-add the `docker-compose.yml` line (it is in `deploy/docker-compose.prod.yml`).
5. Re-run the module lint: `bash modules/mod-morphdeck/tools/lint.sh`.
6. Re-check every API the module relies on (`VERIFIED` in SPEC-00/M0/M2) that the upstream diff touches:

   ```bash
   git diff --stat HEAD -- src/server/game/Scripting/ScriptDefines/PlayerScript.h \
     src/server/game/Scripting/ScriptedGossip.h src/server/database/Database/DatabaseWorkerPool.h \
     src/server/game/Spells/Spell.h src/server/game/Chat/Chat.h src/server/database/Updater/UpdateFetcher.cpp
   ```

   (Locate each with `git ls-files | grep` if a path moved.)
7. Schema drift (SPEC-00 §3.3): for every table our SQL inserts into, look for new `ALTER TABLE` upstream, and
   for IDs in our ranges (SPEC-00 §2):

   ```bash
   git diff --name-only HEAD -- data/sql/updates | xargs grep -nE \
     'ALTER TABLE `(creature|creature_template|creature_template_model|creature_template_addon|item_template|quest_template|quest_template_addon|creature_loot_template|creature_queststarter|creature_questender|gossip_menu|npc_text|module_string|command)`'
   git diff --name-only HEAD -- data/sql/updates | xargs grep -nE '\b(9[01][0-9]{4}|90[0-9]{5})\b'
   ```

   Reconcile any hit with a **new** module SQL file (never edit an applied one).
8. Build and run the unit tests (CI `build-test`, or locally with `-DBUILD_TESTING=ON -DMODULES=static`, then
   `./src/test/unit_tests --gtest_filter='Morphdeck*'` from the build directory).
9. Deploy to a scratch stack, `deploy/smoke.sh --expect M2`; then the RUNBOOK §3 upgrade on the real realm.
10. Commit as "Update AzerothCore to <upstream sha>" and record the new fingerprint in §1.

## 4. Graft procedure (HUMAN, optional — H4)

*(Instructions only. The agent did not run any of this: it rewrites nothing but does create merge commits and
fetches a large history.)* After this, `git merge upstream/master` works normally.

1. Add upstream and fetch:

   ```bash
   git remote add upstream https://github.com/azerothcore/azerothcore-wotlk.git
   git fetch upstream
   ```

2. Find the imported commit by fingerprint (exact subtree match):

   ```bash
   for c in $(git rev-list --since=2026-07-01 --until=2026-07-15 upstream/master); do
     [ "$(git rev-parse "$c:data/sql/updates/db_world")" = c7946653bdc3f5f84634ac59a3b1bef100bd5969 ] \
       && [ "$(git rev-parse "$c:deps")" = 974e8adf50148cdfb7917c48fb94dc118b933ed4 ] \
       && [ "$(git rev-parse "$c:src/server/game")" = fa87a1b86623313537fe698f40b33306ab6f2039 ] \
       && echo "$c"
   done
   ```

   Several consecutive commits can match if they only touched other paths; also compare `src` against
   `6c578b1d…` (the `src` tree at `bee8f6c`) and pick the match. If nothing matches, widen the date range.

3. On a branch, record that commit as a second parent **without changing the tree**:

   ```bash
   git checkout -b graft-upstream
   git merge -s ours --allow-unrelated-histories -m "Graft upstream history at <upstream sha>" <upstream sha>
   git diff HEAD~1 --stat          # must be empty
   ```

4. Review, merge the branch into the default branch, push. From then on, core updates are
   `git fetch upstream && git merge upstream/master`, resolving conflicts only in the §2.1 files.
