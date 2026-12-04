# wow-game — MorphDeck × AzerothCore WotLK

This repo is the planning and implementation lane for porting MorphDeck's creature absorption / deck progression loop into an AzerothCore-based World of Warcraft WotLK server.


## Positioning

Important: the canonical/most advanced MorphDeck project remains `https://github.com/apocys/morphdeck`. This repo is the AzerothCore/WotLK adaptation track, one of three parallel game projects Kira/YI wants to compare. See `docs/project-positioning.md`.

## Current target

Build a custom AzerothCore module, not a forked core patch, that adds:

- creature absorption after eligible kills / quest beats,
- a persistent Morphdeck roster per character,
- fragment-based ability unlocks,
- NPC quest + forge loops,
- in-game feedback through spells, items, gossip, messages, and optional client addon/UI.

## Key documents

- `docs/attack-plan.md` — grounded plan from MorphDeck Godot + AzerothCore analysis.
- `docs/morphdeck-source-analysis.md` — what the current Godot prototype is actually doing.
- `docs/azerothcore-integration-analysis.md` — AzerothCore module hooks and recommended architecture.
- `docs/model-routing-evidence.md` — GPT-5.6 availability/routing evidence for OpenClaw/Jarvis/WatchTower.
- `design/morphdeck-azerothcore-data-model.md` — proposed server/database data model.
- `modules/mod-morphdeck/README.md` — first module skeleton/spec.
- `docs/morphdeck/macos-launch.md` — MacOS Docker/native launch commands for this AzerothCore track.
- `docs/morphdeck-wowee/STORMBREAK_IMPLEMENTATION_NOTE.md` — Stormbreak Arena vertical slice (original-IP survival arena inside WoWee); progress ledger in `docs/morphdeck-wowee/STORMBREAK_PROGRESS.md`.

## Recommendation

Start with a thin vertical slice in Elwynn/Durotar/Northrend test island using existing creature templates and spell visuals. Do not start by editing client DBC/MPQ assets. The server loop can be proven first with AzerothCore modules + SQL + addon-style UI later.


## AzerothCore base

This repository is now the AzerothCore/WotLK-based MorphDeck comparison track. The upstream engine base is `https://github.com/azerothcore/azerothcore-wotlk`; MorphDeck gameplay should live in `modules/mod-morphdeck/` and docs under `docs/morphdeck/`.

Visual direction matters: creature mobs should stay close to the cute/chibi collectible-card references Kira/YI provided, while reusing AzerothCore/WoW objects, spells, models, quests, items, gossip, SmartAI, and scripts wherever possible. See `docs/morphdeck/visual-style-and-reuse-plan.md`.
