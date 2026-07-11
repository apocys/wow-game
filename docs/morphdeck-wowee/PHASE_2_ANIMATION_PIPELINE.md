# PHASE_2_ANIMATION_PIPELINE

Canonical mapping: **P4 — Animation pipeline**.

Status source: `PROGRESS.md` section `P4 — Animation pipeline`.

Phase map: `PHASE_MAP.md`.

## Animation naming convention

MorphDeck clean actions use uppercase `MD_` names with semantic verbs:

- Creature-local actions: `MD_IDLE_LOOP`, `MD_WALK_LOOP`, `MD_POUNCE_START`, `MD_POUNCE_LAND`.
- Humanoid/NPC actions: `MD_HUMANOID_IDLE_LOOP`, future `MD_HUMANOID_WALK_LOOP`, etc.
- Looping clips end in `_LOOP`; transition clips use `_START`, `_LAND`, `_END`, or another event suffix.

## Evaluated paths

- Humanoid/NPC path: documented and represented by deterministic placeholder `MD_HUMANOID_IDLE_LOOP` in `dist/animations/purrli_clean_sample.actions.json`. External Mixamo/Rokoko paths remain reference-only because license/runtime complexity is not needed for the clean sample gate.
- Creature/Purrli path: implemented by procedural original actions for idle, walk, pounce start, and pounce land.
- Procedural placeholder path: implemented by `scripts/morphdeck-wowee/build_animations.py`.

## Preview artifact

- `dist/previews/purrli_clean_sample_animation.svg`.
