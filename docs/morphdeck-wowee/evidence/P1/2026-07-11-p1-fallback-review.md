# P1 Fallback Review — Non-Sentinel — 2026-07-11

## Limitation
This is **not** a Sentinel approval. Two Sentinel subagent attempts failed before producing output. This fallback review preserves current evidence and prevents autonomous stall, but P1 cannot be promoted until Sentinel review succeeds or Kira explicitly accepts an alternate review path.

## Evidence inspected
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ls-remote.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-host-toolchain-inventory.md`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-metadata.json`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-sha256.txt`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-tar-listing.txt`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-source-excerpts.md`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-contained-runtime-probe.md`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-contained-release-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-contained-runtime-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-ubuntu-vulkan-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-mesa-contained-runtime-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-cli-data-source-audit.md`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-lvp-contained-runtime-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-data-path-contained-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-11-p1-claim-verdict-prep.md`

## Claim-level fallback verdicts

| Claim | Fallback verdict | Evidence basis | Required correction/gate |
|---|---|---|---|
| Buildability/runtime | GO-WITH-RISKS | Release metadata/hash/listing captured; Alpine probe correctly rejected as non-representative; Ubuntu contained probes show runtime/help paths can run with dependencies and no host execution. | Native source build remains unproven until SDL2/dev dependency path is tested or intentionally deferred. |
| Local AzerothCore connectivity | REVISE / unproven | Current evidence identifies AzerothCore-style catalog/data code but does not prove live auth/world login, realmlist flow, or local server connectivity. | Must not promote any claim that WoWee is a verified playable AzerothCore client. Need explicit connection probe or code-level network path audit. |
| Custom catalog ingestion | GO-WITH-RISKS | Source excerpts show many Wowee Open catalog formats; tests cover open formats/DBC JSON/WOM; `asset_extract` exposes emit-json-dbc/emit-wom/emit-wob/emit-terrain. | Need minimal generated clean catalog loaded by WoWee/editor before phase can become implementation-ready. |
| Clean-data/distribution viability | GO-WITH-RISKS | Probes avoided proprietary data; open formats/generator path appear plausible. | Distribution must remain clean/original assets + generated metadata only; no extracted Blizzard assets. Legal/product review needed before public distribution. |

## Promotion recommendation
P1 should remain **in_progress** and **not Sentinel-approved**. The correct working recommendation is:

> Continue to P2/P3 preparation only under risk guardrails: WoWee is a promising open-format/catalog bridge, but live AzerothCore connectivity and minimal custom catalog loading remain unproven.

## Next safe actions
1. Rerun Sentinel review when subagent/session execution is stable, using this fallback review as input.
2. Add a minimal clean catalog ingestion probe.
3. Add a code-level or runtime-level local AzerothCore connectivity probe.
4. Keep all third-party binaries contained; no host execution.
