# MorphDeck WoWee Evidence Ledger

Every criterion must be recorded as Pass / Fail / Blocked with inspectable evidence.

| Phase | Criterion ID | Status | UTC Timestamp | Command / Action | Exit Code | Artifact Path | Artifact SHA-256 | Environment | Observed Result | Reviewer Verdict |
|---|---|---|---|---|---:|---|---|---|---|---|
| P0 | P0-E1 | Pass | 2026-07-10 | Create source-of-truth docs | 0 | `docs/morphdeck-wowee/` | pending aggregate | repo `/home/apocyz_runner/wow-game` | Tracking docs exist | pending Sentinel |
| P0 | P0-E2 | Pass | 2026-07-10 | Capture historical SpawnKit service state | 0 | `docs/morphdeck-wowee/evidence/P0/2026-07-10-p0-evidence.md` | `a694d7ee816863026d73286bd118e3d1947ff2822c3189ed7808b41223b689be` | Linux node | Historical SpawnKit outage evidence captured; canonical repo snapshot superseded by P0-E7 | pending Sentinel |
| P0 | P0-E3 | Pass | 2026-07-10 | Write continuity packet | 0 | `docs/morphdeck-wowee/evidence/P0/CONTINUITY_PACKET.md` | `4f97b443fa2f18a74741769cb903e862430de55ff5aca7b9de4aa190743c99b6` | repo docs | Fresh-agent handoff packet exists | pending Sentinel |
| P0 | P0-E4 | Blocked | 2026-07-10 | SpawnKit mission house creation | 7 | `docs/morphdeck-wowee/evidence/P0/2026-07-10-p0-evidence.md` | `a694d7ee816863026d73286bd118e3d1947ff2822c3189ed7808b41223b689be` | localhost | `:8765` not listening; repo-only fallback active | pending Sentinel |
| P1 | P1-E1 | Blocked | 2026-07-10 | Formal WoWee feasibility execution | n/a | `docs/morphdeck-wowee/evidence/P1/` | n/a | n/a | Blocked until P0 approved; preparatory audit only | pending Sentinel |

| P0 | P0-E5 | Pass | 2026-07-10 | Fresh-agent docs-only handoff/readback | 0 | `docs/morphdeck-wowee/evidence/P0/2026-07-10-handoff-readback.md` | `214e450f83fa7055896cf9beb41c44066066cc29100ae2b939b1571ec73821f6` | docs-only subagent | Readback succeeded and identified remediated gaps | pending Sentinel |

| P0 | P0-E6 | Pass | 2026-07-10 | Create canonical phase map and update support docs | 0 | `docs/morphdeck-wowee/PHASE_MAP.md` | `afe3843718c59a9ab91cf273c2e88d95299e469079db5761fa403c73b19a7ab7` | repo docs | Phase-doc ↔ canonical P1–P7 mapping made explicit | pending Sentinel |
| P0 | P0-E7 | Pass | 2026-07-10 | Capture consistent reviewer-time snapshot | 0 | `docs/morphdeck-wowee/evidence/P0/2026-07-10-reviewer-time-snapshot.md` | `d3b88d7ae5e58fe70df511c15fc238dfb66c4919f3a7f6d57a860942ae9abef0` | repo docs | Consistent HEAD/status snapshot linked from PROGRESS and continuity packet | pending Sentinel |
| P0 | P0-E8 | Pass | 2026-07-10 | Record exact first P1 source-audit command | 0 | `docs/morphdeck-wowee/evidence/P0/CONTINUITY_PACKET.md` | `4f97b443fa2f18a74741769cb903e862430de55ff5aca7b9de4aa190743c99b6` | repo docs | First P1 command and evidence path recorded | pending Sentinel |

| P0 | P0-E9 | Pass | 2026-07-10 | Sentinel P0 approval verification | 0 | `docs/morphdeck-wowee/SENTINEL_REVIEWS.md` | `44b03df925cee44e977fa9e9fcb79b4d54c6303d88be9979993aa9ecfcc23e11` | docs-only Sentinel review | `SR-2026-07-10-003` records `P0: APPROVED` | approved |

| P1 | P1-E1 | Pass | 2026-07-10 | `git ls-remote https://github.com/Kelsidavis/WoWee.git HEAD refs/heads/* refs/tags/*` | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ls-remote.log` | `ca47f2ca942a5f0c14e6033025fa9a20834b6eb3429de6f02224b7f43b51a147` | repo root `/home/apocyz_runner/wow-game` | Remote HEAD/master/tag refs captured; HEAD/master and v1.9.7-preview^{} resolve to c1f8e718... | pending Sentinel |

| P1 | P1-E2 | Blocked | 2026-07-10 | Fable audit deliverable verification | n/a | `docs/morphdeck-wowee/TOOLING_AUDIT.md` / `docs/morphdeck-wowee/PHASE_0_WOWEE_SPIKE.md` | pending | parent review | Subagent researched but final write was aborted; parent recovered preliminary notes; not a completed subagent deliverable | pending Sentinel |

| P1 | P1-E3 | Pass | 2026-07-10 | Capture host/toolchain inventory | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-host-toolchain-inventory.md` | `b0823ec007833ab460ed7696c3fcc179262e0b9f5ade61c58f023e3a209983ac` | repo root `/home/apocyz_runner/wow-game` | Host/toolchain inventory captured; SDL2 pkg-config/config missing evidence included | pending Sentinel |

