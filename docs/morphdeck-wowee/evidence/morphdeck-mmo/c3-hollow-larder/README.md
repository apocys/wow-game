# C.3 — The Hollow Larder (900028 → 900030): no-command live run — PASS

**Date:** 2026-09-18 (run 4 = steps 1–4, run 4b = steps 5–8 resumed after a script fix)
**Character:** Apocys (guid 3, WOWEEQA2), level 2 Mote, continuing from the Act 1 state (900011 rewarded).
**Server:** Docker `ac-worldserver` with `mod-morphdeck` Larder build (`morphdeck_larder.{h,cpp}`,
SQL `2026_09_14_03` + `_04`). Private phase 32 on Deadmines (map 36), Larder Keeper 900155.
**Harness:** `scripts/morphdeck-wowee/gate-c3.sh` (full) + `gate-c3-resume.sh` (steps 5–8).
GM commands only in the RESET block; everything else is gossip/quest packets + the panel absorb wire.

## Beat → player action → server evidence

| # | Beat | Player action (no commands) | Evidence |
|---|------|-----------------------------|----------|
| 1 | Accept *Portion Control* + enter | Keeper gossip → accept 900028 → "Enter the Hollow Larder" | `QUEST DETAILS quest=900028 -> ACCEPT`; `NEW_WORLD map=36`; `900028 status=3 map 36 -16,-383` |
| 2 | Room 1 smallest-first | walk + weaken + Absorb Lilypad → Bunbelle → Purrli | 2× `the ward-lock hums — the next portion is larger.` then `portion complete. The pantry door unseals.`; `rooms=1` |
| 3 | Room 2 | Oteri → Faylix → Dewfawn | same 2 hums + unseal; `rooms=2` |
| 4 | Room 3 | Terrapin → Pandyre → Hootor | same; `rooms=3 status=1` (COMPLETE) |
| 5 | Turn in 900028, accept *The Fading Kits* | 7-hop walk back, Keeper gossip | `900028 rewarded=1 900029 status=3` |
| 6 | Grain vault: 3 kits | 4-hop walk, weaken + Absorb each kit | 2× `a kit, kept. She shields the others still.` then `the last kit is safe. The Broodmother turns from the nest — she will fight you now, and you may keep her.`; `kits=3`, `900029 status=1`. Each kit: `Bunbelle already lives in your deck; you draw another Pollen Puff.` (alias → collection stays 138) |
| 7 | Turn in 900029, accept *Broodmother Bunbelle*, fight her | Keeper, back to vault, Swoop + melee to ≤20 %, Absorb | `900029 rewarded=1 900030 status=3`; `TARGET WEAKENED hp=39/245`; player 102→45 HP (real fight); `Broodmother Bunbelle is preserved — … the Hunger was FED, course by course. Appeasement was the first wrong answer.`; `900030 status=1 hp=102 pollen=16` (was 9) |
| 8 | Turn in 900030, leave | Keeper gossip "Leave the Larder." | `QUEST COMPLETE`; `NEW_WORLD map=0 -8944,-140`; **`FINAL: 900028=1 900029=1 900030=1 map 0 deck=9`** |

Deck stays at 9 cards: every Larder creature aliases to an already-owned species (Bunbelle) or
its own card, fragments (Pollen Puff) grow instead — the 138-card collection is untouched.

## Defects found on the way (all fixed before this pass)
1. Deadmines `dungeon_access_template min_level=10` silently refused the teleport → 1 (`2026_09_14_03`).
2. Bunbelle 30 yd down the tunnel was never targeted: probe needs a `--goto` leg per creature (`absorb` now takes the spawn x,y,z).
3. Room 2–3 creatures answered "it still resists": neutral default-AI mobs leave combat the instant you stop hitting → Weakened mark cleared. All 8 Larder-only species → `NullCreatureAI`, `MovementType 0` (`2026_09_14_04`). Fading Kit HealthModifier 0.4 → 1.2 (a Swoop crit one-shot it before the 20 % window existed).
4. Run 4 step 5: the 270-yd straight leg back to the Keeper was dropped by movement validation → gossip HELLO fired from room 3, menu showed only "Leave". Fixed with `hops` chains (≤60 yd legs) for every Keeper/vault transit; `gate-c3-resume.sh` reran steps 5–8 from the proven room state.

## Files
- `gate-c3-run4-steps1-4-rooms.log`, `gate-c3-run4b-steps5-8-vault.log` — filtered gate output
- `absorbs.log` — every absorb verdict line (36 `MOTE CHAT` lines)
- `5-turnin-900028.log`, `7a-turnin-900029.log`, `7b-broodmother.log`, `8-turnin-900030-leave.log` — raw packet lines per turn-in / boss

## Not covered
- Party Pollen Puff bonus (rule unit-tested in `MorphdeckLarderTest.cpp`, needs a 2-client run — same gap as D.2).
- Real-client screenshot inside the Larder (probe-only run; the Larder uses vanilla Deadmines geometry already rendered by the client).
