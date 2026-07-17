# C25 — AC-15 documentation / provenance / release closure evidence

Cycle C25 is a docs/provenance/release cycle: no gameplay, protocol, or client change; no live runs re-executed (C19–C24 committed evidence stands). Deliverables: `STORMBREAK_IMPLEMENTATION_NOTE.md`, the reconciled `STORMBREAK_PROGRESS.md`, the committed `STORMBREAK_ARENA_ANALYSIS.md` (supersession banner), module/top-level README updates, the SQL DELETE↔INSERT adjacency fix, and this evidence set.

## Gate logs

| Log | What it shows |
|---|---|
| `c25-acceptance-pre-fix-at-55ad72e.log` | `stormbreak_acceptance.py` at HEAD `55ad72e` (before the C25 SQL edit): 25/25, `STORMBREAK_ACCEPTANCE_OK`, exit 0. Runs 46 distinct pinned Stormbreak gtests across 51 filtered UNIT invocations against the **prebuilt** `build/src/test/unit_tests` binary (the script never builds — it exits FATAL if the binary is missing); see the erratum below. |
| `c25-acceptance-postcommit.log` | The re-proof at the C25 commit (the suite reads committed HEAD blobs and refuses working-tree drift, so the post-fix run must follow the commit — C22/C23 pattern). Added by the follow-up log commit. |
| `c25-sentinel-acceptance-postcommit.log` | The 25/25 re-proof at the C25 sentinel-erratum commit (same commit-first pattern). Added by the follow-up log commit. |
| `c25-codestyle-sql-initial.log` | First runnable codestyle-sql of the mission (exit 1): 16 DELETE↔INSERT adjacency errors across the five Stormbreak SQL files + 8 intended custom-entry `creature_template` deletion errors. |
| `c25-codestyle-sql-postfix.log` | After the C25 reorder (adjacent per-table DELETE→INSERT pairs, values byte-identical): only the 8 intended custom-entry deletion errors remain (exit 1 by linter design — see below). |
| `c25-codestyle-cpp.log` | codestyle-cpp clean, exit 0. |
| `c25-verify-outputs.log` | `verify_outputs.py` exit 0 — demo/Purrli/catalog/SQL generator regression green. |

## Erratum — acceptance-suite scope (supersedes the `f060d14` wording)

The `f060d14` version of this README (and of `STORMBREAK_PROGRESS.md` §11/§13 and
`STORMBREAK_IMPLEMENTATION_NOTE.md` §6) claimed the acceptance suite "builds and runs the 88
Stormbreak gtests". Both halves were wrong; the script itself refutes them:

- **It does not build.** `stormbreak_acceptance.py` requires an already-built
  `build/src/test/unit_tests` binary (`--unit-tests` default) and exits FATAL with
  "Build it first" if the binary is missing or not executable. No cmake/make step is invoked.
- **It does not run 88 gtests.** Its 25 assertions carry 21 UNIT check groups that pin
  **46 distinct Stormbreak gtest cases across 51 filtered invocations** (four distinct cases
  are re-pinned by more than one assertion, producing five surplus invocations — 51 minus 46;
  each group is one `--gtest_filter` run whose
  ran-count must equal its requested count).

Correct statement: the acceptance suite is a *subset* gate over the prebuilt binary. The full,
unchanged **88/88** Stormbreak suite is attested by the committed C24 log
`../c24-runtime-qa/phase6-c24-ctest.log` (commit `cdc7a5d`); no C++ source changed between C24
and C25 (`git diff cdc7a5d..HEAD -- src/ modules/` touches only `modules/mod-morphdeck/README.md`),
so that result stands for this tree.

## How codestyle-sql was made runnable

The script hard-codes `git fetch origin master`; this repository's GitHub remote has only `main`. Since `origin/main` == the mission baseline `4499dee`, a temporary local branch `master` was created at that SHA and the `origin` URL pointed at the local repository for the duration of the run, then both were fully restored (`git remote -v` re-verified, temp branch deleted, `refs/remotes/origin/master` removed). The diff base the script saw is therefore byte-identical to the real `origin/main`.

## The 8 remaining errors are intended, not waived

`codestyle-sql.py` categorically flags `DELETE FROM creature_template` ("If this error is intended, please notify a maintainer"). That guard protects stock sniffed rows; the Stormbreak files delete only their own custom entries 900100–900110, and CLAUDE.md's idempotency rule (every INSERT preceded by a matching DELETE) requires those deletions. This is the documented intended case — recorded here as the maintainer note the linter asks for. Consequence: codestyle-sql exits 1 on this branch by design; the adjacency defects it found (a real convention violation) were fixed this cycle.

## Push / SHA-equality record

The AC-01 "final local HEAD equals the pushed branch HEAD" tick in `STORMBREAK_PROGRESS.md` is verified operationally at release: after the final C25 push, `git rev-parse HEAD` must equal `git rev-parse origin/apomac/stormbreak-arena` (also re-checked via `git ls-remote`). The command outputs are recorded in the C25 pull-request body rather than a committed file (any file recording the final SHA would change that SHA).

## Decisions recorded

- Orphaned working-tree evidence (`evidence/stormbreak-phase-a/{client-runtime/, phase3-c7-*.log, phase3-c8-*.log, rebuild-and-recreate.log, worldserver-build.log}`) stays **untracked**: no committed doc cites it (the C22 adversarial log names `phase3-c7-ctest.log` only as a refused-uncommitted example). Preserved on disk, excluded from staging.
- Unrelated working-tree items preserved untouched: `tools/wowee/bake_all_palettes.py`, `tools/wowee/glb2wom_palette.py`, `logs/`, and the uncommitted `.gitignore` `.omx/` line (not ours; left unstaged).
- WoWee client commits remain local-only (their `origin` is the third-party `Kelsidavis/WoWee`); publishing is an ownership decision, documented in the implementation note §9.
