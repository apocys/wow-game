# C.1 — Sky Nursery opening chain, zero chat commands (2026-09-13)

**Verdict: PASS** — quests 900002 → 900006 played end to end through real walking, gossip and
questgiver packets, one probe session per beat, continuing from the Gate B state.

| Beat | Player-equivalent action | Evidence |
|---|---|---|
| 900002 The Fading Nest | accept at Warden; walk 26 yd; "Inspect the fading nest." gossip | `1.log`, `2.log`: status 3 → 1 (complete) |
| 900003 Herald of Hunger | turn in 900002 at Warden, accept, walk 33 yd to Sable, turn in | `3.log`, `4.log` |
| 900004 The First Forge | accept at Sable, walk to the Forge Warden, turn in → "the forge is awake…" | `4.log`, `5.log` |
| 900005 The Sky-Nest Alpha | accept; 4-hop journey (~215 yd) to the cat nest; melee + **Wind Curl (2973)** casts; alpha 95 → 0 HP; player 72 → 60 | `gate-c1b-run7.log`, `6b.log` |
| 900006 The First Fall | hop back, turn in 900005 at the Forge Warden, accept, turn in at the Warden → island-falls line | `7a.log`, `7b.log` |

Final: `900005 rewarded=1 900006 rewarded=1`.

## Content fixes found on the way (all committed)
- Nest / Sable / Forge Warden stood on one 5-yd spot at spawn → spread 20–33 yd along the abbey approach (`2026_09_13_05`).
- Sky-Nest Alpha stood at the spawn → guards the cat nest 215 yd away (`2026_09_13_04`).
- Alpha 215 HP was a wall; then, with no `AIName`, it stutter-stepped 15–20 yd and evade-healed — unkillable by a Mote across 3 runs → ~95 HP / 0.6 dmg, holds position, **SmartAI** (`2026_09_13_06`, `_07`).
  Note: empty `AIName` is the core default (faction-driven Aggressor/Reactor AI) and is what the
  126 roster creatures use; the alpha's bug was neutral-faction + 5-yd wander making it leash. Purrli
  is deliberately `NullCreatureAI` (never fights back — tutorial target).

## Probe (client repo `tools/world_entry_probe`)
`--goto X,Y,Z` run-speed hops (server rejects > ~60 yd straight legs), walk-to before melee/gossip,
re-approach on `SMSG_MONSTER_MOVE`, `--cast SPELL` at cooldown cadence, quest-item gossip parsing.

## Reproduce
`bash scripts/morphdeck-wowee/gate-c1.sh` (beats 1–5) then `gate-c1b.sh` (alpha + turn-ins). ~25 min total with logout drains.
