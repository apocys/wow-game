# Session Handoff — P8.7 Collection Milestones (titles + unlock quests)

Written at end of session so a fresh session can resume with zero re-discovery.
Status: **DEPLOYED & VERIFIED** (worldserver rebuilt, SQL applied, 0 load errors). Not yet git-committed.

## What P8.7 is

Collect-them-all milestone system: crossing card-count thresholds grants a title
instantly + unlocks a new story quest at an existing NPC. Retroactive on login.
No client patch — reuses existing CharTitles.dbc entries and core PrevQuestID gating.

| Cards | Title (CharTitles.dbc id) | Marker quest (invisible) | Unlock quest (visible) | Quest giver |
|---|---|---|---|---|
| 12  | the Seeker (81)     | 900020 | 900021 "A Dozen Shapes"      | Sable the Gaunt |
| 50  | the Patient (172)   | 900022 | 900023 "Fifty Lives Carried" | Forge Warden |
| 100 | Loremaster (125)    | 900024 | 900025 "A Hundred Echoes"    | Sable the Gaunt |
| 138 | the Immortal (141)  | 900026 | 900027 "The Deck Entire"     | Stormbreak Warden (900112+) |

Full deck = 138 (`Creatures::RosterSize`).

## Mechanism

- `MorphDeck::Milestones::Evaluate(Player*)` — idempotent; for each threshold ≤ cardCount:
  grants title via `sCharTitlesStore.LookupEntry()`, marks invisible marker quest rewarded
  (`IsQuestRewarded` guard = idempotency), announces in chat, refreshes "!" via quest-giver
  status multiple query (no relog needed).
- Unlock quests gate on markers with native `PrevQuestID` → availability + persistence is
  core-owned, same stance as Phase 3 chain.
- Call sites for Evaluate():
  - `morphdeck_creatures.cpp` `TryAbsorb()` (~line 220-234) after `Absorb::Verdict::GrantCard`
  - `morphdeck_player.cpp` login hook (retroactive catch-up)
  - `morphdeck_player.cpp` after Purrli bond (`Evaluate(killer)`)

## Files touched this session (all under modules/mod-morphdeck/ unless noted)

- `src/morphdeck_milestones.h` — NEW. Frozen threshold/title/quest table, header-only contract.
- `src/morphdeck_milestones.cpp` — NEW. Evaluate() impl. Includes WorldPacket.h/WorldSession.h.
- `src/morphdeck_state.h` — PlayerSummary contract (`uint32 cardCount`), `GrantCardAndFragment()`, `LoadSummary()`.
- `src/morphdeck_creatures.cpp` — Evaluate() call in TryAbsorb + includes.
- `src/morphdeck_player.cpp` — Evaluate() on login + Purrli bond + includes.
- `src/stormbreak/stormbreak_phase_a.cpp` — Warden gossip fix: `if (creature->IsQuestGiver()) player->PrepareQuestMenu(creature->GetGUID());` BEFORE scripted actions (menu-suppression bug fix, NPCs 900112+).
- `data/sql/db-world/2026_07_26_05_morphdeck_collection_milestones.sql` — NEW. 4 marker + 4 unlock quests (900020-900027), PrevQuestID gating.
- `data/sql/db-world/2026_07_26_02_morphdeck_declutter_start.sql` — earlier this session: removed 11-creature demo circle + ~35 roster wildlife within 200yd of spawn (factory-reset start).
- `tests/MorphdeckMilestonesTest.cpp` — NEW. 4 tests incl. `TableIsAscendingAndEndsAtFullDeck`.

## Deployment state

- `docker compose build ac-worldserver` succeeded; `docker compose up -d ac-worldserver` running.
- Milestones SQL applied to `acore_world` — 8 quests verified loaded, zero errors in logs.
- Services: `ac-database`, `ac-worldserver` (docker compose, data under `./env/dist/...`).

## Known pitfalls (do not regress)

- Scripted gossip NPCs MUST call `PrepareQuestMenu()` before appending scripted menu items,
  else quest menu is suppressed. Sable/Forge Warden are npcflag 3 unscripted → immune.
- Titles need no client patch only because we reuse existing DBC entries (81/172/125/141
  verified against live DBC).

## Next steps (not started)

1. `git add` + commit the P8.7 work (16 modified + new files, see `git status` in module).
2. In-game playtest: fresh login → retroactive Evaluate on existing deck; absorb to cross 12 → verify title + Sable "!".
3. Optional: run `python apps/codestyle/codestyle-cpp.py` before commit (repo CI rule).
