#!/usr/bin/env python3
"""Generate the Stormbreak Arena (C17): client WOT/WHM zone + server .map from ONE height field.

Map 44 ("Monastery" in Map.dbc — an unused instance map) hosts the arena. The WoWee client
resolves connected-mode terrain as custom_zones/<Map.dbc InternalName>/<name>_X_Y.wot before
falling back to ADT (terrain_manager.cpp prepareTile), so a zone directory named "Monastery"
renders on map 44 with zero client-code changes. The server reads maps/0443232.map
(GridTerrainData.cpp, format v9) for GetHeight — the same analytic height function feeds both
outputs, so client ground and server ground agree by construction.

Coordinate contract (verified against both engines):
  * Server world: x = north, y = west. Grid (32,32) = file 0443232.map spans x,y in [-533.33, 0].
    v9[ix*129+jy] is the height at (x=-ix*u, y=-jy*u), u = 533.33333/128 (GridTerrainData.cpp:242).
    v8[ix*128+jy] is the height at the cell CENTRE (the reader's h5=2*v8 compensates itself).
  * Client WHM chunk ci = cy*16+cx, vertex i = row*17+col (cols 9..16 are +0.5 inner verts);
    world x = -(cy*8+row)*u, y = -(cx*8+col)*u, z = chunkBase + heights[i]
    (terrain_mesh.cpp:196-227, tile 32,32). Inner verts land exactly on server v8 centres.
  * Doodad WOT placement mirrors tools/wowee/populate_demozone.py / object_placer syncToTerrain:
    pos = [ZEROPOINT - y, z, ZEROPOINT - x], rot = [0, yaw_deg - 180, 0], scale = round(s*1024).

Landmarks (all content is repository-owned: WOM props + palette textures are the demozone
originals from the Phase 1 GLB->WOM pipeline; terrain textures are the same stock tileset
references demozone already uses):
  Zephyr Ring     — lantern-post ring on a cobble plaza          (azimuth  90, r 20)
  Rootspire Rise  — raised mound crowned by the great shrine     (azimuth 162, r 20)
  Dewfall Pools   — twin water-filled hollows ringed by boulders (azimuth 234, r 20)
  Ember Orchard   — staggered oak grove with giant mushrooms     (azimuth 306, r 20)
  Outer Drift     — boulder/fence debris rim outside the storm   (ring r 34-44)

Usage:
  python3 tools/wowee/build_stormbreak_arena.py             # generate into dist/wowee/stormbreak-arena/
  python3 tools/wowee/build_stormbreak_arena.py --deploy    # + copy zone into the client repo dirs
"""
import json
import math
import pathlib
import shutil
import struct
import sys

HERE = pathlib.Path(__file__).resolve().parents[2]
OUT = HERE / "dist/wowee/stormbreak-arena"
CLIENT = pathlib.Path("/Users/apocys/.openclaw/workspace/tmp/wowee-mac/WoWee")

TILE = 533.33333
UNIT = TILE / 128.0            # 4.1666666 yd between outer verts
ZP = 32.0 * TILE               # ADT zero-point used by WOT doodad placements
BASE = 100.0                   # arena base ground height
TILE_X, TILE_Y = 32, 32        # both grids named _32_32 -> server file 0443232.map

# Anchor: centre of tile/grid (32,32) — the module's ArenaX/ArenaY must match.
AX = AY = -266.66666

LAND_R = 20.0
AZ_ZEPHYR, AZ_ROOTSPIRE, AZ_DEWFALL, AZ_EMBER, AZ_DRIFTGAP = 90.0, 162.0, 234.0, 306.0, 18.0


def polar(az_deg, r, cx=AX, cy=AY):
    a = math.radians(az_deg)
    return (cx + r * math.cos(a), cy + r * math.sin(a))


P_ZEPHYR = polar(AZ_ZEPHYR, LAND_R)
P_ROOTSPIRE = polar(AZ_ROOTSPIRE, LAND_R)
P_DEWFALL = polar(AZ_DEWFALL, LAND_R)
P_EMBER = polar(AZ_EMBER, LAND_R)
P_DRIFT_CACHE = polar(AZ_DRIFTGAP, 27.0)

