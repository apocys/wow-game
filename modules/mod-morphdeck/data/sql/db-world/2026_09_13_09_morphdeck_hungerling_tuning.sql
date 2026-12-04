-- MorphDeck C.2 — Hungerlings: a level-2 Mote must be able to take them one at a time.
--
-- Live finding 2026-09-13 (wolf field): with the four spawned 8-12 yd apart the pull chained
-- (plus a Diseased Wolf); credit 3/4, player 77 -> 0. Spread the pack to ~25 yd spacing so a
-- careful player pulls one, and halve their bite: DamageModifier 0.5 -> 0.3 (they are the
-- swarm, the Hungermaw is the threat). Respawn 45 s so "kill 4" never stalls on a 60 s wait.
UPDATE `creature_template` SET `DamageModifier` = 0.3 WHERE `entry` = 900150;
UPDATE `creature` SET `position_x` = -8835, `position_y` = -112, `position_z` = 82.5, `spawntimesecs` = 45, `wander_distance` = 3 WHERE `guid` = 9000050;
UPDATE `creature` SET `position_x` = -8812, `position_y` = -131, `position_z` = 82.0, `spawntimesecs` = 45, `wander_distance` = 3 WHERE `guid` = 9000051;
UPDATE `creature` SET `position_x` = -8840, `position_y` = -148, `position_z` = 81.5, `spawntimesecs` = 45, `wander_distance` = 3 WHERE `guid` = 9000052;
UPDATE `creature` SET `position_x` = -8790, `position_y` = -110, `position_z` = 84.0, `spawntimesecs` = 45, `wander_distance` = 3 WHERE `guid` = 9000053;
