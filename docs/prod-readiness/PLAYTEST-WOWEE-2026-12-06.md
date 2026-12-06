# MorphDeck playtest with a real-protocol client (WoWee), 2026-12-06

This report records an automated run of `PLAYTEST.md`. It is **not** the human H1 playtest. It ran every
applicable non-visual row over the real 3.3.5a (12340) protocol (D6 was not applicable, see below), using a headless driver built on the open-source
[WoWee](https://github.com/Kelsidavis/WoWee) client. Visual rows (models, ground placement, icons, tooltips,
item grey-out) still need a stock client and a human. RUNBOOK H1 stays open for those.

## Setup

- **Server:** an isolated Docker stack (`docker-compose.yml` + `deploy/docker-compose.prod.yml`), built from this
  branch, on a fresh character database. Auth and world ports were bound to 127.0.0.1.
- **Accounts:** two level-0 player accounts and one GM account (level 3).
- **Characters:** fresh characters per row. Alliance used humans in Northshire, Horde used orcs in the Valley of
  Trials: warriors for solo kills, warlocks with the Imp for pet kills.
- **Driver:** a headless target added to the WoWee checkout, which is not part of this repository. It does SRP6
  login, character create, chat commands, gossip, raw quest packets, melee, pet commands, looting and item use. It
  logs every received opcode.
- **GM use:** positioning, `.learn 688` (Summon Imp is a trainer spell), `.morphdeck status <name>` reads, and the
  GM-only rows, which ran on the GM account as the checklist requires: D5 (`.morphdeck reset <name>`) and the GM
  `grant` checks. Every player-side MorphDeck action (kills, pet kills, gossip, item use, player commands, D4) ran
  on level-0 accounts.

## Result

### First pass, commit d2fc655

- Sections A–E, both factions: every countable row passed.
- `n/a` rows:
  - Visual sub-checks and A2: need a human. The server-side proxies (display ids, positions) passed.
  - D6: there were no pre-M2 characters.
- Errors.log stayed empty, and there was no crash.
- E1/E2 recreated only the worldserver, to toggle `MORPHDECK_ENABLE`. Nothing was lost.

### Findings fixed on this branch afterwards

| Id | Severity | Finding | Fix |
|---|---|---|---|
| F1 | major | Purrli was a critter, so it got CritterAI. It fled for 7 s, evaded and reset to full HP. A level-1 character needed 1–3 min per kill, and a level-1 Imp never finished one. The first pass used a GM damage assist for Purrli kills. | `2026_12_09_00_morphdeck_purrli_combat.sql`: changes type to beast, sets `ReactorAI`, lowers DamageModifier to 0.25, and adds `NO_PLAYER_DAMAGE_REQ`. |
| F1b | high | Found by review. A pet-only kill cleared the tap (no player damage), so the owner got no bond. | The same file, via the `NO_PLAYER_DAMAGE_REQ` flag. |
| F3 | cosmetic | When a level-0 account typed `.morphdeck grant`/`reset`, the reply was `Character 'Grant' does not exist.` The command was still refused. | Bare `.morphdeck` takes no argument, so the core prints the sub-command list. |
| F2 | minor | A client that reconnects to a character still in the world skips `OnPlayerLogin`. A Wind Curl owed after a bags-full bond is therefore not reissued on that reconnect. | Documented in PLAYTEST B4. The bags-full message already sends the player to the Warden, and that path works. |
| F11 | doc | B1's walk-away description was optimistic. | PLAYTEST B1 rewritten. |

### Retest, working tree with the fixes, no GM assist

| Item | Alliance | Horde |
|---|---|---|
| B1 solo kill at level 1 (3 fresh characters each, plus a second kill) | pass, 38–49 s, no HP reset, ~22 damage taken | pass, 35–38 s, no HP reset, 16–20 damage taken |
| B2 owner hits, Imp finishes | pass | pass |
| B2 pet only (owner never attacks) | pass, owner bonded and got the Wind Curl | pass |
| Abandoned pull: stay, walk 40 yd, walk 80 yd, re-pull | pass: Purrli keeps fighting and evades only once the player is ~80 yd away; nothing stuck | pass |
| D4 level-0 `grant` / `reset` / `.morphdeck SomeName` | pass: sub-command list, nothing granted or reset | pass |
| Full regression (A–E, unassisted kills) | 100/0, E1 17/0, E2 5/0 | 100/0, E1 17/0, E2 5/0 |

Notes, all core behaviour and not bugs:

- Purrli now gives normal kill XP.
- A player who hits Purrli once and then idles next to it slowly loses HP.
- A non-GM `.save` right after login can be skipped by the core's save timer, so the DB is not a reliable
  immediate witness of the inventory. Logout always saves.

## What remains for H1 (human, stock client)

- Every visual check in `PLAYTEST.md`:
  - A2: creatures on the ground.
  - Displays and icons.
  - The Wind Curl tooltip and its 30 s grey-out.
  - The deck gossip layout.
- The client-side DBC/spell IDs flagged `VERIFY-CLIENT`.
