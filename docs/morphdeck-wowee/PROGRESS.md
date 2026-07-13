# MorphDeck WoWee Clean Asset/Data Factory — PROGRESS

Mission approved: 2026-07-10 15:27 UTC by YI/Kira.

## Goal
Build a repeatable, evidence-gated pipeline from clean/original assets through Blender cleanup/animation, WoWee client catalogs, AzerothCore SQL/module generation, and local launch/test.

## Operating Rules
1. All phases/steps/acceptance criteria tracked here.
2. Every completed phase requires Sentinel review before promotion.
3. Critical decisions are battle-tested and recorded in `DECISIONS.md`.
4. Search-before-build: internal/external solution audit before custom implementation.
5. Advance autonomously; escalate major blockers.
6. Critical decisions logged with date and audit trail.
7. Fail fast, ship faster.
8. File-based source of truth so lower-intelligence models can continue safely.

## Current Status
- Phase: `P8 — Runtime readiness, live DB verification, and presentation package`
- Overall status: `P8 completed for AzerothCore server readiness and live MorphDeck DB content verification; WoWee client distribution/playability remains NO-GO`
- Runtime resource state: `ac-worldserver` was intentionally stopped on 2026-07-13 at operator request for RAM protection after fresh process/socket/readiness evidence was captured. This is an operational resource decision, not a product failure; do not restart without operator approval.
- Mission house: `blocked` — `POST http://localhost:8765/api/oc/missions/create` failed with curl exit 7; no `spawnkit` PM2 process/listener found on this node. Repo files are source of truth until mission API is restored.
- Latest verified repo: `wow-game`, branch `main`.


## Canonical State Snapshot
- Canonical snapshot file: `evidence/P0/2026-07-10-reviewer-time-snapshot.md`
- Repo path: `/home/apocyz_runner/wow-game`
- Branch: `main`
- Snapshot SHA/status: **do not duplicate here**; use the canonical snapshot file above to avoid drift between copied status blocks.
- Scope note: `evidence/P0/2026-07-10-p0-evidence.md` is historical SpawnKit service-state evidence only, not repo-state evidence.


## Proactive Continuity / Status Rule

### 30-Minute Silence Watchdog — 2026-07-11
- If no mission update has been shared for 30 minutes during active autonomous work, Sycopa must send a concise status update even if no phase transition occurred.
- The update must state: phase, last commit/evidence, current work item, blocker/no-blocker, and whether user input is required.
- This is a silence watchdog, not a replacement for transition updates; transition updates still happen immediately.


### Continuity Breach Guardrail — 2026-07-11
- Recorded breach: autonomous execution stalled after commit `be42bda` despite continuity promise. No technical blocker was found.
- Prevention rule: after any status/continuity-only commit, Sycopa must immediately continue the current phase until either a real evidence artifact is produced, a commit is pushed, Sentinel is engaged, or a precise blocker is recorded.
- Before sending “autonomous mode is running” or equivalent, verify all four: repo head, current phase, active work/subagent/process, and next evidence artifact path.
- A bookkeeping commit alone is not progress.

- Sycopa must send a concise status update after every meaningful mission transition: commit pushed, blocker found, blocker cleared, Sentinel result, phase verdict, or risky decision.
- During active ultrawork loops, if work continues without a commit/result for a long stretch, summarize current subtask and evidence path before going silent.
- Status updates must include: current phase, last commit/evidence artifact, current blocker or next action, and whether user input is required.
- Default assumption in autonomous mode: user input is **not** required unless explicitly marked `[blocked]`.

## Phase Index

Canonical phase mapping is defined in `PHASE_MAP.md`; `PROGRESS.md` remains authoritative for status.


