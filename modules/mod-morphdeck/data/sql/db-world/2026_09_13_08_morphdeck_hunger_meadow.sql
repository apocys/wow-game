-- MorphDeck C.2 — the Hungerling pack must not be inside Northshire Guard patrol range.
--
-- Live finding 2026-09-13, twice: at (-8896,-104) the abbey NPCs (faction 12) killed the
-- pack; at (-8975,-60) the patrolling Northshire Guards (1642, faction 11, level 65,
-- 35 yd) one-shot each Hungerling before the player landed a hit. 0/4 credit both times.
-- Faction 14 is correct for the Hunger (hostile to everything — it eats the world), so the
-- fix is PLACE, not faction: the pack takes the wolf field east of the abbey around
-- (-8815,-128), z 82 — vanilla Diseased Wolves spawn there at z 80.8-84.6 and no faction
-- 11/12 NPC stands within 45 yd. The Hungermaw Stalker waits 15 yd deeper in.
UPDATE `creature` SET `position_x` = -8818, `position_y` = -124, `position_z` = 82.0 WHERE `guid` = 9000050;
UPDATE `creature` SET `position_x` = -8812, `position_y` = -131, `position_z` = 82.0 WHERE `guid` = 9000051;
UPDATE `creature` SET `position_x` = -8822, `position_y` = -134, `position_z` = 82.0 WHERE `guid` = 9000052;
UPDATE `creature` SET `position_x` = -8810, `position_y` = -121, `position_z` = 82.0 WHERE `guid` = 9000053;
UPDATE `creature` SET `position_x` = -8800, `position_y` = -128, `position_z` = 83.0 WHERE `id` = 900152;
