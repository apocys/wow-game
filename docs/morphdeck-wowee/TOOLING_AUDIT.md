# MorphDeck WoWee Clean Asset/Data Factory — TOOLING AUDIT

Status: pending deep audit.

## Audit Matrix Template

| Stage | Candidate | URL | License | Maturity | Use/Reject | Evidence | Integration Cost | Notes |
|---|---|---|---|---|---|---|---|---|
| Blender automation | Blender Python CLI | https://www.blender.org/ | GPL | mature | likely use | pending | medium | Deterministic build-plane |
| Blender MCP | ahujasid/blender-mcp | https://github.com/ahujasid/blender-mcp | pending | pending | evaluate | pending | medium | Control-plane only, not build-plane |
| glTF optimization | glTF-Transform | https://github.com/donmccurdy/glTF-Transform | MIT | mature | likely use | pending | low | CLI/API |
| glTF validation | Khronos glTF Validator | https://github.com/KhronosGroup/glTF-Validator | Apache-2.0 | mature | likely use | pending | low | Acceptance gate |
| Mesh optimization | meshoptimizer | https://github.com/zeux/meshoptimizer | MIT | mature | evaluate | pending | medium | Compression/LOD |
| Texture compression | KTX-Software | https://github.com/KhronosGroup/KTX-Software | Apache-2.0 | mature | evaluate | pending | medium | KTX/Basis |
| Asset conversion | Assimp | https://github.com/assimp/assimp | BSD-3-Clause | mature | evaluate | pending | medium | Backup converter |
| Animation retargeting | Mixamo Converter | https://github.com/enziop/mixamo_converter | pending | pending | evaluate | pending | medium | Humanoid path |
| WoWee client/tools | WoWee | https://github.com/Kelsidavis/WoWee | pending | unknown | evaluate first | pending | high | Phase 1 gate |
| AzerothCore | AzerothCore WotLK | https://github.com/azerothcore/azerothcore-wotlk | GPL-2.0 | mature | already use | local repo | medium | Server foundation |
