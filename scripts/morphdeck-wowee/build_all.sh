#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"
python3 scripts/morphdeck-wowee/build_assets.py
python3 scripts/morphdeck-wowee/validate_gltf.py dist/assets/purrli_clean_sample.glb | tee docs/morphdeck-wowee/evidence/P3/gltf-validation.json
python3 scripts/morphdeck-wowee/build_animations.py
python3 scripts/morphdeck-wowee/generate_catalog.py
python3 scripts/morphdeck-wowee/generate_sql.py
python3 scripts/morphdeck-wowee/verify_outputs.py