# Dewfall twin bowls sit along the tangent through P_DEWFALL. They deliberately merge
# into one twin-lobed pool (~14x8 yd); the cache goes on the shore, not the midpoint.
_t = (-math.sin(math.radians(AZ_DEWFALL)), math.cos(math.radians(AZ_DEWFALL)))
BOWL_A = (P_DEWFALL[0] + 4.0 * _t[0], P_DEWFALL[1] + 4.0 * _t[1])
BOWL_B = (P_DEWFALL[0] - 4.0 * _t[0], P_DEWFALL[1] - 4.0 * _t[1])
WATER_LEVEL = 99.3


def _hash01(ix, iy):
    h = (ix * 374761393 + iy * 668265263) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    h ^= h >> 16
    return (h & 0xFFFF) / 65535.0


def rolling(x, y):
    """Smooth deterministic value noise, ±0.35, on an 8.33-yd lattice."""
    fx, fy = x / 8.33333, y / 8.33333
    ix, iy = math.floor(fx), math.floor(fy)
    tx, ty = fx - ix, fy - iy
    sx, sy = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
    v = (_hash01(ix, iy) * (1 - sx) * (1 - sy) + _hash01(ix + 1, iy) * sx * (1 - sy)
         + _hash01(ix, iy + 1) * (1 - sx) * sy + _hash01(ix + 1, iy + 1) * sx * sy)
    return (v - 0.5) * 0.7


def gauss(x, y, cx, cy, amp, sigma):
    d2 = (x - cx) ** 2 + (y - cy) ** 2
    return amp * math.exp(-d2 / (2.0 * sigma * sigma))


def height(x, y):
    h = BASE + rolling(x, y)
    h += gauss(x, y, *P_ROOTSPIRE, 5.2, 5.5)                       # Rootspire Rise mound
    h += gauss(x, y, *BOWL_A, -2.5, 3.2) + gauss(x, y, *BOWL_B, -2.5, 3.2)  # Dewfall bowls
    r = math.hypot(x - AX, y - AY)
    h += 1.4 * math.exp(-((r - 38.0) ** 2) / (2.0 * 5.0 * 5.0))    # Outer Drift rim
    return h


def world_from_grid(ix, jy):
    return (-ix * UNIT, -jy * UNIT)


