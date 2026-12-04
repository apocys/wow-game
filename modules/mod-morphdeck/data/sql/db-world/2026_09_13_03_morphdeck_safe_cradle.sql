-- MorphDeck B.2 — the cradle must be safe for the first three minutes.
--
-- Live finding 2026-09-13 (probe: PLAYER HP 72 -> 62 -> 49 -> 33 -> 23 -> 5 -> 0,
-- attacker entry 900150): the four Hungerlings for Act 1 "Hunger Made Flesh"
-- (900007, six quests into the chain) were spawned 15-20 yd from the Cradle
-- Bloom at faction 14 (hostile, aggro on sight). A level-1 Mote is dead
-- before it can weaken Purrli. Deputy Willem (823, Stormwind guard faction)
-- also stands 6 yd from the spawn.
--
-- Fix: move the Hungerling pack ~65 yd toward the abbey road (still in Northshire,
-- reachable for 900007), and the Hungermaw (900152) with them. Remove the
-- vanilla deputy from the cradle — the Mote realm is factionless.
-- Ground proof: vanilla Northshire NPCs 152/190/1213 stand at z 82.0 around (-8900,-115).
UPDATE `creature` SET `position_x` = -8896, `position_y` = -98, `position_z` = 82.2 WHERE `guid` = 9000050;
UPDATE `creature` SET `position_x` = -8890, `position_y` = -104, `position_z` = 82.2 WHERE `guid` = 9000051;
UPDATE `creature` SET `position_x` = -8902, `position_y` = -104, `position_z` = 82.2 WHERE `guid` = 9000052;
UPDATE `creature` SET `position_x` = -8896, `position_y` = -110, `position_z` = 82.2 WHERE `guid` = 9000053;
UPDATE `creature` SET `position_x` = -8884, `position_y` = -98, `position_z` = 82.2 WHERE `id` = 900152;
DELETE FROM `creature` WHERE `id` = 823 AND `map` = 0 AND ABS(`position_x` - (-8948)) < 3 AND ABS(`position_y` - (-132)) < 3;
