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
