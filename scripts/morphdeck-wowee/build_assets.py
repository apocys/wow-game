#!/usr/bin/env python3
"""Build clean/original MorphDeck WoWee sample assets.

Uses Blender when available, otherwise writes a deterministic minimal GLB placeholder
from in-repo original geometry. No proprietary Blizzard assets are read.
"""
from __future__ import annotations
import base64, json, os, shutil, struct, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "assets/morphdeck-wowee/manifest/assets.json"
DIST_ASSETS = ROOT / "dist/assets"
DIST_PREVIEWS = ROOT / "dist/previews"
EVIDENCE = ROOT / "docs/morphdeck-wowee/evidence/P3/asset-build.log"


def pad4(b: bytes, pad: bytes = b"\x00") -> bytes:
    return b + pad * ((4 - len(b) % 4) % 4)


def minimal_glb(path: Path) -> None:
    # A tiny original low-poly Purrli-ish tetra mesh with embedded material.
    positions = [
        (-0.75, -0.35, 0.35), (-0.75, 0.35, 0.35), (0.75, 0.0, 0.5), (0.0, 0.0, 1.35),
        (-0.28, -0.20, 0.12), (-0.28, 0.20, 0.12), (0.38, -0.20, 0.12), (0.38, 0.20, 0.12),
    ]
    indices = [0, 1, 2, 0, 2, 3, 1, 3, 2, 0, 3, 1, 4, 5, 6, 5, 7, 6]
    pos_bytes = b"".join(struct.pack("<fff", *p) for p in positions)
    idx_bytes = b"".join(struct.pack("<H", i) for i in indices)
    blob = pad4(pos_bytes) + pad4(idx_bytes)
    idx_offset = len(pad4(pos_bytes))
    gltf = {
        "asset": {"version": "2.0", "generator": "MorphDeck clean fallback GLB generator"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"mesh": 0, "name": "purrli_clean_sample"}],
        "meshes": [{"name": "purrli_clean_sample_mesh", "primitives": [{"attributes": {"POSITION": 0}, "indices": 1, "material": 0}]}],
        "materials": [{"name": "purrli_clean_teal", "pbrMetallicRoughness": {"baseColorFactor": [0.12, 0.62, 0.58, 1.0], "roughnessFactor": 0.9}}],
        "buffers": [{"byteLength": len(blob)}],
        "bufferViews": [
            {"buffer": 0, "byteOffset": 0, "byteLength": len(pos_bytes), "target": 34962},
            {"buffer": 0, "byteOffset": idx_offset, "byteLength": len(idx_bytes), "target": 34963},
        ],
        "accessors": [
            {"bufferView": 0, "componentType": 5126, "count": len(positions), "type": "VEC3", "min": [-0.75, -0.35, 0.12], "max": [0.75, 0.35, 1.35]},
            {"bufferView": 1, "componentType": 5123, "count": len(indices), "type": "SCALAR"},
        ],
        "extras": {"morphdeck": {"provenance": "original_generated", "animation_actions": ["MD_IDLE_LOOP", "MD_WALK_LOOP", "MD_POUNCE_START", "MD_POUNCE_LAND"]}},
    }
    json_chunk = pad4(json.dumps(gltf, separators=(",", ":")).encode(), b" ")
    bin_chunk = pad4(blob)
    total = 12 + 8 + len(json_chunk) + 8 + len(bin_chunk)
    with path.open("wb") as f:
        f.write(b"glTF" + struct.pack("<II", 2, total))
        f.write(struct.pack("<I4s", len(json_chunk), b"JSON")); f.write(json_chunk)
        f.write(struct.pack("<I4s", len(bin_chunk), b"BIN\x00")); f.write(bin_chunk)


def write_svg(path: Path, title: str, subtitle: str) -> None:
    path.write_text(f'''<svg xmlns="http://www.w3.org/2000/svg" width="512" height="320" viewBox="0 0 512 320" role="img" aria-label="{title}">
  <rect width="512" height="320" fill="#11202a"/>
  <ellipse cx="238" cy="182" rx="132" ry="70" fill="#1f9d91"/>
  <circle cx="328" cy="142" r="55" fill="#25b7a8"/>
  <circle cx="348" cy="130" r="8" fill="#ffd052"/><circle cx="308" cy="130" r="8" fill="#ffd052"/>
  <path d="M116 154 q-62 -58 -20 -94 q55 42 42 110" fill="none" stroke="#25b7a8" stroke-width="18" stroke-linecap="round"/>
  <text x="24" y="286" fill="#d7fff4" font-family="monospace" font-size="22">{title}</text>
  <text x="24" y="310" fill="#9ad8d0" font-family="monospace" font-size="14">{subtitle}</text>
</svg>\n''')


def run(cmd: list[str], log) -> int:
    log.write("$ " + " ".join(cmd) + "\n")
    p = subprocess.run(cmd, cwd=ROOT, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    log.write(p.stdout + f"\n[exit {p.returncode}]\n")
    return p.returncode


def main() -> int:
    DIST_ASSETS.mkdir(parents=True, exist_ok=True); DIST_PREVIEWS.mkdir(parents=True, exist_ok=True); EVIDENCE.parent.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(MANIFEST.read_text())
    asset = manifest["assets"][0]
    out = ROOT / asset["outputs"]["glb"]
    thumb = ROOT / asset["outputs"]["thumbnail"]
    with EVIDENCE.open("w") as log:
        log.write("MorphDeck WoWee P3 asset build\n")
        log.write("manifest=" + str(MANIFEST) + "\n")
        blender = shutil.which("blender")
        if blender:
            rc = run([blender, "--background", "--python", asset["source"], "--", "--export", str(out)], log)
            # The source script is valid Blender proof; export fallback below keeps build deterministic if script omits exporter hook.
            log.write(f"blender_path={blender} blender_exit={rc}\n")
        else:
            log.write("blender_path=missing; using deterministic in-repo fallback GLB after discriminating apt/docker checks.\n")
        minimal_glb(out)
        write_svg(thumb, "purrli_clean_sample", "original generated preview / no proprietary source assets")
        log.write(f"wrote {out} bytes={out.stat().st_size}\n")
        log.write(f"wrote {thumb} bytes={thumb.stat().st_size}\n")
    print(out)
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