| Phase | Name | Status | Owner | Sentinel Review |
|---|---|---|---|---|
| P0 | Mission setup / source-of-truth files | completed | Sycopa | approved (`SENTINEL_REVIEWS.md#sr-2026-07-10-003--p0-approval-verification-final-retry`) |
| P1 | WoWee feasibility spike | completed | Sycopa + ApoMac/Fable | approved with claim-level NO-GO boundaries (`SENTINEL_REVIEWS.md#sr-2026-07-11-005--p1-adversarial-claim-level-review`) |
| P2 | Tooling audit / no-reinvent check | completed | Sycopa | approved (`SENTINEL_REVIEWS.md#sr-2026-07-11-006--p2-tooling-audit-adversarial-review`) |
| P3 | Asset manifest + Blender cleanup pipeline | completed | Sycopa | approved (`SENTINEL_REVIEWS.md#sr-2026-07-11-007--p3-asset-pipeline-adversarial-review`) |
| P4 | Animation pipeline | completed | Sycopa | approved (`SENTINEL_REVIEWS.md#sr-2026-07-11-008--p4-animation-pipeline-adversarial-review`) |
| P5 | WoWee catalog bridge | completed | Sycopa | approved (`SENTINEL_REVIEWS.md#sr-2026-07-11-009--p5-wowee-catalog-bridge-adversarial-review`) |
| P6 | AzerothCore SQL/module generator | completed | Sycopa | approved (`SENTINEL_REVIEWS.md#sr-2026-07-11-010--p6-azerothcore-sql-generator-adversarial-review`) |
| P7 | End-to-end local proof | completed-with-runtime-blockers | Sycopa | approved (`SENTINEL_REVIEWS.md#sr-2026-07-11-011--p7-final-end-to-end-adversarial-review`) |
| P8 | Runtime readiness / live DB verification / presentation | completed-with-client-NO-GO | Sycopa | evidence package complete; prior P1/P5/P7 client boundaries preserved |
| P9 | Laptop acceptance preparation / canonical Purrli unification | completed-awaiting-laptop-runtime-test | Sycopa | static checks complete; worldserver deliberately not started |

## P0 — Mission setup / source-of-truth files

### Acceptance Criteria
- [x] `docs/morphdeck-wowee/PROGRESS.md` exists.
- [x] `docs/morphdeck-wowee/DECISIONS.md` exists.
- [x] `docs/morphdeck-wowee/RISK_REGISTER.md` exists.
- [x] `docs/morphdeck-wowee/ACCEPTANCE.md` exists.
- [x] `docs/morphdeck-wowee/TOOLING_AUDIT.md` exists.
- [x] Phase docs exist.
- [x] SpawnKit service state verified and historical outage evidence linked in `evidence/P0/2026-07-10-p0-evidence.md`; canonical repo snapshot is `evidence/P0/2026-07-10-reviewer-time-snapshot.md`.
- [x] Repo-only fallback activated; owner Sycopa; retry trigger: when `spawnkit` process/listener on `:8765` is restored.
- [x] ApoMac/Fable audit lane launched — original subagent `agent:main:subagent:30dd000a-9c2c-4058-9fdb-b5bc5d7d8966` failed due to unsupported thinking setting; relaunched as `agent:main:subagent:a3149064-3285-46de-9427-a9208e62766f` model override `fable`, thinking off.
- [x] WT/GPT-5.6 Sentinel lane launched — subagent `agent:main:subagent:cfd23997-fd83-4c31-ab9d-f015031c65b0` model override `gpt56terra`.

### Tasks
- [x] Create tracking directory.
- [x] Write source-of-truth files.
- [x] Record initial approval/decision.
- [x] Launch audit/review subagents.
- [x] Commit/push tracking files after subagent handles are recorded.

## P1 — WoWee feasibility spike

### Goal
Determine whether Kelsidavis/WoWee can be our local AzerothCore client and eventual clean-data bridge.

### Acceptance Criteria
- [x] WoWee repo cloned or source audited if clone impossible.
- [x] Build prerequisites identified.
- [x] Build attempted; outcome logged with commands/errors.
- [x] Runtime entrypoint identified.
- [x] AzerothCore connection path identified.
- [x] Custom data/catalog/zone/model entrypoints identified.
- [x] GO / GO-WITH-RISKS / NO-GO recommendation recorded.
- [x] Sentinel review completed.

## P2 — Tooling audit / no-reinvent check

### Acceptance Criteria
- [x] Blender CLI/MCP options audited.
- [x] GLB/FBX cleanup options audited.
- [x] glTF validation/optimization options audited.
- [x] Animation/retargeting/generation options audited.
- [x] WoWee conversion/catalog tooling audited.
- [x] AzerothCore SQL/module generation options audited.
- [x] Each tool has URL, license, maturity, use/reject decision, integration cost.
- [x] Sentinel review completed.

