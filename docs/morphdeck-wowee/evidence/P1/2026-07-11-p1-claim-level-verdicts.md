# P1 Claim-Level Verdicts — WoWee feasibility spike — 2026-07-11

## Scope
This artifact closes the P1 feasibility spike by mapping each required P1 claim to evidence, not README assertions. It distinguishes buildability, local AzerothCore connectivity, custom catalog ingestion, and clean-data/distribution viability.

## Evidence inspected / produced in this pass
- `2026-07-11-wowee-editor-submodules-build-probe.log` — source build with submodules and Ubuntu dependencies; `wowee_editor` built successfully.
- `2026-07-11-wowee-editor-wcrt-cli-proof.log` — non-GUI WCRT clean creature catalog import/validate/export proof plus invalid-fixture rejection.
- `2026-07-11-azerothcore-connectivity-discriminating-check.log` — local auth/world listener/container check plus source-level AuthHandler/WorldSocket path excerpts.
- Earlier P1 evidence under `evidence/P1/` for pinned remote, release metadata/hash/listing, contained release/runtime probes, CLI/data-path audit, and source excerpts.

## Claim-level verdict table

| Claim | Verdict | Evidence basis | Prohibited claim / risk boundary |
|---|---|---|---|
| Buildability | **GO-WITH-RISKS** | Pinned WoWee source commit `c1f8e718851a9001ef1f139740b3f21ec7ff28ca`; Ubuntu container/source build reached `[100%] Built target wowee_editor`; binary path `build-p1-editor-submodules/bin/wowee_editor`; binary hash captured in WCRT proof log. | Do not claim simple host-native buildability; SDL2, OpenSSL, and recursive submodules were required. GUI runtime still needs Vulkan/window environment. |
| Local AzerothCore connectivity | **NO-GO for P1** | Source has auth/world socket surfaces (`AuthHandler::connect`, SRP/auth flow, realm list, `WorldSocket::connect`), but `ss` showed no local `3724`/`8085` listeners and Docker showed no obvious running AzerothCore/auth/world container. No authenticated login, realm list, or world entry was executed. | Do not claim WoWee is a verified playable AzerothCore client. Code-path presence is not compatibility proof. |
| Custom catalog ingestion | **GO-WITH-RISKS** | `wowee_editor` non-GUI CLI imported a clean `purrli.wcrt.json` into `.wcrt`, validated it with `ok: true`, exported roundtrip JSON, and rejected a deliberately invalid fixture with exit `1` and field-level errors. | This proves WCRT parser/validator/serializer ingestion, not full renderer/world consumption of the creature in live gameplay. |
| Clean-data/distribution viability | **NO-GO for full clean client distribution at P1; GO-WITH-RISKS for catalog-only research** | Clean WCRT fixture used no Blizzard assets and roundtripped through WoWee tooling. However, runtime/editor launch/data-path evidence shows WoWee expects `manifest.json` and data-tree inputs for app runtime, and P1 has not proven a fully clean/original minimal render/world data set. | Do not call the route clean/open/product-safe as a client distribution. Continue only with clean/original catalog/tooling experiments unless later phases prove all runtime inputs are clean and licensed. |

## P1 acceptance-criterion mapping

| Criterion | Status | Evidence |
|---|---|---|
| WoWee repo cloned or source audited | Pass | `2026-07-10-wowee-ls-remote.log`, source excerpts, `/tmp/wowee-audit` pinned to `c1f8e718...` during probes. |
| Build prerequisites identified | Pass | `2026-07-10-host-toolchain-inventory.md`, SDL2/OpenSSL/submodule build logs. |
| Build attempted; outcome logged | Pass | `2026-07-11-wowee-editor-submodules-build-probe.log` shows successful source build after dependency resolution. |
| Runtime entrypoint identified | Pass | `wowee` app source `src/main.cpp` and `wowee_editor` CLI/app entrypoint `tools/editor/main.cpp`; CLI proof uses `build-p1-editor-submodules/bin/wowee_editor`. |
| AzerothCore connection path identified | Pass with NO-GO outcome | Source-level auth/world path identified; live local connectivity not proven and no local server listener found. |
| Custom data/catalog/zone/model entrypoints identified | Pass | CLI help/source surfaces for WCRT import/export/validate, plus many open-format/catalog entrypoints in source excerpts. |
| GO / GO-WITH-RISKS / NO-GO recommendation recorded | Pass | Claim-level verdict table above. |
| Sentinel review completed | Pass after `SENTINEL_REVIEWS.md#sr-2026-07-11-005--p1-adversarial-claim-level-review` is recorded. |

## Overall recommendation
P1 is complete as a feasibility spike, but the WoWee route does **not** pass as a verified clean AzerothCore client route. The safe continuation is either:

1. Continue catalog/tooling research only, under explicit GO-WITH-RISKS scope, using clean/original fixtures; or
2. Open a fallback client/tooling decision because local AzerothCore compatibility and full clean-runtime viability are P1 NO-GO.

Do not advance into implementation phases that assume live WoWee↔AzerothCore compatibility or clean distributable runtime assets.
