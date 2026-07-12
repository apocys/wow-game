# Purrli (clean GLB) → WoWee Engine — Model Pipeline Report

Date: 2026-07-12 · Machine: MacBook Pro (Apple Silicon) · Engine: WoWee native arm64 (MoltenVK)

## Verdict

| Check | Result |
|---|---|
| GLB → WOM conversion | **PASS** — `purrli_v2.wom`, validate-wom OK (3,965 verts / 5,688 tris / 33 batches) |
| Engine WOM decode + GPU load | **PASS** — runtime log proof below |
| Creature spawn wiring | **PASS** — Purrli in demozone `creatures.json` (both mirrors) |
| Mesh integrity (roundtrip render) | **PASS** — `purrli_wom_roundtrip_render.png` shows intact cat |
| In-engine GUI screenshot | **BLOCKED** — session screen locked; `screencapture`/ScreenCaptureKit/Peekaboo all return black |
| Animation | **NO** — exported GLB has no animation channels yet (static WOM3) |

## Runtime Log Proof (WOM-first creature route)

`wowee_editor --data <cleandata> --adt demozone 32 32` with `WOWEE_LOG_LEVEL=debug`:

```text
NPC spawns loaded: output/demozone/creatures.json (6 creatures)
WOM3 loaded: output/demozone/models/Creature/Clean/Purrli/purrli_v2 (3965 verts, 0 bones, 0 anims, 33 batches)
NPC M2 OK: Creature/Clean/Purrli/purrli_v2.m2 (3965v 17064i 33b)
Loaded M2 model: purrli_v2 (3965 vertices, 5688 triangles, 33 batches)
```

`EditorViewport::rebuildObjects` resolves the spawn's `model` game-path through
`WoweeModelLoader::tryLoadByGamePath` (extension stripped, zone-relative prefixes
`output/<map>/models/` and `custom_zones/<map>/models/` first), converts WOM→M2
in memory, and uploads to the M2 renderer. Validation:

```text
./wowee_editor --validate-wom custom_zones/demozone/models/Creature/Clean/Purrli/purrli_v2
  OK — 3965 vertices, 5688 triangles, 33 batches, 0 bones, 0 animations
```

## Pipelines (two independent GLB→WOM routes, both proven)

1. **Direct converter** — `tools/wowee/glb2wom.py`: pure-Python glTF 2.0 GLB parser
   emitting WOM3 bytes. Handles indexed triangles, node transforms, normals, UVs,
   per-material batches; converts glTF Y-up → WoWee Z-up. No engine build needed.
2. **Editor import route** — Blender headless GLB→OBJ, then
   `wowee_editor --import-obj` (rotate x90, center, ground) → `.wom`. Roundtrip
   WOM→GLB re-render verified mesh integrity: `docs/demo/purrli_wom_roundtrip_render.png`.

Installed model (both mirrors):
`build/bin/{custom_zones,output}/demozone/models/Creature/Clean/Purrli/purrli_v2.wom`

Spawn entry (both `creatures.json` mirrors): name **Purrli**, displayId 910001,
`model = Creature/Clean/Purrli/purrli_v2.m2`, position `(0, -120, 100)`, scale 1.0.
Spawn layout snapshot: `docs/demo/demozone_spawns.png`.

## Catalog Converters

- `tools/wowee/catalog_to_creatures.py` — our `creatures[]` catalog JSON → WoWee zone
  `creatures.json` spawn entries (`--model`, `--x/--y/--z`).
- `tools/wowee/creatures_to_wcrt_entries.py` — our `creatures[]` → WoWee native
  `entries[]` sidecar for `wowee_editor --import-wcrt-json` (already proven: Purrli
  WCRT imports/validates OK, entry 910001).

## Engine Change (WoWee, local commit `22a571e3`)

Deterministic scripted capture mode: `--capture-frames N --camera x y z yaw [pitch]`
plus a fixed-step clock during captures so the editor's 0.5 s object-rebuild debounce
fires in headless runs. Without this, scripted runs exited before NPC models loaded.

## Screenshot Status

`tmp/wowee-mac/screens/purrli-in-engine.png` was captured while the macOS session was
locked — every capture path (window-id `screencapture`, ScreenCaptureKit, Peekaboo)
returns black for the MoltenVK surface. Visual in-engine proof is deferred to an
unlocked interactive session; mesh correctness is instead evidenced by the WOM
roundtrip render and the engine's own load logs above.

## Constraints Honored

No Blizzard assets anywhere in the pipeline; WOM/WCRT are WoWee's open formats and
the model is our original clean Purrli asset.
