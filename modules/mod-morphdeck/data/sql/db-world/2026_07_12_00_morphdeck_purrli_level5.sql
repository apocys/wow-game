-- MorphDeck P2: Purrli promoted to a proper killable level-5 creature.
-- Previous state (2026_07_10_01): level 1, HealthModifier 0.05 (near-critter).
-- New state: level 5, ~102 HP (classlevelstats class 1 level 5 basehp0 = 102),
-- plus two extra spawns around Northshire Abbey so the kill is reachable from
-- the human start location.

SET @PURRLI_ENTRY := 900001;
SET @PURRLI_GUID_A := 9000001; -- original abbey-front spawn
SET @PURRLI_GUID_B := 9000002; -- abbey side path
SET @PURRLI_GUID_C := 9000003; -- vineyard slope

-- Level/health/damage tuning: killable but harmless-ish.
UPDATE `creature_template` SET
  `minlevel` = 5,
  `maxlevel` = 5,
  `HealthModifier` = 1.0,
  `DamageModifier` = 0.5,
  `ExperienceModifier` = 1
WHERE `entry` = @PURRLI_ENTRY;

-- Refresh spawns (idempotent). 900001 is a stale guid from an earlier manual apply.
DELETE FROM `creature` WHERE `guid` IN (900001, @PURRLI_GUID_A, @PURRLI_GUID_B, @PURRLI_GUID_C);

INSERT INTO `creature` (
  `guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`,
  `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
  `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
  `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`
) VALUES
(@PURRLI_GUID_A, @PURRLI_ENTRY, 0, 12, 9, 1, 1, 0,
 -8949.95, -132.49, 83.53, 0.0, 60, 5,
 0, 102, 0, 1, 0, 0, 0,
 '', 12340, 0, 'MorphDeck P2 spawn A: Purrli / Wind Curl Cat (Northshire Abbey front)'),
(@PURRLI_GUID_B, @PURRLI_ENTRY, 0, 12, 9, 1, 1, 0,
 -8918.53, -136.21, 82.34, 2.4, 60, 5,
 0, 102, 0, 1, 0, 0, 0,
 '', 12340, 0, 'MorphDeck P2 spawn B: Purrli / Wind Curl Cat (Northshire side path)'),
(@PURRLI_GUID_C, @PURRLI_ENTRY, 0, 12, 9, 1, 1, 0,
 -8967.42, -158.88, 82.13, 1.1, 60, 8,
 0, 102, 0, 1, 0, 0, 0,
 '', 12340, 0, 'MorphDeck P2 spawn C: Purrli / Wind Curl Cat (vineyard slope)');