# ---------------------------------------------------------------- doodads
def build_doodads():
    names = []
    name_idx = {}
    placements = []
    uid = [2000]

    def put(path, x, y, yaw_deg=0.0, scale=1.0, sink=0.10):
        if path not in name_idx:
            name_idx[path] = len(names)
            names.append(path)
        z = height(x, y) - sink
        placements.append({
            "nameId": name_idx[path], "uniqueId": uid[0],
            "pos": [ZP - y, z, ZP - x],
            "rot": [-0.0, yaw_deg - 180.0, -0.0],
            "scale": int(round(scale * 1024)), "flags": 0,
        })
        uid[0] += 1

    LANTERN = "Prop/lantern_post.m2"
    SHRINE = "Prop/morph_shrine.m2"
    OAK = "Prop/tree_oak_stylized.m2"
    PINE = "Prop/tree_pine_stylized.m2"
    SHROOM = "Prop/mushroom_giant.m2"
    ROCK_A = "Prop/rock_boulder_a.m2"
    ROCK_B = "Prop/rock_boulder_b.m2"
    FENCE = "Prop/fence_wood.m2"

    # Scales are calibrated against measured WOM bounds (tools/wowee/wom_bounds.py):
    # lantern 11.9, shrine 21.3, oak 14.8, pine 17.5, mushroom 12.0, rocks ~11-13,
    # fence 18.4 long — all in yards at scale 1.0, i.e. the demozone props are huge.

    # Zephyr Ring — eight ~5 yd lantern posts in a tight circle, low rocks at the diagonals.
    for k in range(8):
        a = k * 45.0
        x, y = polar(a, 5.5, *P_ZEPHYR)
        put(LANTERN, x, y, yaw_deg=a + 180.0, scale=0.42)
    for k in range(4):
        x, y = polar(k * 90.0 + 45.0, 8.5, *P_ZEPHYR)
        put(ROCK_A, x, y, yaw_deg=k * 90.0, scale=0.14)

    # Rootspire Rise — a ~10 yd shrine spire on the mound crown, pines and rocks on the slope.
    put(SHRINE, *P_ROOTSPIRE, yaw_deg=AZ_ROOTSPIRE + 180.0, scale=0.48, sink=0.25)
    for k in range(4):
        a = 20.0 + k * 90.0
        x, y = polar(a, 7.5, *P_ROOTSPIRE)
        put(PINE, x, y, yaw_deg=a, scale=0.45 + 0.04 * (k % 3))
    for k in range(2):
        x, y = polar(140.0 + k * 160.0, 5.5, *P_ROOTSPIRE)
        put(ROCK_B, x, y, yaw_deg=k * 70.0, scale=0.18)

    # Dewfall Pools — low boulders ringing the twin bowls, two pines on the north lip.
    for k in range(6):
        a = k * 60.0 + 30.0
        x, y = polar(a, 6.8, *P_DEWFALL)
        put(ROCK_B, x, y, yaw_deg=a * 1.7, scale=0.13 + 0.03 * (k % 4))
    for k in range(2):
        x, y = polar(60.0 + k * 60.0, 9.5, *P_DEWFALL)
        put(PINE, x, y, yaw_deg=k * 120.0, scale=0.40)

    # Ember Orchard — two staggered rows of ~8 yd oaks with knee-high mushrooms between.
    row_dir = (math.cos(math.radians(AZ_EMBER + 90)), math.sin(math.radians(AZ_EMBER + 90)))
    col_dir = (math.cos(math.radians(AZ_EMBER)), math.sin(math.radians(AZ_EMBER)))
    for r in range(2):
        for c in range(4):
            off_r = (c - 1.5) * 5.5 + (2.75 if r else 0.0)
            off_c = (r - 0.5) * 6.0
            x = P_EMBER[0] + row_dir[0] * off_r + col_dir[0] * off_c
            y = P_EMBER[1] + row_dir[1] * off_r + col_dir[1] * off_c
            put(OAK, x, y, yaw_deg=(r * 4 + c) * 47.0, scale=0.52 + 0.04 * ((r * 4 + c) % 4))
    for k in range(3):
        x = P_EMBER[0] + row_dir[0] * ((k - 1) * 4.5)
        y = P_EMBER[1] + row_dir[1] * ((k - 1) * 4.5)
        put(SHROOM, x, y, yaw_deg=k * 111.0, scale=0.22)

    # Outer Drift — debris rim outside the storm: 2-6 yd boulders and broken fence runs.
    for k in range(18):
        a = k * 20.0 + 7.0 * _hash01(k, 3)
        r = 34.0 + 10.0 * _hash01(k, 5)
        x, y = polar(a, r)
        put(ROCK_A if k % 2 == 0 else ROCK_B, x, y, yaw_deg=a * 2.3,
            scale=0.22 + 0.30 * _hash01(k, 7))
    for k in range(6):
        a = k * 60.0 + 25.0
        x, y = polar(a, 36.0)
        put(FENCE, x, y, yaw_deg=a + 90.0, scale=0.30)

    # Sparse knee-high mid-field rocks for depth between the cache ring and the landmarks.
    for k in range(4):
        a = 45.0 + k * 90.0
        x, y = polar(a, 13.0)
        put(ROCK_A, x, y, yaw_deg=a * 3.1, scale=0.10)

    return names, placements


