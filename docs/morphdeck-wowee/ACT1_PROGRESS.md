# MorphDeck Act 1 — progress

Working state for the "real MMORPG quest flow" pass. Design source:
`ACT1_QUEST_PLAN.md`. Evidence rules: `MORPHDECK_MMO_PROGRESS.md` §4.

## Status board

| # | Item | State |
|---|---|---|
| 1 | Recon: module code, SQL inventory, live DB diff | DONE |
| 2 | Act 1 story/quest design (`ACT1_QUEST_PLAN.md`) | DONE |
| 3 | SQL: Arc 2 quests 900007–900011 + NPCs 900150–900152 | DONE |
| 4 | Module: absorb-only proxy credit (900008) + finale hook (900011) | DONE |
| 5 | Apply ALL module SQL to live DB (chain was missing live) | DONE |
| 6 | Rebuild worldserver, restart, verify | DONE |

## Live-DB gap found during recon (important)

The live `acore_world` did **not** contain the repo's quest chain — only a
stray `900002 The Lost Warden` variant and starter/ender rows pointing at
creature 900000, plus a spawn (guid 9000010) on a non-existent map 9000.
The Warden's Test (900001), Sky Nursery chain (900002–900006) and their NPCs
(900112–900115) existed in repo SQL but were never applied. Step 5 wiped the
stray rows and applied the full repo chain + Arc 2. NPC hub positions were
spread 6–15 yd apart (they were stacked on one point in repo SQL).

## File inventory (this pass)

- `docs/morphdeck-wowee/ACT1_QUEST_PLAN.md` — design (NEW)
- `modules/mod-morphdeck/data/sql/db-world/2026_07_23_00_morphdeck_act1_hunger_answers.sql` — Arc 2 (NEW)
- `modules/mod-morphdeck/src/morphdeck_act1.h` / `.cpp` — proxy credit constants + finale (NEW)
- `modules/mod-morphdeck/src/morphdeck_creatures.cpp` — absorb → proxy credit 900151 (EDIT)
- `modules/mod-morphdeck/src/mod_morphdeck_loader.cpp` — register Act 1 scripts (EDIT)

## Verification log

- [x] All 11 quests present in `quest_template` (900001–900011)
- [x] Starters/enders match the plan table exactly
- [x] PrevQuestID chain unbroken 900001→…→900011
- [x] NPCs 900112–900115, 900150–900152 templated; spawns present
      (nest/Sable/Forge/Alpha at hub; 4× Hungerling arc; 1× Hungermaw)
- [x] Stray rows removed (Lost Warden variant, map-9000 spawn)
- [x] Worldserver image rebuilt; module string evidence found in binary;
      server "ready", zero load errors after cleanup
- [ ] In-game: fresh Mote runs 900001→900011 end-to-end (manual QA next)

## Notes

- 900008 "What You Keep" is the absorb-only teaching quest: proxy entry
  900151 is template-only and never spawned; credit fires exclusively from
  `TryAbsorb` via `RewardPlayerAndGroupAtEvent(900151)`. Kills grant nothing.
- Do NOT create a file named `progress.md` in this directory — the macOS
  case-insensitive filesystem collides it with `PROGRESS.md` (the factory
  mission doc) and clobbers one of them.
