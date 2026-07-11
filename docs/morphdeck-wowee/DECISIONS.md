# MorphDeck WoWee Clean Asset/Data Factory — DECISIONS

Format:
- Date/time UTC
- Decision
- Status: proposed / accepted / superseded / rejected
- Evidence
- Alternatives considered
- Battle test
- Audit log

---

## D-2026-07-10-001 — Mission approved

- Date/time UTC: 2026-07-10 15:27
- Status: accepted
- Decision: Create a formal, evidence-gated mission to investigate/build the WoWee clean asset/data factory.
- Evidence: YI approved after mission proposal in Telegram.
- Alternatives considered:
  - Continue ad-hoc in chat: rejected because multi-phase work would become context fragile.
  - Jump straight to implementation: rejected because WoWee feasibility and existing tooling must be audited first.
- Battle test:
  - All future phase completion must include artifacts and Sentinel review.
- Audit log:
  - Initial mission API creation attempted via `POST http://localhost:8765/api/oc/missions/create`; failed with curl exit 7 because SpawnKit was not listening on this node.

## D-2026-07-10-002 — Files are source of truth until mission API is restored

- Date/time UTC: 2026-07-10 15:33
- Status: accepted
- Decision: Use `docs/morphdeck-wowee/*.md` as source of truth while 3D mission house is blocked.
- Evidence: `pm2 list` showed `fleet-relay` only; no `spawnkit`; `ss` showed no `:8765` listener.
- Alternatives considered:
  - Stop and wait for SpawnKit: rejected; slows mission unnecessarily.
  - Use chat memory only: rejected; unsafe for long-running/multi-model work.
- Battle test:
  - Every task update must land in `PROGRESS.md`.
- Audit log:
  - Created tracking files in `wow-game` repo.

## D-2026-07-10-003 — WoWee feasibility is Phase 1 gate

- Date/time UTC: 2026-07-10 15:33
- Status: accepted
- Decision: Before building substantial custom tooling, run a WoWee feasibility spike.
- Evidence: WoWee README claims AzerothCore compatibility, custom editor/catalogs, and module generation, but these are unverified locally.
- Alternatives considered:
  - Build Godot/custom immediately: viable fallback, but does not preserve AzerothCore momentum.
  - Use original WoW client: local-only possible, not clean/open/product-safe.
  - Use Whoa: less useful because its README says it cannot enter world.
- Battle test:
  - Build/run/custom-data entrypoints must be verified or route gets downgraded/abandoned.
- Audit log:
  - Phase P1 acceptance criteria recorded in `PROGRESS.md` and `ACCEPTANCE.md`.

## D-2026-07-10-004 — Phase-scoped ultrawork loops authorized

- Date/time UTC: 2026-07-10 16:39
- Status: accepted
- Decision: Run `/ultrawork-iteration-loop` as a phase-scoped operating pattern after analysis, starting with P1 evidence collection only.
- Evidence: YI authorized triggering the ultrawork loop for each phase once analysis is done.
- Alternatives considered:
  - Broad implementation loop now: rejected because P1 verdicts are not complete.
  - No loop: rejected because evidence collection can proceed safely under gates.
- Battle test:
  - Each loop must preserve evidence, update ledger, and stop at Sentinel review.
  - No P2/P3 implementation until P1 claim-level verdicts are reviewed.
- Audit log:
  - P1 loop pass 1 captured host/toolchain, WoWee source excerpts, release metadata/hash/listing without executing binaries.

## D-2026-07-10-005 — Third-party WoWee binaries require containment decision before execution

- Date/time UTC: 2026-07-10 16:45
- Status: accepted
- Decision: Do not execute prebuilt third-party WoWee release binaries directly on host during P1 without an explicit containment decision. Safe archive metadata/hash/listing is allowed.
- Evidence: WoWee release archive was downloaded only for SHA-256 and tar listing, then removed from working tree.
- Alternatives considered:
  - Execute release binary immediately: rejected as unnecessary risk before containment choice.
  - Avoid release entirely: rejected because release metadata/listing is useful buildability evidence.
- Battle test:
  - Next runtime test must choose prebuilt-in-container/sandbox, container build path, or native build with dependencies and preserve logs.
- Audit log:
  - Evidence files under `evidence/P1/`; release archive not committed.

## D-2026-07-10-006 — Ubuntu disposable container approved for WoWee runtime probe

