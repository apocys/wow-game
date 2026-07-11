# PHASE_3_CATALOG_BRIDGE

Canonical mapping: **P5 — WoWee catalog bridge**.

Status source: `PROGRESS.md` section `P5 — WoWee catalog bridge`.

Phase map: `PHASE_MAP.md`.

## Content source

- Minimal creature content: `content/creatures/purrli.yaml`.
- Generator: `scripts/morphdeck-wowee/generate_catalog.py`.
- Output: `dist/wowee/catalogs/purrli.wcrt.json`.

## Generated data layout

```text
content/creatures/purrli.yaml          # source of truth
assets/morphdeck-wowee/manifest/       # clean asset manifest/schema
dist/assets/                           # generated GLB
dist/previews/                         # thumbnails/animation previews
dist/wowee/catalogs/                   # WoWee-compatible catalog candidates
dist/sql/world/                        # AzerothCore SQL candidates
```

## Claim boundary

The generated catalog is a WoWee-compatible/open-format **candidate** only and explicitly carries `no_playability_claim: true`. P5 preserves the P1 boundary: no local AzerothCore login/world or WoWee playability claim is made from this catalog.
