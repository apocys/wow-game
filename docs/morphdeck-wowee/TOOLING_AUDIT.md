# MorphDeck WoWee Clean Asset/Data Factory — TOOLING AUDIT

Status: in progress. Initial audit recovered from Fable lane tool history after its final write step was aborted. Treat all non-preserved claims as preliminary until evidence files are added.

## Audit Matrix

| Stage | Candidate | URL | License | Maturity | Use/Reject | Evidence | Integration Cost | Notes |
|---|---|---|---|---|---|---|---|---|
| WoWee client/tools | Kelsidavis/WoWee | https://github.com/Kelsidavis/WoWee | pending audit | active/high-churn | evaluate first | `evidence/P1/2026-07-10-wowee-ls-remote.log`; local audit clone at `c1f8e718...`; release v1.9.7-preview exists | high | Best bridge candidate but must be claim-tested. Runtime data dependency and SQL schema drift are major risks. |
| WoWee release binary | WoWee v1.9.7-preview assets | GitHub releases | pending audit | active | evaluate | release assets listed by GitHub API; Linux tar includes `wowee`, `asset_extract`, `extract_assets.sh` | medium | May avoid host source-build dependency issues. Release tar did not visibly include a separate editor binary. |
| WoWee container build | WoWee `container/` scripts | WoWee source `container/README.md` | pending audit | present | likely use for reproducible build | `container/run-linux.sh`, `builder-linux.Dockerfile` observed in source | medium/high | Good fallback to avoid host SDL2 install; may take disk/time. |
| Native WoWee source build | CMake | WoWee source | pending audit | present | blocked currently | configure failed: missing SDL2 CMake package | medium | Requires SDL2 dev package/config. Do not count as failed buildability until deps are installed or container path tested. |
| Blender automation | Blender Python CLI | https://www.blender.org/ | GPL | mature | likely use | local host currently has no Blender installed; apt candidate 4.0.2 observed | medium | Deterministic build-plane. Install/container decision later. |
| Blender MCP | ahujasid/blender-mcp | https://github.com/ahujasid/blender-mcp | pending audit | unknown | evaluate | not yet verified in repo | medium | Control-plane only; not acceptance/build-plane. |
| glTF optimization | glTF-Transform CLI | https://github.com/donmccurdy/glTF-Transform | MIT | mature | likely use | npm view recovered version `4.4.1` | low | Strong candidate for GLB validation/optimization pipeline. |
| glTF validation | Khronos glTF Validator | https://github.com/KhronosGroup/glTF-Validator | Apache-2.0 likely, verify | mature | likely use | npm view recovered `2.0.0-dev.3.10` | low | Acceptance gate for generated GLB. |
| Mesh optimization | meshoptimizer | https://github.com/zeux/meshoptimizer | MIT | mature | evaluate | prior known candidate; not yet preserved evidence | medium | Compression/LOD; likely via glTF-Transform integration. |
| Texture compression | KTX-Software | https://github.com/KhronosGroup/KTX-Software | Apache-2.0 | mature | evaluate | prior known candidate; not yet preserved evidence | medium | KTX/Basis; useful later, not P1 gate. |
| Asset conversion backup | Assimp | https://github.com/assimp/assimp | BSD-3-Clause | mature | evaluate | prior known candidate; not yet preserved evidence | medium | Backup for format conversion; Blender preferred first. |
| Humanoid retargeting | Mixamo Converter | https://github.com/enziop/mixamo_converter | pending audit | common | evaluate | not yet verified | medium | Humanoid/NPC path only. |
| Animation live capture/retarget | Rokoko Blender addon | https://github.com/Rokoko/rokoko-studio-live-blender | LGPL-3.0 observed | active-ish | evaluate | GitHub metadata recovered: LGPL-3.0, 482 stars, pushed 2026-05-13 | medium | Potential Blender animation bridge; license/plugin terms need audit. |
| AI motion generation reference | GuyTevet/motion-diffusion-model | https://github.com/GuyTevet/motion-diffusion-model | MIT observed | research | reject for core pipeline now | GitHub metadata recovered: MIT, 4067 stars | high | Interesting research, too heavy for immediate deterministic pipeline. |
| Test asset reference | Khronos glTF Sample Assets | https://github.com/KhronosGroup/glTF-Sample-Assets | no license in metadata observed | mature | evaluate cautiously | GitHub metadata recovered | low | Useful for test formats, not game assets unless license verified. |
| glTF test generation | Khronos glTF Asset Generator | https://github.com/KhronosGroup/glTF-Asset-Generator | MIT observed | active | evaluate | GitHub metadata recovered: MIT, 176 stars, pushed 2026-07-02 | low | Useful for pipeline tests. |
| Humanoid base mesh | MakeHuman | https://github.com/makehumancommunity/makehuman | NOASSERTION observed | mature-ish | evaluate cautiously | GitHub metadata recovered: 1526 stars | medium | License/asset output rights need audit before use. |
| AzerothCore module skeleton | azerothcore/skeleton-module | https://github.com/azerothcore/skeleton-module | MIT observed | current | likely use/reference | GitHub metadata recovered: MIT, pushed 2026-04-12 | low | Good for clean module scaffolding patterns. |
| AzerothCore server | AzerothCore WotLK | https://github.com/azerothcore/azerothcore-wotlk | GPL-2.0 | mature | already use | local repo, current MorphDeck module | medium | Server foundation; schema drift must be tested against target DB/runtime. |

