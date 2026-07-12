# Purrli GLB → WoWee WOM Pipeline

Date: 2026-07-12

## Verdict

**Pipeline/runtime load: PASS. Visual screenshot proof: BLOCKED by macOS capture returning black. Animation: NO.**

WoWee loaded the clean model through the zone-relative WOM-first creature route:

```text
WOM3 loaded: output/demozone/models/Creature/Clean/Purrli/purrli_v2 (3965 verts, 0 bones, 0 anims, 33 batches)
NPC M2 OK: Creature/Clean/Purrli/purrli_v2.m2 (3965v 17064i 33b)
Loaded M2 model: purrli_v2 (3965 vertices, 5688 triangles, 33 batches)
```

The originally specified `purrli_clean_sample.glb` is only an 8-vertex static sample despite the catalog claim. The completed Purrli v2 clean asset was therefore also converted for meaningful render proof; it contains 3,965 vertices / 5,688 triangles / 33 material primitives, but its exported GLB currently has no animation channels.

## Pipeline

- `tools/wowee/glb2wom.py`: glTF 2.0 GLB parser and WOM3 writer.
- Supports indexed triangles, node transforms, normals, UVs, multiple primitives/material batches.
- Converts glTF Y-up metres to WoWee Z-up units.
- Installed model: `output/demozone/models/Creature/Clean/Purrli/purrli_v2.wom` (mirrored under `custom_zones`).
- Spawn path: `Creature/Clean/Purrli/purrli_v2.m2`; WOM resolution strips extension and loads the zone model first.
- `tools/wowee/catalog_to_creatures.py`: converts our `creatures[]` catalog to WoWee zone `creatures.json` spawn entries.

## Verification

Native arm64 editor build passed. Automated fixed-step capture mode was added so the 0.5-second object rebuild debounce executes during scripted runs. Runtime logs prove WOM decode, WOM→M2 adaptation, GPU model load, and 6 creature spawns.

Screenshot target: `tmp/wowee-mac/screens/purrli-in-engine.png`. Both `screencapture` and ScreenCaptureKit/Peekaboo returned a black image for the MoltenVK window in this non-interactive subagent session; consequently this report does **not** overclaim visible render proof.

No Blizzard assets were used.