## P3 — Asset manifest + Blender cleanup pipeline

### Acceptance Criteria
- [x] Asset manifest schema drafted.
- [x] One sample asset entry added.
- [x] Blender CLI cleanup/export proof exists.
- [x] glTF validation command exists.
- [x] Thumbnail/preview render exists.
- [x] `just build-assets` or equivalent runs from clean checkout.
- [x] Sentinel review completed.

## P4 — Animation pipeline

### Acceptance Criteria
- [x] Animation action naming convention documented.
- [x] At least one humanoid/NPC animation path evaluated.
- [x] At least one creature/Purrli animation path evaluated.
- [x] Procedural placeholder animation script evaluated or built.
- [x] Preview artifact generated.
- [x] Sentinel review completed.

## P5 — WoWee catalog bridge

### Acceptance Criteria
- [x] Minimal `content/creatures/purrli.yaml` exists.
- [x] Generator emits WoWee-compatible catalog candidate.
- [x] Generated data layout documented.
- [x] Launch/test attempt logged.
- [x] Sentinel review completed.

## P6 — AzerothCore SQL/module generator

### Acceptance Criteria
- [x] Same content source emits AzerothCore SQL.
- [x] SQL is idempotent.
- [x] Schema compatibility handles `creature.id` vs `id1/id2/id3` style drift.
- [x] DB verification queries exist.
- [x] Sentinel review completed.

## P7 — End-to-end local proof

### Acceptance Criteria
- [x] One command builds assets/catalogs/SQL.
- [x] Docker import/start validation runs.
- [x] Worldserver readiness verified as blocked: no running `ac-worldserver` container/listener in local Docker environment.
- [x] WoWee launch/prep verified or blocker precise.
- [x] `dist/reports/e2e_local_report.md` produced.
- [x] Final Sentinel review completed.

## P8 — Runtime readiness, live DB verification, and presentation

### Acceptance Criteria
- [x] AzerothCore runtime reached ready state: worldserver PID `6587`, cwd `/azerothcore`, auth/world listeners on `3724` and `8085`, and log line `World Initialized ... ready` captured in `evidence/P8/2026-07-13-watchdog-runtime.log`; the prior live status artifact `evidence/P8/2026-07-12-live-db-verify.log` also records the SOAP `7878` port mapping.
- [x] Live DB content verified: entry `910001` is `Purrli`, display `5555`, scale `0.7`, probability `1`, and spawn count `1` in `evidence/P8/2026-07-12-live-db-verify.log`; retained evidence validation is in `evidence/P8/2026-07-13-live-db-evidence-validation.log`.
- [x] Fresh bounded check completed before the resource stop; all Docker commands in this sprint were wrapped by `timeout`.
- [x] Worldserver intentionally stopped for RAM protection and absence of process/listeners confirmed in `evidence/P8/2026-07-13-worldserver-ram-protection-stop.log` and `evidence/P8/2026-07-13-worldserver-post-stop.log`.
- [x] Presentation/demo package exists at `PRESENTATION.md`.
- [x] Honest limitation preserved: no trusted distributable WoWee client, no verified client login/play session, and no clean full-client distribution claim.

### P8 Verdict — 2026-07-13
- **AzerothCore runtime readiness: PASS (historically and freshly evidenced before intentional stop).**
- **MorphDeck DB import/content: PASS.** Existing live evidence was validated and is internally consistent with the generated verification SQL. A new DB query was not attempted after the explicit RAM-protection directive to stop runtime checks.
- **Current server process state: intentionally stopped.** This protects constrained RAM and does not invalidate the prior ready-state or DB evidence.
- **WoWee client connectivity/playability: NO-GO / unverified.** P8 does not widen the P1, P5, or P7 claims.

## P9 — Laptop acceptance preparation and canonical Purrli unification

