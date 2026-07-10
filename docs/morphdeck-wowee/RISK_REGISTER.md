# MorphDeck WoWee Clean Asset/Data Factory — RISK REGISTER

| ID | Risk | Probability | Impact | Mitigation | Owner | Status |
|---|---|---:|---:|---|---|---|
| R1 | WoWee README claims exceed actual usable tooling | Medium | High | Timeboxed build/custom-data spike; Sentinel review | Sycopa + ApoMac | open |
| R2 | WoWee still depends on Blizzard data for practical world rendering | High | High | Separate local-only vs clean-data tracks; no commercial assumptions | Sycopa | open |
| R3 | Custom data/catalog format undocumented | Medium | High | Source audit; inspect editor/tools; build minimal Purrli object first | ApoMac/Fable | open |
| R4 | Asset/animation pipeline becomes manual Blender work | Medium | Medium | Blender CLI/MCP audit; procedural placeholders; strict repeatability criteria | Sycopa | open |
| R5 | AzerothCore schema drift breaks generated SQL | High | Medium | Schema-aware generator; verify queries; lessons from `creature.id1` failure | Sycopa | open |
| R6 | Lower-intelligence models lose project context | Medium | High | File-based truth, small tasks, acceptance commands, decision log | Sycopa | open |
| R7 | Licensing contamination from asset packs | Medium | High | Asset manifest with license/source/hash; prefer CC0; audit before use | Sycopa + ApoMac | open |
| R8 | SpawnKit mission house unavailable | Medium | Low | Use repo files as source of truth; retry mission API later | Sycopa | open |
| R9 | A phase is promoted on ambiguous, transient, or self-reported evidence | High | High | Per-criterion evidence ledger with command, UTC time, exit code, artifact path/hash, observed result, environment, and Sentinel artifact verification | Sycopa | open |
| R10 | “Clean/open” route silently requires proprietary Blizzard assets/data or unverified derivatives | High | Critical | Minimal-runtime provenance matrix; asset/dependency quarantine; hard NO-GO for clean/distributable claim when a required input lacks documented rights | Sycopa + ApoMac | open |
| R11 | Catalog generator output is syntactically plausible but ignored, replaced by fallback data, or incompatible at runtime | High | High | Unique fixture plus parser/schema path, load log/runtime observation, deliberate invalid-fixture rejection test, and no-fallback proof | Sycopa | open |
| R12 | Context loss or downgrade causes unsafe resumption from stale/contradictory documents | Medium | High | Versioned continuity packet and fresh-agent docs-only handoff/readback at P0 and every phase promotion | Sycopa | open |
| R13 | WoWee feasibility becomes sunk-cost work after failed build, connection, or clean-data proof | Medium | High | Predeclare P1 timebox and claim-level NO-GO triggers; log fallback decision and preserve audit evidence | Sycopa | open |
