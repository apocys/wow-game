# P2 implementation slice — Mote identity (Slime Form / Human Shape)

Date: 2026-07-21
Branch: apomac/stormbreak-arena
Step: REMAINING_EXECUTION_PLAN.json step_id 5 (Phase 2, P2.1–P2.6 implementation surface)

## What shipped

| Item | File | Notes |
|---|---|---|
| P2.1 frozen slime mapping | `modules/mod-morphdeck/src/morphdeck_form.h` | Display **358** (base creature 364 'Slime', `creature_template_model.sql:286`), scale 1.0. Frozen by test + static_assert. |
| P2.2 first-login Mote spawn | `modules/mod-morphdeck/src/morphdeck_mote.cpp` | `PLAYERHOOK_ON_FIRST_LOGIN`: persist Slime, teleport to the double-evidenced Northshire point (-8949.95, -132.49, 83.53, map 0), apply display. No character-creation UI change. |
| P2.3 server-owned Human Shape | `morphdeck_state.h` `SPELL_HUMAN_SHAPE_PLACEHOLDER = 28880` | Learned via core `learnSpell` → persists in `character_spell`. Placeholder pattern identical to accepted Wind Curl (6495). |
| P2.4 minimal early quest | `data/sql/db-world/2026_07_21_00_morphdeck_wardens_test.sql` | Quest 900001 'The Warden's Test', giver/ender Warden 900111 (npcflag 1→3), objective: kill Purrli 900001 (5 yd from birth point). Grant is module-owned (`OnPlayerCompleteQuest`), NOT a quest RewardSpell — client data cannot bypass it. |
| P2.5 form rules | `morphdeck_form.h` `EvaluateToggle` | Complete rule: death > combat > mount > unlock priority; Human requires server-persisted unlock; Slime return always authorized. Reapply on login / first login / resurrect / map change derives display from the persisted FLAG only — raw display ids never stored. |
| P2.6 toggle + feedback | `.morphdeck form` (`morphdeck_commands.cpp`) → `MorphDeck::ToggleForm` | Server-authoritative; every refusal maps 1:1 to a readable verdict line; success persists `active_form` then applies display. |

Persistence: existing `character_morphdeck_state.active_form` column (schema
2026_07_10_00, default 'Mote') — no schema change needed. Round-trip:
`SaveActiveForm`/`LoadActiveForm` store only the token; unknown/corrupt tokens
collapse to Slime (the always-authorized birth identity).

## Verification recorded here

- `MorphdeckFormTest.cpp` registered in `mod-morphdeck.cmake` (unit_tests target).
- The identical rule table compiled and executed as `static_assert`s against
  the real `src/common/Define.h`:
  `c++ -std=c++20 -I src/common -I modules/mod-morphdeck/src /tmp/morphdeck_form_static_check.cpp`
  → exit 0, **STATIC CHECKS PASS** (all 24 asserts). The toggle rule,
  spoof guard, lock priority, token round-trip and reapply derivation are
  compile-time proven; the GTest file re-states them for the CI target.

## Explicitly NOT closed by this slice (live gates still open)

Per step 5 `verify` these require a rebuilt worldserver + real WoWee clients:

- [ ] Two-client visual proof (fresh character appears as slime to self AND another client).
- [ ] N≥3 fresh-account runs, median first-spawn → Human-Shape-learn ≤ 10 min (MMO-AC-03).
- [ ] Live spoof-rejection capture; relog/map/death persistence captures.
- [ ] Focused/full test run on a build host; Sentinel Phase 2 PASS.

Phase 2 checkboxes in MORPHDECK_MMO_PROGRESS.md stay unticked until those land.