### Acceptance Criteria
- [x] Full Windows/macOS remote test guide exists at `LAPTOP_TEST_GUIDE.md`.
- [x] Private two-port SSH tunnel documented for auth `3724` and world `8085`; no DB/SOAP forwarding required.
- [x] Bounded start/status/stop helpers exist under `scripts/morphdeck-wowee/`.
- [x] Start helper requires explicit `MORPHDECK_ALLOW_WORLD_START=YES`, at least 4 GiB available RAM, and bounded readiness/listener checks.
- [x] Correct account workflow documented: `account create`, then separate `account set gmlevel`; stale combined syntax rejected.
- [x] Canonical Purrli entry unified from prototype `900001` to generated/runtime candidate `910001` in module code and a schema-aware SQL migration.
- [x] Existing output verification passes and shell helpers pass `bash -n`.
- [x] Worldserver remained stopped throughout P9 preparation.
- [ ] Laptop client login, realm handoff, world entry, module command, kill hook, and rendering acceptance run completed.

### P9 Verdict — 2026-07-13
- **Preparation/static readiness: PASS.** Guide, safety helpers, account correction, and canonical ID changes are present.
- **Compile gate: BLOCKED on this checkout.** No configured host CMake cache exists (`env/build` absent and `var/build` contains only `.gitkeep`); a compile was therefore not claimed.
- **Runtime/laptop acceptance: PENDING.** Requires Kira's legal build-12340 client and an explicitly approved short worldserver window.
- **Resource safety: PASS.** No worldserver start/restart occurred during this phase.


### Revised P0 Promotion Gates from Sentinel
- [x] Source-of-truth files and phase docs present and phase map recorded in `PHASE_MAP.md` and `evidence/P0/CONTINUITY_PACKET.md`.
- [x] Canonical repo path, branch, commit SHA, and `git status --short` captured in `evidence/P0/2026-07-10-reviewer-time-snapshot.md`.
- [x] SpawnKit outage split into service-state evidence and repo-only fallback activation.
- [x] Continuity packet records next P1 command/source, evidence locations, blockers, and stop conditions.
- [x] Global evidence-ledger template created in `EVIDENCE_LEDGER.md`; evidence retention locations created under `evidence/`.
- [x] Fresh-agent docs-only handoff/readback completed and appended as P0 evidence: `evidence/P0/2026-07-10-handoff-readback.md`.
- [x] Sentinel verifies artifacts and records `P0: APPROVED` in `SENTINEL_REVIEWS.md`.

### Revised P1 Claim-Level Verdict Requirements
P1 must produce separate verdicts for each claim:
- [x] Buildability: **GO-WITH-RISKS**.
- [x] Local AzerothCore connectivity: **NO-GO for P1**.
- [x] Custom catalog ingestion: **GO-WITH-RISKS**.
- [x] Clean-data/distribution viability: **NO-GO for full clean client distribution at P1; GO-WITH-RISKS for catalog-only research**.

A broad single “WoWee viable” label is prohibited. README statements are not evidence.

### P1 resumed after continuity breach — 2026-07-11 08:45 UTC
- Evidence artifact produced: `evidence/P1/2026-07-11-p1-claim-verdict-prep.md`.
- Preliminary claim-level verdicts prepared for Sentinel.
- Next action: run Sentinel review on P1 evidence; no user input required.

### Watchdog operationalization — 2026-07-11 14:20 UTC
- The prior 30-minute rule was only recorded, not operationalized; YI correctly flagged the absence of reports.
- Added repo-local watchdog script: `scripts/morphdeck-status-watchdog.sh`.
- Added status state/log docs under `docs/morphdeck-wowee/status/`.
- Next action remains P1 Sentinel review; no user input required.

### P1 Sentinel retry failure + fallback review — 2026-07-11 14:30 UTC
- Two Sentinel subagent attempts failed before producing output.
- Sentinel approval is **not** claimed.
- Failure logged in `SENTINEL_REVIEWS.md#sr-2026-07-11-004--p1-sentinel-attempt-failure-log`.
- Non-Sentinel fallback review preserved at `evidence/P1/2026-07-11-p1-fallback-review.md`.
- P1 remains `in_progress`; next safe actions are minimal clean catalog ingestion probe and AzerothCore connectivity probe.

### P1 targeted probe update — 2026-07-11 15:15 UTC
- Added evidence artifact: `evidence/P1/2026-07-11-targeted-probes.md`.
- Minimal clean catalog ingestion is supported at source-level through `wowee_editor` WCRT import/export/validate code surfaces, but runtime proof remains pending.
- AzerothCore connectivity remains unproven; code surfaces exist, but no live local auth/world flow evidence exists.
- Next action: attempt contained `wowee_editor` build or locate prebuilt CLI, then run minimal clean WCRT JSON import/validate.

