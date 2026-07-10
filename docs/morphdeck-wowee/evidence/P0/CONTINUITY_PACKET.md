# P0 Continuity Packet — MorphDeck WoWee Clean Asset/Data Factory

## Canonical repo
- Path: `/home/apocyz_runner/wow-game`
- Branch: `main`
- Source of truth: `docs/morphdeck-wowee/`
- Current mission status: `P0 in_progress — Sentinel REVISE received; revised gates applied; handoff readback completed; awaiting Sentinel P0 approval`

## Phase-to-file map
- P0/P1 current status and checklists: `PROGRESS.md`
- Critical decisions/audit trail: `DECISIONS.md`
- Global definition of done and evidence rules: `ACCEPTANCE.md`
- Risks: `RISK_REGISTER.md`
- Tooling audit: `TOOLING_AUDIT.md`
- Sentinel reviews: `SENTINEL_REVIEWS.md`
- P0 evidence: `evidence/P0/`
- P1 evidence: `evidence/P1/`

## Exact next safe action
1. Read `SENTINEL_REVIEWS.md` section `SR-2026-07-10-001`.
2. Verify `PROGRESS.md` P0 revised gates and `ACCEPTANCE.md` evidence-ledger rules.
3. Perform docs-only handoff/readback using this packet.
4. Do not promote P0 until Sentinel records `P0: APPROVED`.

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


## Current committed state before remediation commit
- Branch: `main`
- HEAD: `fd77b14a7b01c140a32b9533c4025a9155d5075e` (`fd77b14`)
- Note: A remediation commit follows this snapshot to record the handoff and direct `PROGRESS.md` canonical state.
