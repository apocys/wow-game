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