# ---------------------------------------------------------------- client zone
def write_whm(path):
    with open(path, "wb") as f:
        f.write(struct.pack("<III", 0x314D4857, 256, 145))
        for ci in range(256):
            cy, cx = ci // 16, ci % 16
            heights = []
            for i in range(145):
                row, col = i // 17, i % 17
                if col <= 8:
                    ix, jy = cy * 8 + row, cx * 8 + col
                    x, y = world_from_grid(ix, jy)
                else:
                    x = -(cy * 8 + row + 0.5) * UNIT
                    y = -(cx * 8 + (col - 9) + 0.5) * UNIT
                heights.append(height(x, y) - BASE)
            f.write(struct.pack("<f", BASE))
            f.write(struct.pack("<145f", *heights))
            f.write(struct.pack("<I", 0))


def chunk_center(ci):
    cy, cx = ci // 16, ci % 16
    return (-(cy * 8 + 4) * UNIT, -(cx * 8 + 4) * UNIT)


def chunk_rect_dist(ci, px, py):
    """Distance from point to the chunk's world rect (0 when the point is inside it)."""
    cy, cx = ci // 16, ci % 16
    x_hi, x_lo = -(cy * 8) * UNIT, -((cy + 1) * 8) * UNIT
    y_hi, y_lo = -(cx * 8) * UNIT, -((cx + 1) * 8) * UNIT
    dx = max(x_lo - px, 0.0, px - x_hi)
    dy = max(y_lo - py, 0.0, py - y_hi)
    return math.hypot(dx, dy)


def write_wot(path, doodad_names, doodads):
    chunk_layers = []
    water = []
    for ci in range(256):
        x, y = chunk_center(ci)
        # Landmark identity is carried by props and terrain shape, not ground texture:
        # a 33-yd chunk is far coarser than the 20-yd landmark ring, so per-landmark
        # texture patches bleed into the spawn area. Only the far Outer Drift band
        # (34..50 yd from the anchor, outside the storm) goes to dirt.
        tex = 1 if 34.0 < math.hypot(x - AX, y - AY) < 50.0 else 0
        chunk_layers.append({"hasAlpha": False, "holes": 0, "layers": [tex]})

        # Water plane on any chunk whose rect comes near the Dewfall bowls; it stays
        # hidden wherever the terrain is above WATER_LEVEL, so only the bowls fill.
        near_bowl = min(math.hypot(x - BOWL_A[0], y - BOWL_A[1]),
                        math.hypot(x - BOWL_B[0], y - BOWL_B[1])) < 20.0
        water.append({"chunk": ci, "type": 0, "height": WATER_LEVEL} if near_bowl else None)

    doc = {
        "chunkGrid": [16, 16],
        "chunkLayers": chunk_layers,
        "chunkSize": 33.33332824707031,
        "doodadNames": doodad_names,
        "doodads": doodads,
        "editor": "build_stormbreak_arena.py",
        "format": "wot-1.0",
        "heightmapFile": "Monastery_32_32.whm",
        "textures": [
            "Tileset\\Elwynn\\ElwynnGrassBase.blp",
            "Tileset\\Elwynn\\ElwynnDirtBase.blp",
            "Tileset\\Elwynn\\ElwynnCobblestoneBase.blp",
            "Tileset\\Elwynn\\ElwynnGrassHighlight.blp",
        ],
        "tileSize": 533.3333129882812,
        "tileX": TILE_X,
        "tileY": TILE_Y,
        "vertsPerChunk": 145,
        "water": water,
        "wmoNames": [],
        "wmos": [],
    }
    path.write_text(json.dumps(doc, indent=1, sort_keys=True) + "\n")


def write_zone_json(path):
    path.write_text(json.dumps({
        "baseHeight": BASE,
        "biome": "",
        "description": "Stormbreak Arena quality slice (C17): five landmarks on real terrain.",
        "displayName": "Stormbreak Arena",
        "editorVersion": "1.0.0",
        "exportTime": "2026-07-16T00:00:00",
        "files": {},
        "flags": {"allowFlying": False, "isIndoor": False, "isSanctuary": False, "pvpEnabled": True},
        "hasCreatures": False,
        "mapId": 44,
        "mapName": "Monastery",
        "tiles": [[TILE_X, TILE_Y]],
    }, indent=2, sort_keys=True) + "\n")


