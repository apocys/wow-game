# PHASE_1_ASSET_PIPELINE

Canonical mapping: **P3 — Asset manifest + Blender cleanup pipeline**.

Status source: `PROGRESS.md` section `P3 — Asset manifest + Blender cleanup pipeline`.

Phase map: `PHASE_MAP.md`.

## Implemented P3 artifacts

- Manifest schema: `assets/morphdeck-wowee/manifest/schema.json`.
- Manifest sample entry: `assets/morphdeck-wowee/manifest/assets.json` → `purrli_clean_sample`.
- Clean/original Blender source: `assets/morphdeck-wowee/src/purrli_clean_sample.blend.py`.
- Deterministic build script: `scripts/morphdeck-wowee/build_assets.py`.
- glTF/GLB validator: `scripts/morphdeck-wowee/validate_gltf.py`.
- Preview artifact: `dist/previews/purrli_clean_sample.svg`.
- Built GLB artifact: `dist/assets/purrli_clean_sample.glb`.
- One-command build: `make build-assets` or `scripts/morphdeck-wowee/build_all.sh`.

## Blender route and clean-asset boundary

The source asset is an original Blender Python scene authored in this repository. No Blizzard game assets, MPQ/CASC extracts, screenshots, or proprietary references are read.

The host does not currently have `blender` installed. P3 therefore records a discriminating tool check in `evidence/P3-2026-07-11-tool-discrimination.log` and uses a deterministic in-repo fallback GLB writer so the clean checkout still produces a valid sample GLB and previews. If Blender is installed later, `build_assets.py` attempts the Blender script first before writing the deterministic fallback output.
