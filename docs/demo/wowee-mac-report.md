# WoWee on macOS (arm64) — Build & Demo-Lane Report

Date: 2026-07-12 · Machine: MacBook Pro (Apple Silicon, macOS 26.3.1) · Worker: wowee-mac subagent

## Verdict: **GO** (demo client lane)

Native macOS build succeeded on the first configure+build. Editor GUI renders terrain at ~100 FPS
via MoltenVK. Clean-asset catalog imports and validates. SRP6 auth handshake against local
AzerothCore returns **Proof SUCCESS**. A dedicated headless probe also completes realm discovery, encrypted world authentication, character enumeration, player login, and `SMSG_LOGIN_VERIFY_WORLD`. No Blizzard data used anywhere.

## Summary Table

| Item | Result | Evidence |
|---|---|---|
| Build route | **Native macOS arm64** (no container fallback needed) | `tmp/wowee-mac/logs/configure2.log`, `logs/build.log` (`BUILD_EXIT=0`, 930/930) |
| Repo/commit | `e9b697346804` (≥ pinned `c1f8e718` ✓ ancestor check passed) | `git merge-base --is-ancestor` → PIN OK |
| Client binary | `tmp/wowee-mac/WoWee/build/bin/wowee` (Mach-O arm64, 14.7 MB) | `file` output |
| Editor binary | `tmp/wowee-mac/WoWee/build/bin/wowee_editor` (Mach-O arm64, 16.1 MB) | `file` output |
| Auth probes | `build/bin/auth_probe`, `build/bin/auth_login_probe` | `logs/build-authprobe.log` |
| Asset import (WCRT) | **PASS** — 1 entry, `ok:true`, 0 errors, round-trip exported | `logs/asset-proof/{import,validate,info}-native.log` |
| Clean GLB validation | **PASS** — `--validate-glb` `passed:true`, 0 errors | `logs/asset-proof/validate-glb.log` |
| Zone pack (procedural, clean) | **PASS** — 11 assets, "pack is healthy" | `logs/validate-zone2.log` |
| GUI launch | **PASS** — "Wowee World Editor" window 1512×897, 100.9 FPS | `tmp/wowee-mac/screens/wowee-editor-window.png` |
| Terrain render | **PASS** — demozone 256 chunks / 65,536 tris rendered; 5 NPCs + 10 objects loaded | `tmp/wowee-mac/screens/editor-demozone.png` |
| Auth handshake | **PASS** — SRP6 v8 proof `Proof SUCCESS` vs AzerothCore :3724 | `logs/auth-login-probe.log` |
| Realm list | **PASS** — `AzerothCore`, `127.0.0.1:8085`, realm id 1 | `/tmp/world-entry.log` |
| Encrypted world auth | **PASS** — challenge, `CMSG_AUTH_SESSION`, RC4 headers, successful `SMSG_AUTH_RESPONSE` | `/tmp/world-entry.log` |
| Character enumeration | **PASS** — `Morphhero`, GUID 1 | `/tmp/world-entry.log` |
| World entry | **PASS** — `CMSG_PLAYER_LOGIN` then `SMSG_LOGIN_VERIFY_WORLD`, map 0 at Northshire coordinates | `/tmp/world-entry.log` |

## Exact Repro Commands

```bash
# deps (all were already present via brew)
brew install cmake pkg-config sdl2 glm openssl@3 zlib ffmpeg \
             vulkan-loader vulkan-headers shaderc molten-vk unicorn

cd tmp/wowee-mac
git clone --recursive https://github.com/Kelsidavis/WoWee   # at e9b697346804

cd WoWee
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DOPENSSL_ROOT_DIR=$(brew --prefix openssl@3)
cmake --build build --target wowee wowee_editor -j 8        # 930 steps, ~6 min
cmake --build build --target auth_probe auth_login_probe world_entry_probe -j 8
```

## Asset Import Proof (clean catalog)

Source: `tmp/wow-game/dist/wowee/catalogs/purrli.wcrt.json` (+ `dist/assets/purrli_clean_sample.glb`).
Note: our catalog uses a `creatures[]` schema; WoWee's `--import-wcrt-json` expects its native
`entries[]` sidecar. Converted 1:1 (same mapping the prior container proof used) →
`logs/asset-proof/purrli-native.wcrt.json`.

