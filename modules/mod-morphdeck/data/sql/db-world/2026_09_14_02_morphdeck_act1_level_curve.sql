-- MorphDeck Gate C — a level-1 Mote must be able to finish Act 1 without a wall.
--
-- Live finding 2026-09-14 (full fresh-character Gate C run, zero commands):
--  1. Sky-Nest Alpha (900115) at the cat nest: a level-1 Mote (72 HP, 2-3 dmg) lost twice
--     (72 -> 1 HP) before winning on the third try at 46/72 — and only once the stray Kobold
--     Vermin that shares the nest lawn had been pulled away. The nest sits inside the vanilla
--     Echo Ridge kobold camp: 11 base-DB kobolds/wolves within the 60x55 yd box around it,
--     one Kobold Vermin 3 yd from the alpha's spawn. We don't touch base-DB spawns, so the
--     fight itself is tuned: 95 -> ~78 HP (HealthModifier 0.9), 0.6 -> 0.45 dmg.
--  2. Quest XP: after all eleven Act 1 quests + ~10 kills the Mote was level 2 with 202 XP.
--     The Hungermaw (900010) and the Stalker were beaten at 1 HP at level 1. RewardXPDifficulty
--     raised so Act 1 lands the player at level 3-4, matching the QuestLevel curve.
UPDATE `creature_template` SET `HealthModifier` = 0.9, `DamageModifier` = 0.45 WHERE `entry` = 900115;
UPDATE `quest_template` SET `RewardXPDifficulty` = 4 WHERE `ID` IN (900001, 900002, 900003, 900004);
UPDATE `quest_template` SET `RewardXPDifficulty` = 5 WHERE `ID` IN (900005, 900006, 900007, 900008, 900009);
UPDATE `quest_template` SET `RewardXPDifficulty` = 6 WHERE `ID` IN (900010, 900011);
