# P3 implementation slice — Sky Nursery opening quest chain (staged)

Date: 2026-07-21
Branch: apomac/stormbreak-arena
Step: REMAINING_EXECUTION_PLAN.json step_id 6 (Phase 3, P3.1–P3.5 staged implementation surface)

## What shipped

| Item | File | Notes |
|---|---|---|
| P3.1 chain model | `modules/mod-morphdeck/src/morphdeck_nursery.h` | Pure, header-only (Define.h-only, same pattern as `morphdeck_form.h`): quest ids 900002–900006, NPC ids 900112–900115, strict `PrevInChain` ordering, exact membership, single-scripted-objective credit model. |
| P3.1/P3.2 chain content | `data/sql/db-world/2026_07_21_01_morphdeck_sky_nursery_chain.sql` | Six ordered links opening from the Phase 2 Warden's Test (900001) via native `quest_template_addon.PrevQuestID`. Four new NPCs, all reuse-first: display 1141 (only runtime-proven humanoid) for Sable/Forge Warden, proven cat display 5585 @1.25 for the Alpha, frozen slime display 358 @0.5 for the nest. All spawns at the double-evidenced Northshire point; placement polish deferred to runtime QA exactly as the accepted Warden gate SQL did. |
| P3.4 credit + ordering | native + `morphdeck_nursery.cpp` | Ordering/persistence are core quest-log guarantees (PrevQuestID; no module state). The Fading Nest is the ONLY scripted objective — one gossip action grants per-player `KilledMonsterCredit(900112)`; core caps credit at the objective count (no over-credit), party members each inspect for independent credit. 900003/900004/900006 are native delivery quests (ender IS the meeting — no custom credit code exists to double-grant); 900005 is a native kill objective (group credit native). |
| P3.1 staged forge beat | `morphdeck_nursery.cpp` `OnPlayerCompleteQuest(900004)` | Server-owned Wind Curl placeholder grant (idempotent with Purrli bonding), same module-owned-grant pattern as the accepted Human Shape grant — no client-visible RewardSpell to bypass. Temporary until Phase 5 crafting replaces it. |
| P3.5 Act-1 payoff | `morphdeck_nursery.cpp` `OnPlayerCompleteQuest(900006)` | Island-falls beat + Act 2 hook as readable feedback. Visible island staging is Phase 7 polish. |
| Loader registration | `mod_morphdeck_loader.cpp` | `AddMorphdeckNurseryScripts()` wired in; `src/*.cpp` is module-globbed, no build change needed. |

## Verification recorded here

- `MorphdeckNurseryTest.cpp` registered in `mod-morphdeck.cmake` (unit_tests target):
  chain-id/SQL mirror, pinned-range collision guard, strict ordering, exact
  membership, single-gossip-credit model.
- The identical contract compiled and executed as `static_assert`s against the
  real `src/common/Define.h`:
  `c++ -std=c++20 -I src/common -I modules/mod-morphdeck/src /tmp/morphdeck_nursery_static_check.cpp`
  → exit 0, **STATIC CHECKS PASS (41 asserts)**.
- Core API names spot-verified against HEAD:
  `PLAYERHOOK_ON_PLAYER_COMPLETE_QUEST` (`PlayerScript.h:37`),
  `OnPlayerCompleteQuest(Player*, Quest const*)` (`PlayerScript.h:243`),
  `KilledMonsterCredit(uint32, ObjectGuid)` (`Player.h:1544`).
- SQL column lists verified against base schemas
  (`quest_template.sql`, `quest_template_addon.sql`) and against the accepted
  Phase 1/2 module SQL conventions (Warden gate, Warden's Test, Purrli world).
- Entry-range collision audit: 900112–900115 / guids 9000012–9000015 /
  quests 900002–900006 are free (only prior uses of 9000xx ids are the pinned
  sets guarded by StormbreakGateTest; quest ids share no namespace with
  creature ids — 900001-the-quest and 900001-Purrli coexist per Phase 2).

## Explicitly NOT closed by this slice (live gates still open)

Per step 6 `verify` these require a rebuilt worldserver + real WoWee clients:

- [ ] Full chain playthrough on a fresh character (900001 → 900006) with
      ordering enforced (later links invisible until predecessors complete).
- [ ] Relog persistence capture mid-chain (core quest log — expected native).
- [ ] Party credit capture at the nest (each member inspects independently;
      no double credit on repeat inspects).
- [ ] Focused/full test run on a build host; Sentinel Phase 3 PASS.

Phase 3 checkboxes in MORPHDECK_MMO_PROGRESS.md stay unticked until those land.
