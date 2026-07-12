# P3 — Demozone World Population Report (2026-07-12)

## Verdict: POPULATED & LOG-VERIFIED ✅

Demozone (mapId 9000, tile 32,32) transformed from 10 placeholder objects into a
dressed forest-glade zone using the batch1 asset library — all original content.

## Models installed (11/11 load in-engine, zero errors)
| Model | Type | Verts | Placement |
|---|---|---|---|
| morph_shrine | Prop | 1233 | centerpiece glade (scale 1.8) |
| lantern_post | Prop | 622 | 7× flanking the north path |
| fence_wood | Prop | 256 | 6× fence line west of path |
| tree_oak_stylized | Prop | 2035 | 13× in organic clusters |
| tree_pine_stylized | Prop | 407 | 13× in organic clusters |
| rock_boulder_a/b | Prop | 240 | 11× in 4 groupings |
| mushroom_giant | Prop | 1408 | 6× accents near trees |
| purrli_v2 | Creature | 3965 | spawn at glade (0,-120) |
| warden_bramblewick | Creature | 2978 | quest NPC near shrine (5,-140) |
| wind_wisp | Creature | 2680 | 3× ambient wanderers |

## Layout
- 57 object placements, 10 creature spawns
- Path from shrine glade heading north, lanterns alternating sides, fence line west
- 5 tree clusters (oak/pine mix, scale 0.85–1.5, random rotation — no grids)
- Overlap QA: min pairwise distance 2.71 (auto-nudged 2 collisions)
- Legacy `World/Generic/*.wmo` placeholders removed (were unresolvable)

## Log evidence (capture run, exit 0)
```
Objects loaded: output/demozone/objects.json (57 objects)
NPC spawns loaded: output/demozone/creatures.json (10 creatures)
WOM1 loaded: .../Prop/morph_shrine (1233 verts...)   [+10 more, 11/11]
```

## Pipeline note
Editor loads from `output/demozone/` (shadows `custom_zones/demozone/`); both dirs
synced. Zone data archived here: `dist/wowee/demozone/{objects,creatures}.json`.

## Runtime WOT bake (follow-up, same day)
**Key finding:** the game runtime (`src/rendering/terrain_manager.cpp`) renders
placements only from the `.wot` (`doodadNames[]`/`doodads[]`) — `objects.json`
is editor-side. The original commit left `demozone_32_32.wot` empty, so the
client would show a bare zone. Fixed by `tools/wowee/populate_demozone.py`:

- Bakes all 57 objects.json placements into both WOT mirrors
  (transform mirrors editor `ObjectPlacer::syncToTerrain`: ADT coords,
  rot `(-ry, rz-180, -rx)` deg, scale ×1024)
- Drops the 10 unresolvable `World/Generic/*.wmo` legacy entries from the WOT
- Collision rebuilt: `--regen-collision` → 32,768 tris, both mirrors
- Verified: capture run imports **57 doodads + 0 WMOs from ADT**, 11/11 WOM
  loads, **62 M2 instances / 11 models**, exit 0
- Spawn-map frame: `docs/demo/demozone_spawns_p3.png` (10 creatures red,
  57 objects green/blue — organic clusters, no grids)
- Baked WOT archived: `dist/wowee/demozone/demozone_32_32.wot`
- WoWee commit: `1c3feb9e` (zone tracked under `custom_zones/demozone/`)

## Remaining for P3 polish
- WOL lighting pass (day/night mood) — knob exists (`--gen-light`)
- Visual frame QA (GUI screenshot blocked by locked session; spawn-map +
  log proof used instead)
- Terrain texture (Elwynn BLP ref missing — needs original tileset swap)
