# P0 Continuity Packet — MorphDeck WoWee Clean Asset/Data Factory

## Canonical repo
- Path: `/home/apocyz_runner/wow-game`
- Branch: `main`
- Source of truth: `docs/morphdeck-wowee/`
- Current mission status: `P0 in_progress — Sentinel REVISE received; revised gates applied; handoff readback completed; awaiting Sentinel P0 approval`

## Phase-to-file map
Canonical phase mapping is defined in `PHASE_MAP.md`. Summary:
- P0 Mission setup / source-of-truth files → `PROGRESS.md`, `SENTINEL_REVIEWS.md`, `EVIDENCE_LEDGER.md`, `evidence/P0/`
- P1 WoWee feasibility spike → `PROGRESS.md`, support file `PHASE_0_WOWEE_SPIKE.md`, evidence `evidence/P1/`
- P2 Tooling audit / no-reinvent check → `PROGRESS.md`, `TOOLING_AUDIT.md`
- P3 Asset manifest + Blender cleanup pipeline → `PROGRESS.md`, support file `PHASE_1_ASSET_PIPELINE.md`
- P4 Animation pipeline → `PROGRESS.md`, support file `PHASE_2_ANIMATION_PIPELINE.md`
- P5 WoWee catalog bridge → `PROGRESS.md`, support file `PHASE_3_CATALOG_BRIDGE.md`
- P6 AzerothCore SQL/module generator → `PROGRESS.md`, support file `PHASE_4_ACORE_GENERATOR.md`
- P7 End-to-end local proof → `PROGRESS.md`, support file `PHASE_5_E2E_LOCAL_TEST.md`

## Exact next safe action
After Sentinel records `P0: APPROVED`, run the first P1 retrieval/source-audit command from repo root:

```bash
mkdir -p docs/morphdeck-wowee/evidence/P1 external &&   git ls-remote https://github.com/Kelsidavis/WoWee.git HEAD refs/heads/* refs/tags/*   2>&1 | tee docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ls-remote.log
```

Expected evidence path: `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ls-remote.log`.

Do not clone/build yet until the remote/commit evidence is recorded and the claim-level P1 ledger rows are prepared.

## P1 source to audit after P0 approval
- WoWee canonical remote candidate: `https://github.com/Kelsidavis/WoWee`
- Required before claiming any P1 pass: immutable commit/tag, submodule/LFS state, host/toolchain inventory, exact commands, logs, hashes.

## Known blockers
- SpawnKit mission house API is not listening on `:8765` on this node. Repo-only fallback is active.
- Tooling audit first Fable lane failed due unsupported thinking setting; retry lane exists.

## Stop conditions / do-not-infer list
- Do not infer WoWee viability from README claims.
- Do not infer clean/open/distributable viability if any required runtime input has unclear rights.
- Do not mark a generated catalog as accepted unless runtime/editor/parser evidence proves it is consumed.
- Do not claim phase completion from unchecked boxes, chat, or transient logs without an evidence-ledger row.
- Do not treat local-only proprietary-data testing as product-clean feasibility.


## Reviewer-time canonical snapshot
- Evidence file: `evidence/P0/2026-07-10-reviewer-time-snapshot.md`
- Branch: `main`
- HEAD snapshot: `12ee77612be2db8ff6639c052ba52287fe390898` (`12ee776`)
- Working tree status scope: `docs/morphdeck-wowee`
- This same snapshot is recorded in `PROGRESS.md` and `evidence/P0/2026-07-10-reviewer-time-snapshot.md`.
