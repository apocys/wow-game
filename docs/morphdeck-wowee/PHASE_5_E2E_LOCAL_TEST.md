# PHASE_5_E2E_LOCAL_TEST

Canonical mapping: **P7 — End-to-end local proof**.

Status source: `PROGRESS.md` section `P7 — End-to-end local proof`.

Phase map: `PHASE_MAP.md`.

## One-command local proof

- `scripts/morphdeck-wowee/build_all.sh`
- `make morphdeck-wowee-all`

The command builds assets, validates GLB structure, emits animation metadata, emits WoWee catalog candidates, emits AzerothCore SQL, and writes `dist/reports/morphdeck_wowee_verify.json`.

## Runtime/import boundary

Docker availability is checked in P7 evidence. If a live AzerothCore DB/worldserver stack is not present or is too expensive to build within the phase window, P7 records a precise blocker rather than claiming runtime readiness. WoWee launch remains bounded by the P1 no-playability/no-connectivity claim until a clean local login/world flow exists.
