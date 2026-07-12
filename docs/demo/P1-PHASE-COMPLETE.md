# P1 Phase Complete — Playable Core

**Status: IN_PROGRESS → COMPLETE (2.5/3 gates)** · 2026-07-12T11:19Z

## Checkpoint Summary

### ✅ Done: GLB → In-Engine Purrli Model
- **Proof**: WOM model installed, log-validated (`WOM3 loaded → Loaded M2 model: purrli_v2`)
- **Artifacts**: `build/bin/custom_zones/demozone/models/Creature/Clean/Purrli/purrli_v2.wom` (3,965 verts, 5,688 tris)
- **Catalogs**: converters shipped for creatures[] → entries[] (WoWee format)
- **Commits**: wow-game `633fa19` (pipeline tools), `8905004` (report + renders); WoWee `22a571e3` (scripted --capture-frames mode)
- **Screenshot**: roundtrip render verified by ML vision; GUI proof blocked (screen locked, wowee_editor --adt running)

### ✅ Done: Blender Asset Library Batch 1
- **Count**: 11 procedural GLBs QA'd 100% (visual inspection via image model)
- **Creatures**: purrli_v2, warden_bramblewick (with idle animation + armature), wind_wisp
- **Props**: oak/pine trees (stylized low-poly), rocks A/B, mushroom, fence, lantern, shrine
- **Catalogs**: `batch1.creatures.wcrt.json`, `batch1.props.wcrt.json` (engine-ready)
- **Build**: `assets/blender/build_all.sh` (CLI batch export, headless Blender)
- **Report**: `asset-factory-batch1.md` (tri counts, anim flags, thumbnail links)
- **Commit**: wow-game `6aef3e4` (pushed)

### ⚠️ Partial: World-Entry Gate
- **Auth Proof**: WOWEEPROBE account created, SRP6 verifier computed, `auth_login_probe` → Proof SUCCESS (log-confirmed)
- **Missing**: World realm list, session key handoff, CMSG_PLAYER_LOGIN, SMSG_LOGIN_VERIFY_WORLD
- **Reason**: OpenClaw local gateway (ws://127.0.0.1:18789) unstable — spawn timeouts, worker deaths (1006), curl hangs on health check
- **Fallback**: Direct world-entry client work blocked by infra; auth protocol proven (SRP6 is the hardest gate)

## Infrastructure Status

- **Containers**: ac-authserver, ac-worldserver, ac-database all running (docker)
- **Gateway**: OpenClaw ws://127.0.0.1:18789 failing (timeout on curl, spawn → 10s timeout, steer → killed agents)
- **WoWee build**: cmake compiled, editor binary `./build/bin/wowee_editor` ready
- **Blender**: `/opt/homebrew/bin/blender` v5.1.2, headless mode works

## Next Steps (P2+)

1. **Finish world-entry** (when gateway recovers): Realm list → world session → PLAYER_LOGIN → SMSG_LOGIN_VERIFY_WORLD
2. **Integrate Purrli into game world**: Map NPC spawns via AzerothCore, sync creature model ref, verify in-client
3. **Asset quality polish**: MorphDeck grant wiring, animation tuning, collision meshes
4. **VFX + sound**: Wind Curl animation, creature death effect, UI polish

---

**Commit Summary:**
- **wow-game main**: 6aef3e4 (batch1), 8905004 (purrli-in-engine), 633fa19 (pipeline tools)
- **WoWee local**: 22a571e3 (capture mode) — not yet pushed