| P1 | P1-E4 | Pass | 2026-07-10 | Preserve WoWee source excerpts | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-source-excerpts.md` | `dd230f5bfaef89056af14637705930fc884e28ecf95243b7edf15f3cf047d1aa` | repo root `/home/apocyz_runner/wow-game` | Source excerpts preserved from pinned c1f8e718 audit clone for manifest/custom_zones/SQL/open-format risks | pending Sentinel |

| P1 | P1-E5 | Pass | 2026-07-10 | Capture WoWee release metadata | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-metadata.json` | `a800bc88014666fd3e5300652fad52df03b18623c559c2ae9df30131c7c6cbb5` | repo root `/home/apocyz_runner/wow-game` | Latest release metadata and asset URLs captured via GitHub API | pending Sentinel |

| P1 | P1-E6 | Pass | 2026-07-10 | Hash WoWee Linux release archive without execution | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-sha256.txt` | `26706c025bf692b8404f13716fef66cc6b72aa688ff0cb892055321d8cfc8f26` | repo root `/home/apocyz_runner/wow-game` | Release archive downloaded temporarily, hashed, then removed; binary not executed or committed | pending Sentinel |

| P1 | P1-E7 | Pass | 2026-07-10 | List WoWee Linux release archive without execution | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-tar-listing.txt` | `d617b07031d6a16c4649e1ee3147c292d9f02351b26491ae7055f787ba7f84ed` | repo root `/home/apocyz_runner/wow-game` | Release archive contents listed; binary not executed or committed | pending Sentinel |

| P1 | P1-E8 | Pass | 2026-07-10 | Probe WoWee release in Alpine no-network container | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-contained-release-probe.log` | `f8e06ae2868b55f8d868d82f7357e94e1e3387ca72e774501dcc7b5026603ef4` | Docker disposable container | Alpine contained probe executed; result shows missing glibc/runtime deps, useful only as negative dependency evidence | pending Sentinel |

| P1 | P1-E9 | Pass | 2026-07-10 | Record contained runtime probe plan/Docker status | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-contained-runtime-probe.md` | `aa8ca7fd337f19dbce2e904c16aabf31602f39d88e9baf58e91f478f9b49df98` | Docker disposable container | Docker available; initial containment plan recorded | pending Sentinel |

| P1 | P1-E10 | Pass | 2026-07-10 | Probe WoWee release in Ubuntu 24.04 disposable container | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-contained-runtime-probe.log` | `5d8699958557b48ab4303e95a90ae1a13cd6aa827393f2d06ab55c69dc6e31f1` | Docker Ubuntu 24.04 container | `wowee` ldd clean after deps but headless Vulkan/window init fails; `asset_extract` missing libstorm.so.9 | pending Sentinel |

| P1 | P1-E11 | Pass | 2026-07-10 | Probe Ubuntu Vulkan/llvmpipe availability | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-ubuntu-vulkan-probe.log` | `9811c762b82aa876a9aa520ee0bc75664bf4609fe2b31c9f29dfa42d69b496bd` | Docker Ubuntu 24.04 disposable container | Ubuntu container has llvmpipe via `/usr/share/vulkan/icd.d/lvp_icd.json` | pending Sentinel |

| P1 | P1-E12 | Pass | 2026-07-10 | Probe WoWee release with Ubuntu/Xvfb/Lavapipe containment | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-lvp-contained-runtime-probe.log` | `7e6afb7c6f96fcbd8c5cd9675d5c1471fc7604418a0b389e908380934616b7eb` | Docker Ubuntu 24.04 disposable container | WoWee starts far enough to create shader/warden cache, but help/version/no-args time out; no manifest/no-data verdict reached | pending Sentinel |

| P1 | P1-E13 | Pass | 2026-07-10 | Probe WoWee release with explicit WOW_DATA_PATH variants | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-data-path-contained-probe.log` | `d54cf012612a855ca1fa0b852f09793ec406e2548dfd355daec8d4d358ac0250` | Docker Ubuntu 24.04 disposable container / source audit | WoWee initializes Vulkan/UI/audio in contained Ubuntu+Lavapipe; empty/min data show expansion warnings; bundled release Data loads expansion metadata; all runs time out in app loop | pending Sentinel |

| P1 | P1-E14 | Pass | 2026-07-10 | Source audit for CLI/data-path handling | 0 | `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-cli-data-source-audit.md` | `8ea77fc01983f467560f505065c8000ee2ddaeb07ca46ab3bae875f287f9a6a1` | Docker Ubuntu 24.04 disposable container / source audit | Source shows main ignores argc/argv, uses WOW_DATA_PATH env defaulting to ./Data, and AssetManager requires manifest.json for assets | pending Sentinel |
