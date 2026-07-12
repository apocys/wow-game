# Asset Factory — Batch 1

Procedurally generated, fully original stylized low-poly assets for MorphDeck.
Built headless via Blender (`assets/blender/build_all.sh`), exported as GLB with
flat colors + slight emission accents. No copyrighted source material.

## Creatures

| Asset | Tris | Animations | Preview |
|---|---:|---|---|
| `purrli_v2` | 5,688 | MD_IDLE_LOOP, MD_WALK_LOOP | ![purrli_v2](../../dist/previews/purrli_v2.png) |
| `warden_bramblewick` | 2,284 | MD_IDLE_LOOP | ![warden_bramblewick](../../dist/previews/warden_bramblewick.png) |
| `wind_wisp` | 3,432 | MD_HOVER_LOOP | ![wind_wisp](../../dist/previews/wind_wisp.png) |

## Props

| Asset | Tris | Animations | Preview |
|---|---:|---|---|
| `tree_oak_stylized` | 776 | — | ![tree_oak_stylized](../../dist/previews/tree_oak_stylized.png) |
| `tree_pine_stylized` | 264 | — | ![tree_pine_stylized](../../dist/previews/tree_pine_stylized.png) |
| `rock_boulder_a` | 80 | — | ![rock_boulder_a](../../dist/previews/rock_boulder_a.png) |
| `rock_boulder_b` | 80 | — | ![rock_boulder_b](../../dist/previews/rock_boulder_b.png) |
| `mushroom_giant` | 1,906 | — | ![mushroom_giant](../../dist/previews/mushroom_giant.png) |
| `fence_wood` | 264 | — | ![fence_wood](../../dist/previews/fence_wood.png) |
| `lantern_post` | 576 | — | ![lantern_post](../../dist/previews/lantern_post.png) |
| `morph_shrine` | 840 | — | ![morph_shrine](../../dist/previews/morph_shrine.png) |

## Visual QA (2026-07-12)

All 11 previews reviewed — **11/11 PASS**. Recognizable, clean silhouettes,
no black textures, no missing geometry. Purrli v2 already includes the polish
pass (four legs, glow accents).

## Pipeline

- Generators: `assets/blender/gen_<asset>.py` (shared helpers in `common.py`)
- Build all: `bash assets/blender/build_all.sh` (env `BLENDER` overrides binary)
- Output: `dist/assets/<asset>.glb` + `<asset>.meta.json`, preview PNG in `dist/previews/`
- Catalogs: `dist/wowee/catalogs/batch1.creatures.wcrt.json`, `batch1.props.wcrt.json`