- Date/time UTC: 2026-07-10 16:49
- Status: accepted
- Decision: Execute the WoWee release binary only inside a disposable Ubuntu 24.04 Docker container with explicit runtime dependencies, no host execution, no proprietary data mounted.
- Evidence: Alpine probe measured missing runtime dependencies rather than WoWee behavior. Docker is available on host.
- Alternatives considered:
  - Host execution: rejected.
  - Alpine-only conclusion: rejected because musl/minimal base is not representative.
  - Native source build now: deferred until release/container runtime probe clarifies buildability.
- Battle test:
  - Preserve complete logs.
  - Do not mount proprietary data.
  - Do not claim AzerothCore connectivity or clean-data viability from help/version/no-data probes alone.
- Audit log:
  - Next evidence file: `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-contained-runtime-probe.log`.

## D-2026-07-10-007 — Proactive continuity status required

- Date/time UTC: 2026-07-10 20:14
- Status: accepted
- Decision: Sycopa must proactively send concise status updates after every meaningful mission transition so YI does not need to ping for trivial status checks.
- Evidence: YI requested continuity after needing to ask for status.
- Alternatives considered:
  - User-poll model: rejected; creates avoidable friction and violates autonomous-mode intent.
  - Over-frequent noise: rejected; updates should be transition-based, not spam.
- Battle test:
  - Every commit/blocker/Sentinel verdict/phase verdict gets a status.
  - Each status states phase, evidence/commit, next action, and whether user input is required.
- Audit log:
  - Rule added to `PROGRESS.md`; decision recorded here.

## D-2026-07-11-008 — Autonomous continuity breach prevention

- Date/time UTC: 2026-07-11 08:40
- Status: accepted
- Decision: A continuity/status-rule commit is not sufficient progress. After promising autonomous mode, Sycopa must continue execution immediately or record a verified blocker with evidence.
- Evidence: YI challenged the stalled P1 loop after commit `be42bda`; local verification showed no hard failure, but no active WoWee/MorphDeck work and no newer P1/Sentinel artifact.
- Alternatives considered:
  - Treat as one-off: rejected; this is exactly the failure mode the continuity rule was meant to prevent.
  - Add only a chat promise: rejected; durable mission/source-of-truth guardrail required.
- Battle test:
  - Before any future “autonomous mode is running” update: verify repo head, phase status, active work/subagent/process, and next evidence artifact path.
  - If no active work exists, start/resume work before replying unless a blocker is verified.
- Audit log:
  - Added `Continuity Breach Guardrail` to `PROGRESS.md`.
  - Added durable memory guardrail in `/home/apocyz_runner/clawd/MEMORY.md`.

## D-2026-07-11-009 — 30-minute silence watchdog

- Date/time UTC: 2026-07-11 08:55
- Status: accepted
- Decision: During active autonomous mission work, if no update has been shared for 30 minutes, Sycopa must send a concise status update even if there is no transition yet.
- Evidence: YI requested: “give me updates every 30m if nothing was shared before.”
- Alternatives considered:
  - Transition-only updates: rejected; insufficient after the continuity breach.
  - Very frequent heartbeat spam: rejected; 30-minute silence window is explicit and useful.
- Battle test:
  - Every active work segment must either produce a transition update or a 30-minute silence update.
  - Each update includes phase, last commit/evidence, current work item, blocker/no-blocker, and user-input requirement.
- Audit log:
  - Added `30-Minute Silence Watchdog` to `PROGRESS.md`.

## D-2026-07-11-010 — Status watchdog requires delivery proof

- Date/time UTC: 2026-07-11 18:58
- Status: accepted
- Decision: The 30-minute update process is not considered fixed until a scheduled job can be manually run or naturally run with confirmed Telegram delivery.
- Evidence: Direct OpenClaw CLI message send and `openclaw cron run` both failed with `scope upgrade pending approval` / `pairing required`; repo-local scripts alone did not deliver updates.
- Alternatives considered:
  - Continue with markdown/script-only watchdog: rejected because it already failed to notify YI.
  - Claim cron exists because it is in `jobs.json`: rejected; existence is not delivery proof.
- Battle test:
  - Required proof is one successful run with delivery status or visible Telegram update.
  - Until then, status delivery remains a verified blocker.
- Audit log:
  - Added OpenClaw cron registry job `58b1e296-ac12-4ccc-bcae-4badf775b401`.
  - Manual run blocked by gateway pairing/scope approval.
