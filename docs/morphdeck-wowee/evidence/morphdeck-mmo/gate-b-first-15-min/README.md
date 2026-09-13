# Gate B — first 15 minutes, zero chat commands (2026-09-13)

**Verdict: PASS** (run 3, `/tmp/gate-b.sh`, log `gate-b-run3.log`, screenshot `6-relog.png`).

Only wires used inside the run: gossip / questgiver packets (what a click sends) and the two
Mote-panel wires `.morphdeck absorb` / `.morphdeck form` (exactly what the panel buttons send).
GM commands were used only in the out-of-band RESET block.

| Step | Action (player-equivalent) | Server evidence |
|---|---|---|
| 1 | Talk to Stormbreak Warden → accept *The Warden's Test* | `QUEST DETAILS … -> ACCEPT`, status 3 (incomplete) |
| 2 | Walk to Purrli, white-hit to ≤20% (3/33), hold, press **Absorb** | "Purrli is preserved… Deck 0/138", card=1, essence=1, quest complete |
| 3 | Walk back, turn in | `OFFER_REWARD → QUEST_COMPLETE`, "Human Shape learned", rewarded=1 |
| 4 | Forge Warden → **Forge Wind Curl** | "Wind Curl is yours", recipe row (1 → spell 2973), essence 1→0 |
| 5 | Press **Shape** | "you gather yourself into Human Shape" |
| 6 | Relog | `active_form=Human`, `character_spell` has 2973, deck=1; screenshot: humanoid model on the ground |

## Content bugs found and fixed on the way
- Purrli was faction 7 / lvl 5 / 1.0 dmg; four faction-14 Hungerlings 15–20 yd from the Cradle: a level-1 Mote died in ~20 s at spawn. → `2026_09_13_02` (Purrli neutral lvl 2) + `2026_09_13_03` (pack moved 65 yd, deputy removed).
- Quest 900004 handed out a Sentry Totem placeholder that the core deleted on every login. → real forge (`morphdeck_forge.*`), realm config `ValidateSkillLearnedBySpells = 0`.
- Relog showed "Shape locked" in the client panel although unlocked → login restates the unlock line (`morphdeck_mote.cpp`), panel parses it.

## Known gaps (not blocking Gate B)
- The scripted run is a *probe*, not a human; two independent human runs are still the PRD Phase 6 gate.
- Spell-casting Wind Curl in combat is not exercised here (it is a stock Raptor Strike; action-bar drag is manual).

## Reproduce
```
bash /tmp/gate-b.sh          # ~9 min; needs the world up, WOWEEQA2 password reset (scripts/qa-login.sh)
```