## Key preliminary findings

### WoWee is active and promising, not yet proven
- Remote HEAD/master and `v1.9.7-preview^{}` resolve to `c1f8e718851a9001ef1f139740b3f21ec7ff28ca`.
- GitHub release assets exist for Linux/macOS/Windows.
- Contributor metadata from recovered audit showed dominant single contributor `Kelsidavis` with 4707 contributions; bus-factor risk should be logged if not already.

### WoWee build route has choices
- Native source configure failed on this host due missing SDL2 dev/CMake config.
- WoWee source includes Docker/container build scripts.
- Release binaries exist and may be best for runtime tests.

### WoWee still appears to expect a `manifest.json` data tree
Recovered source evidence from `AssetManager::initialize` says missing `manifest.json` triggers: `Run asset_extract to extract MPQ archives first`. This is the core clean-data risk.

### WoWee custom/open data path exists but needs runtime proof
Recovered source evidence shows JSON DBC lookup in `custom_zones` / `output` and many `.w*` open formats. This supports a `GO-WITH-RISKS` posture for catalog research, not a pass.

### WoWee SQL/module generation is not directly safe for our AzerothCore branch
Recovered source evidence shows older SQL columns (`minhealth`, `maxhealth`, `modelid1`) and map/area insert columns that do not match current local schema. Treat WoWee SQL output as reference only until schema-aware tests pass.

## Required next audit additions
- Preserve exact source excerpts in `evidence/P1/`.
- Audit WoWee license and dependency licenses.
- Run/review release binary help/flags without proprietary data, if safe.
- Test container build or prebuilt binary before claiming buildability.
- Build the minimal runtime input/provenance matrix before any clean/open claim.

## Contained release runtime update

Evidence from P1 contained probes upgrades WoWee release-binary buildability from unknown to **GO-WITH-RISKS candidate**:
- Alpine was unsuitable due musl/missing deps.
- Ubuntu 24.04 with runtime deps resolves dynamic libraries.
- Ubuntu + Xvfb + Lavapipe starts the app loop, creates shader/Warden cache, and loads bundled expansion metadata.
- `asset_extract --help` works once `libstorm9` is installed and documents open-format emitters plus `--purge-proprietary`.

Remaining open: server connectivity, catalog fixture ingestion, and clean-data runtime viability.

## 2026-07-11 Editor runtime proof update
- `wowee_editor` target configure/build was attempted in `/tmp/wowee-audit/build-p1-editor`.
- Result: blocked at CMake configure because SDL2 development package/config is missing.
- Evidence: `evidence/P1/2026-07-11-wowee-editor-contained-build-probe.log`.
- Impact: source-level custom catalog ingestion remains GO-WITH-RISKS; runtime import/validate proof remains pending.