# ---------------------------------------------------------------- server map
def write_server_map(path):
    v9 = []
    for ix in range(129):
        for jy in range(129):
            v9.append(height(*world_from_grid(ix, jy)))
    v8 = []
    for ix in range(128):
        for jy in range(128):
            v8.append(height(-(ix + 0.5) * UNIT, -(jy + 0.5) * UNIT))
    lo = min(min(v9), min(v8))
    hi = max(max(v9), max(v8))

    area = struct.pack("<4sHH", b"AREA", 0x0001, 0)                       # MAP_AREA_NO_AREA
    hdr = struct.pack("<4sIff", b"MHGT", 0, lo, hi)                       # float v9+v8
    height_blob = hdr + struct.pack("<%df" % len(v9), *v9) + struct.pack("<%df" % len(v8), *v8)
    file_header = struct.pack("<4sIIIIIIIIII", b"MAPS", 9, 12340,
                              44, len(area), 44 + len(area), len(height_blob), 0, 0, 0, 0)
    path.write_bytes(file_header + area + height_blob)
    return lo, hi


# ---------------------------------------------------------------- deploy
ZONE_ASSET_MODELS = [
    "models/Prop/lantern_post.wom", "models/Prop/morph_shrine.wom",
    "models/Prop/tree_oak_stylized.wom", "models/Prop/tree_pine_stylized.wom",
    "models/Prop/mushroom_giant.wom", "models/Prop/rock_boulder_a.wom",
    "models/Prop/rock_boulder_b.wom", "models/Prop/fence_wood.wom",
]


def deploy(zone_dir):
    # Prop WOMs are copied per-zone (the runtime resolves doodadNames against
    # custom_zones/<mapName>/models/). Their textures are NOT copied: each WOM embeds
    # its texture path as custom_zones/demozone/textures/pal_*.png, so the props read
    # the tracked demozone palette files directly — the arena zone depends on the
    # demozone zone being present, which is the shipped default.
    src_demozone = CLIENT / "custom_zones/demozone"
    for dest_root in [CLIENT / "custom_zones", CLIENT / "build/bin/custom_zones"]:
        dest = dest_root / "Monastery"
        dest.mkdir(parents=True, exist_ok=True)
        for f in ["Monastery_32_32.whm", "Monastery_32_32.wot", "zone.json"]:
            shutil.copy2(zone_dir / f, dest / f)
        for rel in ZONE_ASSET_MODELS:
            (dest / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src_demozone / rel, dest / rel)
        print(f"deployed zone -> {dest}")
    print("next: (cd build/bin && ./wowee_editor --build-woc custom_zones/Monastery/Monastery_32_32)")


def main():
    zone_dir = OUT / "zone"
    server_dir = OUT / "server"
    zone_dir.mkdir(parents=True, exist_ok=True)
    server_dir.mkdir(parents=True, exist_ok=True)

    names, doodads = build_doodads()
    write_whm(zone_dir / "Monastery_32_32.whm")
    write_wot(zone_dir / "Monastery_32_32.wot", names, doodads)
    write_zone_json(zone_dir / "zone.json")
    lo, hi = write_server_map(server_dir / "0443232.map")

    layout = {
        "anchor": [AX, AY],
        "arenaZ": round(height(AX, AY) + 0.6, 2),
        "landmarks": {
            "zephyr_ring": P_ZEPHYR, "rootspire_rise": P_ROOTSPIRE,
            "dewfall_pools": P_DEWFALL, "ember_orchard": P_EMBER,
            "outer_drift_cache": P_DRIFT_CACHE,
        },
        "waterLevel": WATER_LEVEL,
        "heightRange": [round(lo, 2), round(hi, 2)],
        "doodadCount": len(doodads),
    }
    (OUT / "arena_layout.json").write_text(json.dumps(layout, indent=2, sort_keys=True) + "\n")
    print(json.dumps(layout, indent=2, sort_keys=True))
    print(f"zone   : {zone_dir}")
    print(f"server : {server_dir / '0443232.map'} (heights {lo:.2f}..{hi:.2f})")

    if "--deploy" in sys.argv:
        deploy(zone_dir)


if __name__ == "__main__":
    main()
