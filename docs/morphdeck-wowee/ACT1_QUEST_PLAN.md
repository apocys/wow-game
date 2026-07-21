# MorphDeck Act 1 — "The Fading Sky" — Story & Quest Plan

Canon: the Hunger erases; Mote preserves. Act 1 teaches the whole loop
(weaken → absorb → keep) through an 11-quest chain at the Sky Nursery hub,
ending on the Stormbreak hook.

## Cast

| NPC | Entry | Role |
|---|---|---|
| Stormbreak Warden | 900111 | Hub questgiver; opens and closes the act |
| Fading Nest | 900112 | Gossip-inspect objective (the Hunger's mark) |
| Sable the Gaunt | 900113 | Herald of the Hunger; reluctant informant |
| Forge Warden | 900114 | First forge; folds essence into spells |
| Sky-Nest Alpha | 900115 | First real fight (Wind Curl matriarch) |
| Hungerling | 900150 | NEW hostile — corrupted slime, the Hunger's mockery of Mote |
| Essence Preserved | 900151 | NEW proxy credit entry (never spawned) — absorb-only quest credit |
| Hungermaw Stalker | 900152 | NEW mini-boss — the thing eating the nests |

## The chain (PrevQuestID-enforced, no skips)

**Arc 1 — Awakening (existing, quests 900001–900006)**
1. **900001 The Warden's Test** — face Purrli; earn Human Shape.
2. **900002 The Fading Nest** — inspect the nest; learn what erasure looks like.
3. **900003 Herald of Hunger** — meet Sable; hear the enemy's voice.
4. **900004 The First Forge** — forge beat; Wind Curl granted.
5. **900005 The Sky-Nest Alpha** — face the matriarch.
6. **900006 The First Fall** — an island loses color and falls; Act 2 seeded.

**Arc 2 — The Hunger Answers (NEW, quests 900007–900011)**
7. **900007 Hunger Made Flesh** (Warden → Warden) — the Hunger sends
   Hungerlings: slime like Mote, but hollow. Kill 4. *First hostile combat wave.*
8. **900008 What You Keep** (Warden → Warden) — the Warden demands proof of
   the better way: **preserve 3 creatures via Absorb** (kills grant nothing —
   proxy credit 900151 fires only on a successful absorb). *Teaches the core
   loop as a quest verb.*
9. **900009 The Gaunt's Bargain** (Warden → Sable) — Sable offers a trade:
   a name for a promise. Delivery quest; the moral hinge of the act.
10. **900010 The Hungermaw** (Sable → Sable) — Sable names the nest-eater.
    Kill the Hungermaw Stalker. *Mini-boss.*
11. **900011 Stormbreak's Call** (Sable → Warden) — the Warden reads the
    stalker's remnant: the Hunger is not many, it is one, and it is coming.
    Stormbreak is named. *Act 1 close, Act 2/battleground hook.*

## Rewards

- 900007–900010: scaling copper + quest XP (RewardXPDifficulty 1–2).
- 900011: larger money reward + module finale message (server-owned).
- All five new quests carry `quest_offer_reward.RewardText` turn-in dialogue.

## Credit model (no double-credit, party-correct)

- 900007 / 900010: native kill credit (group-aware, core-owned).
- 900008: **absorb-only** — `TryAbsorb` grants group-wide proxy credit
  `RewardPlayerAndGroupAtEvent(900151)` on success; death hooks grant nothing,
  so killing a creature can never advance the quest.
- 900009 / 900011: native delivery (ender IS the meeting).

## Reuse-first visuals (WoWee-proven displays only)

- Hungerling: display 358 (slime) @ 0.7, faction 14 — reads as corrupted Mote-kin.
- Hungermaw Stalker: display 1100 (wolf) @ 1.4, rank 1, faction 14.
- Essence Preserved 900151: template-only, never spawned.
- New spawns sit 15–25 yd from the double-evidenced hub point
  (-8949.95, -132.49, 83.53, map 0), same flat ground proven by the P4 circle.