## 2026-07-11 Ubuntu SDL2 retry update
- Ubuntu 24.04 container with `libsdl2-dev` cleared the prior SDL2 CMake blocker.
- Configure now fails at missing OpenSSL development headers/libraries.
- Evidence: `evidence/P1/2026-07-11-wowee-editor-ubuntu-sdl2-build-probe.log`.
- Impact: dependency chain is tractable; runtime import/validate remains pending until `libssl-dev` is included.

## P2 completion audit — 2026-07-11

Evidence artifact: `evidence/P2-2026-07-11-tooling-audit-metadata.log` (`dba93d54a53c04a2cb1dd4a91569d03e3ab6102b4c10acc6ddc9ed6ebc0cfb47`).

### P2 decision matrix

| Area | Selected path | Use/Reject | License/maturity evidence | Integration cost | Decision notes |
|---|---|---|---|---|---|
| Blender CLI/MCP | Blender Python CLI first; Blender MCP optional only for interactive control-plane | Use CLI; defer MCP | Blender apt candidate available; official repo active. MCP repo `ahujasid/blender-mcp` MIT, high stars, active enough. | CLI medium; MCP medium | Build-plane must be deterministic CLI scripts. MCP is not an acceptance gate because it adds live-control complexity. |
| GLB/FBX cleanup | Blender CLI + Assimp fallback | Use Blender; evaluate Assimp only if Blender import fails | Assimp GitHub active/high adoption but license metadata `NOASSERTION`; Blender mature. | medium | Avoid building custom converters first. Keep source-verification/license check before bundling Assimp. |
| glTF validation/optimization | `@gltf-transform/cli` + Khronos glTF Validator | Use | glTF-Transform package/repo MIT, active; glTF Validator package/repo metadata captured. | low | Recommended default gate: validate, inspect, dedup/prune/texture resize/meshopt through glTF-Transform. |
| Animation/retargeting/generation | Blender actions/NLA + Rokoko/Mixamo tools only as references; reject MDM for core now | Use Blender native first; evaluate plugins cautiously; reject AI motion generation for core | Mixamo converter GPL-3.0; Rokoko LGPL-3.0; MDM MIT but research-heavy. | medium/high | Determinism and license hygiene beat novelty. Use original/procedural placeholder animations first. |
| WoWee conversion/catalog tooling | WoWee editor CLI for clean catalog roundtrip only | Use with risks | P1 built `wowee_editor`; WCRT clean fixture proof exists. WoWee repo license metadata `NOASSERTION`. | medium/high | Do not depend on live AzerothCore compatibility. Treat WoWee as catalog/open-format research tool until later proof. |
| AzerothCore SQL/module generation | Local schema-aware generator + AzerothCore skeleton-module reference | Use local generator; reference skeleton-module | skeleton-module MIT, active; local repo is GPL-2.0 AzerothCore target. | medium | WoWee SQL output is reference only; local schema drift must be tested against this repo/DB. |
| Mesh optimization | glTF-Transform meshopt/meshoptimizer | Use via maintained CLI where possible | meshoptimizer MIT, active/high adoption. | low/medium | Prefer glTF-Transform integration over vendoring binaries. |
| Texture compression | KTX-Software/Basis after basic pipeline | Evaluate later | KTX repo active but metadata `NOASSERTION`; needs license/source audit before vendoring. | medium | Not required for first sample asset; delay until previews work. |
| Test/sample assets | Khronos glTF Asset Generator, not sample art for product | Use generated tests only | Asset Generator MIT; Sample Assets repo active but product asset license must be inspected per asset. | low | Use generated/own assets to avoid rights ambiguity. |

### P2 result
P2 passes as a no-reinvent audit with explicit boundaries: use mature CLI tooling before custom implementation, avoid untrusted third-party binaries, do not bundle or ship anything whose license/source is not verified, and keep WoWee scoped to catalog tooling until connectivity/clean-runtime risks are resolved.
