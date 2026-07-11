# PHASE_4_ACORE_GENERATOR

Canonical mapping: **P6 — AzerothCore SQL/module generator**.

Status source: `PROGRESS.md` section `P6 — AzerothCore SQL/module generator`.

Phase map: `PHASE_MAP.md`.

## Implemented SQL generator

- Same source as P5: `content/creatures/purrli.yaml`.
- Generator: `scripts/morphdeck-wowee/generate_sql.py`.
- SQL output: `dist/sql/world/2026_07_11_00_morphdeck_purrli.sql`.
- Verification queries: `dist/sql/world/verify_morphdeck_purrli.sql`.

## Compatibility approach

The generated SQL is idempotent: it deletes MorphDeck-owned rows for `@ENTRY`/`@MODEL` before inserts.

For AzerothCore schema drift, the creature spawn insert chooses between `creature.id1` and legacy `creature.id` at import time using `information_schema.COLUMNS`, then prepares the matching insert statement.