```
./wowee_editor --import-wcrt-json .../purrli-native.wcrt.json .../purrli-native
  → Wrote purrli-native.wcrt, entries: 1
./wowee_editor --validate-wcrt .../purrli-native --json
  → {"errors":[], "ok":true, "warnings":[]}
./wowee_editor --info-wcrt .../purrli-native
  → 910001  5-5  128hp  beast  faction 35  "Purrli <MorphDeck Clean Sample>"
./wowee_editor --validate-glb .../purrli_clean_sample.glb --json
  → passed:true, glTF 2.0, 1 mesh / 1 primitive, 0 errors
```

SHA256: `purrli-native.wcrt` `050abc80…`, round-trip JSON `38f96fe0…`.

## Launch / Render Proof

- Editor requires a `manifest.json` data tree; an **empty clean manifest**
  (`{"version":1,"basePath":"assets","entries":{}}`) is sufficient — no Blizzard data needed.
- Procedural clean zone: `./wowee_editor --gen-random-zone demozone 32 32 --seed 7 --creatures 5 --objects 10`
  then `--gen-zone-starter-pack` → validate PASS.
- Launch: `./wowee_editor --data <cleandata> --adt demozone 32 32`
- Screenshots (via `screencapture -l <windowID>`):
  - `tmp/wowee-mac/screens/wowee-editor-window.png` — editor UI, Sculpt/Paint/Objects/Water/NPCs/Quests tabs, 100.9 FPS
  - `tmp/wowee-mac/screens/editor-demozone.png` — terrain rendered (256 chunks, 65,536 tris), Info panel: "Loaded 5 NPCs / 10 objects / WDT-WHM demozone", minimap markers

## Auth Result

- Started `ac-authserver` container (was stopped); port 3724 open.
- Created dedicated probe account `WOWEEPROBE` in `acore_auth.account` with a locally computed
  SRP6 salt/verifier (additive; did not touch MORPHTEST or any server files).
- `./auth_login_probe 127.0.0.1 3724 WOWEEPROBE 3 3 5 12340 8 enUS --password … --proof auto`
  → `Sent LOGON_PROOF v8 … Proof SUCCESS` (`logs/auth-login-probe.log`).
- Also verified error path: unknown account → `FAIL code=0x4` (`logs/auth-probe.log`).
## Headless World-Entry Proof

Command (password omitted from this report):

```bash
WOWEE_NET_ASYNC_PUMP=0 ./build/bin/world_entry_probe \
  127.0.0.1 3724 WOWEEPROBE '<password>' Morphhero
```

Verified output:

```text
AUTH Proof SUCCESS session_key_bytes=40
REALM PASS name='AzerothCore' address='127.0.0.1:8085' id=1 count=1
WORLD CHALLENGE server_seed=0xd930503a
WORLDAUTH PASS SMSG_AUTH_RESPONSE success
CHAR name='Morphhero' guid=1 map=0 pos=-8949.95,-132.493,83.5312
CHARENUM PASS found='Morphhero' guid=1
LOGIN PASS CMSG_PLAYER_LOGIN sent guid=1
VERIFY_WORLD PASS map=0 pos=-8949.95,-132.493,83.5312 orientation=0
VERDICT realm=PASS worldauth=PASS charenum=PASS login=PASS verify-world=PASS
```

The probe uses WoWee's SRP6 session key, `AuthSessionPacket`, and `WorldSocket` WotLK RC4 header crypto (HMAC-SHA1 seeds plus the protocol-required 1024-byte RC4 keystream drop). This is protocol-level in-world proof. The optional Purrli detection in `SMSG_UPDATE_OBJECT` was not established before the probe stopped at verify-world.

## Blockers / Caveats

1. **Purrli update-object bonus not proven** — world entry itself is proven, but the probe intentionally exits on `SMSG_LOGIN_VERIFY_WORLD`; parsing the later update stream for creature entry 900001 remains optional follow-up.
2. **Catalog schema gap** — our `purrli.wcrt.json` (creatures[] format) needs the small
   converter step to WoWee's entries[] sidecar; worth standardizing in the exporter.
3. **GLB → in-engine model path** — GLB validates, but rendering our GLB as a creature model
   in-engine goes through WOM conversion (`--import-obj`/WOM pipeline); not exercised yet
   (terrain + zone content render was the proof target).
4. Editor GUI menu automation is finicky (ImGui); use CLI flags (`--adt map x y`) for scripted launches.
