# C17 — Stormbreak arena quality slice: real terrain, five landmarks, live captures

The map-44 void is gone. One generated height field now feeds **both** engines — the WoWee
client renders it as a custom zone and the AzerothCore server reads it as a v9 `.map` grid —
so the client ground and the server ground agree by construction (verified live to 3 cm,
see "Server ground truth" below). Five repository-owned landmarks stand on it, the match
content is distributed across them, rivals path on a real navmesh, and the storm boundary
is finally *visible*.

## What was built

| Piece | Where | How |
|---|---|---|
| Height field + landmarks + doodads | `tools/wowee/build_stormbreak_arena.py` | one analytic function (base 100, Rootspire mound, Dewfall bowls, Outer Drift rim, seamless hash noise) |
| Client zone (WOT/WHM/WOC) | `WoWee/custom_zones/Monastery/` (client commit `b6dbfe50`) | generated + `wowee_editor --build-woc`; map 44's `Map.dbc` InternalName is `Monastery`, so the zone loads with no client DBC change |
| Server terrain | `maps/0443232.map` (archived in `dist/wowee/stormbreak-arena/server/`) | v9 float format written from the same height function (v9 outer verts, v8 = exact cell-centre heights) |
| Server navmesh | `mmaps/044.mmap`, `mmaps/0443232.mmtile` (same archive) | host-built `mmaps_generator 44` (TOOLS_BUILD=maps-only) over the generated map |
| Client terrain-override fix | `WoWee/src/core/world_loader.cpp` | stock `Monastery.wdt` is WMO-only, which disabled terrain streaming — a shipped `custom_zones/<mapName>/zone.json` now overrides it (this was the C17 void-fall root cause) |
| Module distribution | `modules/mod-morphdeck/src/stormbreak/stormbreak_phase_a.cpp` | anchor → grid-(32,32) centre `(-266.667, -266.667, 101)`; `ArenaGroundZ` snaps every summon to the real floor; rivals spawn on a separated pentagon (r 24) facing centre; one cache per landmark; PvE ring rotated 15° off the landmark azimuths |
| Visible storm boundary | `data/sql/updates/pending_db_world/2026_07_14_00_stormbreak_phase_a.sql` | boundary display 11686 was the **invisible-trigger model** (empty texture) — the ring never rendered in any prior phase; now display 5187 (air-elemental vortex) at scale 1.75 |
| Capture movement | `WoWee` `--auto-move` flag | engages the camera controller's autorun state (same input path as the keyboard) so a scripted live run really walks |

Landmarks (server coords; azimuth/radius from the anchor; `dist/wowee/stormbreak-arena/arena_layout.json`):
**Zephyr Ring** (90°, r20) lantern-post circle · **Rootspire Rise** (162°, r20) shrine-crowned mound (+5.2)
· **Dewfall Pools** (234°, r20) twin water bowls (−2.5, water 99.3) · **Ember Orchard** (306°, r20)
staggered oak grove with giant mushrooms · **Outer Drift** (ring 34–44) boulder/fence debris rim on a
raised dirt band, outside the storm. All props are the demozone WOM originals (Phase 1 GLB→WOM
pipeline); prop textures resolve from the tracked demozone palettes (paths embedded in the WOMs);
terrain textures are the same stock tileset references demozone already uses. No new assets, no
third-party content.

## Evidence

Live socket-driven run (real auth → `Morphhero` → `.stormbreak enter`/`replay`, no feed, no parity
harness; commands in the run logs):

```
cd WoWee/build/bin
WOWEE_CHAT_LOG=1 WOWEE_CHAT_LOG_PATH=<...>.log ./wowee \
  --auto-login 127.0.0.1 3724 WOWEEPROBE STORM123 --auto-character Morphhero \
  --auto-chat-seq "500=.revive;1500=.cheat god on;3000=.stormbreak enter;45000=.stormbreak replay;69500=.gps;72000=.stormbreak leave" \
  --auto-shot "...png" --auto-move "54000=4500;61000=3500" --auto-exit-ms 76000
```

