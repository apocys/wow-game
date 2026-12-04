#!/bin/bash
# MorphDeck asset library — batch 1 build runner
# Usage: bash assets/blender/build_all.sh [name ...]  (no args = all)
set -uo pipefail
BLENDER="${BLENDER:-/opt/homebrew/bin/blender}"
DIR="$(cd "$(dirname "$0")" && pwd)"
ALL=(purrli_v2 warden_bramblewick wind_wisp tree_oak_stylized tree_pine_stylized rock_boulder_a rock_boulder_b mushroom_giant fence_wood lantern_post morph_shrine faylix bunbelle hootor terrapin aqualotl dewfawn pandyre oteri lilypad lumoth pengi)
TARGETS=("${@:-${ALL[@]}}")
FAIL=0
for name in "${TARGETS[@]}"; do
  echo "=== build $name ==="
  if ! "$BLENDER" -b --python "$DIR/gen_$name.py" 2>&1 | grep -E '^\{"asset"'; then
    echo "!!! FAILED: $name"; FAIL=1
  fi
done
exit $FAIL