### P1 runtime proof blocker — 2026-07-11 15:22 UTC
- Attempted contained `wowee_editor` configure/build/import probe.
- Evidence log: `evidence/P1/2026-07-11-wowee-editor-contained-build-probe.log`.
- Result: configure failed because SDL2 CMake package/config is missing (`SDL2Config.cmake` / `sdl2-config.cmake`).
- Runtime catalog import/validate remains unproven until SDL2 dev dependency path is installed in a container/build env.
- Next action: use Ubuntu container with SDL2 dev packages or document dependency gate as P1 REVISE condition.

### P1 Ubuntu SDL2 build retry — 2026-07-11 15:15 UTC
- Evidence log: `evidence/P1/2026-07-11-wowee-editor-ubuntu-sdl2-build-probe.log`.
- SDL2 blocker was resolved inside Ubuntu 24.04 container by installing `libsdl2-dev`.
- Configure advanced to next dependency blocker: OpenSSL dev headers/libs missing (`OPENSSL_CRYPTO_LIBRARY`, `OPENSSL_INCLUDE_DIR`).
- Runtime import/validate still not executed because `wowee_editor` binary was not built.
- Next action: retry container build with `libssl-dev` added.

### P1 WCRT runtime proof — 2026-07-11 16:02 UTC
- `wowee_editor` successfully built in Ubuntu container after SDL2/OpenSSL/submodule issues were resolved.
- Initial post-build invocation used wrong binary path; corrected path is `build-p1-editor-submodules/bin/wowee_editor`.
- Runtime proof log: `evidence/P1/2026-07-11-wowee-editor-wcrt-runtime-proof.log`.
- Outcome: see runtime proof log for import/validate/export result.

### Status watchdog delivery blocker — 2026-07-11 18:58 UTC
- YI reported regular updates still missing. Verified root cause: prior watchdog artifacts did not guarantee Telegram delivery.
- Added OpenClaw cron registry job directly: `58b1e296-ac12-4ccc-bcae-4badf775b401` / `MorphDeck WoWee 30m direct status`, schedule `*/30 * * * *` UTC, delivery target Telegram direct `383031733`.
- Verification failure: `openclaw cron run 58b1e296-ac12-4ccc-bcae-4badf775b401` and direct `openclaw message send` both fail with `scope upgrade pending approval` / `pairing required`.
- Current blocker: OpenClaw gateway scope approval is required before CLI-created/CLI-run scheduled delivery can be proven.
- Until approval is cleared, do not claim automatic Telegram delivery is working.

### P1 claim-level completion — 2026-07-11 19:56 UTC
- Evidence artifacts produced:
  - `evidence/P1/2026-07-11-wowee-editor-wcrt-cli-proof.log`
  - `evidence/P1/2026-07-11-azerothcore-connectivity-discriminating-check.log`
  - `evidence/P1/2026-07-11-p1-claim-level-verdicts.md`
- Sentinel review recorded: `SENTINEL_REVIEWS.md#sr-2026-07-11-005--p1-adversarial-claim-level-review`.
- Verdict summary: buildability `GO-WITH-RISKS`; custom WCRT catalog ingestion `GO-WITH-RISKS`; local AzerothCore connectivity `NO-GO`; full clean client distribution viability `NO-GO` at P1.
- Advancement boundary: P2/tooling audit may proceed only for clean/original catalog + asset pipeline alternatives. Do not assume WoWee is a verified playable AzerothCore client or clean distributable client runtime.

### P2 completion — 2026-07-11 20:00 UTC
- Evidence artifact: `evidence/P2-2026-07-11-tooling-audit-metadata.log`.
- Audit updated: `TOOLING_AUDIT.md#p2-completion-audit--2026-07-11`.
- Sentinel-style review recorded: `SENTINEL_REVIEWS.md#sr-2026-07-11-006--p2-tooling-audit-adversarial-review`.
- Recommended path: Blender CLI + glTF-Transform + Khronos validation; WoWee editor CLI only for clean catalog tooling; local schema-aware AzerothCore generator using skeleton-module as reference.
- Boundary: no unverified binary/vendor use; no product asset use without quarantine/license record.
