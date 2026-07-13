# MorphDeck WoWee — Canonical Phase Map

This file resolves the canonical phase numbering. `PROGRESS.md` is authoritative for phase status; the phase files below are support docs and must not redefine phase order.

| Canonical Phase | Name | Status Source | Supporting File(s) |
|---|---|---|---|
| P0 | Mission setup / source-of-truth files | `PROGRESS.md#p0--mission-setup--source-of-truth-files` | `SENTINEL_REVIEWS.md`, `EVIDENCE_LEDGER.md`, `evidence/P0/` |
| P1 | WoWee feasibility spike | `PROGRESS.md#p1--wowee-feasibility-spike` | `PHASE_0_WOWEE_SPIKE.md`, `evidence/P1/` |
| P2 | Tooling audit / no-reinvent check | `PROGRESS.md#p2--tooling-audit--no-reinvent-check` | `TOOLING_AUDIT.md` |
| P3 | Asset manifest + Blender cleanup pipeline | `PROGRESS.md#p3--asset-manifest--blender-cleanup-pipeline` | `PHASE_1_ASSET_PIPELINE.md` |
| P4 | Animation pipeline | `PROGRESS.md#p4--animation-pipeline` | `PHASE_2_ANIMATION_PIPELINE.md` |
| P5 | WoWee catalog bridge | `PROGRESS.md#p5--wowee-catalog-bridge` | `PHASE_3_CATALOG_BRIDGE.md` |
| P6 | AzerothCore SQL/module generator | `PROGRESS.md#p6--azerothcore-sqlmodule-generator` | `PHASE_4_ACORE_GENERATOR.md` |
| P7 | End-to-end local proof | `PROGRESS.md#p7--end-to-end-local-proof` | `PHASE_5_E2E_LOCAL_TEST.md` |
| P8 | Runtime readiness / live DB verification / presentation | `PROGRESS.md#p8--runtime-readiness-live-db-verification-and-presentation` | `PRESENTATION.md`, `evidence/P8/` |
| P9 | Laptop acceptance preparation / canonical Purrli unification | `PROGRESS.md#p9--laptop-acceptance-preparation-and-canonical-purrli-unification` | `LAPTOP_TEST_GUIDE.md`, `scripts/morphdeck-wowee/test-server-*.sh` |

## Naming note
The existing support files named `PHASE_0_*` through `PHASE_5_*` are legacy support-document names from the first scaffold. They do **not** define canonical phase numbers. Canonical phase numbers are P0–P8 in `PROGRESS.md` and in this map.