| Artifact | Shows |
|---|---|
| `phase5-c17-live-spawn.png` | player STANDING at the anchor (no `.gm fly`), countdown overhead, Rootspire Rise + Zephyr Ring in depth, minimap −266.7,−266.7 |
| `phase5-c17-live-converge.png` | FIGHT: rival **Brin** chasing in from the pentagon spawn, two bot ROOT casts in chat, motes up, `Storm holding` HUD |
| `phase5-c17-live-midmove.png` / `-postmove.png` | real walking: minimap −266.7,−266.7 → −257.2,−274.7 (~12 yd) via `--auto-move`, player upright on terrain throughout |
| `phase5-c17-live-boundary-close.png` | **AC-14 capture box in one frame**: player + Storm Marauder (creature) + native HUD (`Storm closing`) + visible vortex boundary ring + landmark depth |
| `phase5-c17-live-storm-closing.png` | same, 2 s later — boundary pillars animating at the shrunk radius (SHRINK\|radius=20 in-frame) |
| `phase5-c17-live-scenic-fight.png`, `-scenic-dewfall.png` (wide), `-scenic-ember.png`, `-scenic-shrunk.png` | wide live views: Rootspire + Zephyr + boundary arc; `.go xyz` teleports landed at server ground height |
| `phase5-c17-offline-dewfall-pools.png`, `-offline-ember-orchard.png` | **offline** close-ups of the two landmarks the fixed live camera never faced — real Vulkan framebuffers of the same zone data via the pre-existing `--parity-capture --spawn` harness, clearly not live-socket |
| `phase5-c17-live-chat-received.log` | server-stamped chat: full match records + `.gps` output |
| `phase5-c17-live-run.log`, `-scenic-run.log` | client logs: `Custom zone terrain overrides WMO-only WDT for map 'Monastery'`, `Loaded custom zone terrain: custom_zones/Monastery/Monastery_32_32`, auto-move START/STOP, screenshot writes |
| `phase5-c17-server-probe.log` | headless probe: full lifecycle at the new anchor; **two** rivals casting (slots 2 and 3) — the void era capped this at one |
| `phase5-c17-ctest.log` | wow-game gates: `unit_tests --gtest_filter=Stormbreak*` **62/62**, codestyle-cpp clean, `git diff --check` clean |
| `phase5-c17-client-ctest.log` | client gates: ctest **32/32** (HUD contract suite intact) |
| `phase5-c17-worldserver-build.log` | `docker compose build ac-worldserver` from the C17 tree, exit 0 |
| `phase5-c17-verify-outputs.log` | demo/Purrli artifact regression green (exit 0) |

### Server ground truth (the live `.gps` line)

```
Map: 44 (<unused> Monastery) ... X: -274.95 Y: -256.82 Z: 101.14
GroundZ: 100.39623 FloorZ: 100.39623 Have height data (Map: 1 VMap: 1 MMap: 1)
```

`Map: 1` = the generated grid file loaded; `MMap: 1` = the navmesh loaded. The analytic height
function evaluates to **100.368** at that exact point — 3 cm from the server's triangle-interpolated
100.396. Client and server stand on the same ground.

### Defects found by running (each fixed and re-verified)

1. **Void fall, live client only** — first live run died `You fell!` + DEFEAT: stock `Monastery.wdt`
   is WMO-only, so the client disabled terrain streaming and never loaded the WOT tile. Fixed with
   the custom-zone WDT override (client `world_loader.cpp`). The offline parity render could never
   have caught this — it bypasses the WDT path.
2. **Server saw no terrain despite a valid file** — `.gps` reported `GroundZ: -100000 (Map: 0)`.
   The installed files were `root:root 600` inside the volume; worldserver runs as uid 1000
   (`acore`) and the open failed silently (debug-level log). Fixed with `chmod 644` + restart;
   re-verified `Map: 1 / MMap: 1`.
3. **Prop scale** — first render placed 10–20 yd boulders/lanterns (demozone props are cyclopean
   at scale 1.0). Rescaled from measured WOM bounds (`tools/wowee/wom_bounds.py`).

## Honest limitations

- **Pool water is subtle**: the WOT water plane renders as a faint translucent sheet; Dewfall reads
  primarily as boulder-ringed hollows. The server `.map` carries **no liquid block** — no swim
  state; pools are cosmetic, wading-depth. Documented, not hidden.
- The Dewfall/Ember close-ups are offline framebuffers (live camera yaw is not scriptable);
  both landmarks do appear in live frames (`-scenic-dewfall.png` wide, `converge`/`yaw0` edges).
- `codestyle-sql.py` is not runnable on this host (it starts with `git fetch origin master`;
  the remote is not fetchable from this sandbox). The C17 SQL delta is a comment + display-id/scale
  value swap in an existing conforming pending file (delete-before-insert retained).
- The stock data package shipped mmap tiles for map-44 *neighbor* grids (0443131/0443132/0443231,
  Dec 2025) built by the stock generator; installing the regenerated `044.mmap` header may orphan
  them. Harmless — all arena content is confined to grid (32,32) — but noted.
- Map 44 has no AreaTable wiring (`Zone: 0 Area: 0` in `.gps`); the generated map uses
  `MAP_AREA_NO_AREA`/0. Cosmetic for this slice.
- Outside-danger was not re-captured live this cycle (the scripted walk stayed inside the shrunk
  ring); the four HUD storm states remain covered by C15's rendered proofs and C16's live
  holding→closing transition.
- Purrli's live spawn/kill/grant loop was not re-run; `verify_outputs.py` is green and the demo
  world (Elwynn) was entered live at the start of every capture run.
- Pre-existing uncommitted work found in the tree and left untouched/unstaged: the faction-1968
  rewrite of `2026_07_15_00_stormbreak_phase_c_pve.sql`, the `.omx/` gitignore line, the client's
  starter-clothing/action-bar/expansion/probe edits, and the two palette tools.

## SHAs

- wow-game: C17 commit on `apomac/stormbreak-arena` (see `git log`), parent `f63e257`.
- WoWee client: `b6dbfe50d2097ac42b25ff2e1c6ecb8f7a452179` (parent `3703817d`).
