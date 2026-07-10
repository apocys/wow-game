-- MorphDeck M3: Purrli world content foundation.
-- Reuse-first: Purrli starts as a small friendly cat using existing WotLK cat display IDs.

SET @PURRLI_ENTRY := 900001;
SET @PURRLI_GUID  := 9000001;

DELETE FROM `creature` WHERE `guid` = @PURRLI_GUID OR `id1` = @PURRLI_ENTRY;
DELETE FROM `creature_template_addon` WHERE `entry` = @PURRLI_ENTRY;
DELETE FROM `creature_template_model` WHERE `CreatureID` = @PURRLI_ENTRY;
DELETE FROM `creature_template` WHERE `entry` = @PURRLI_ENTRY;

INSERT INTO `creature_template` (
  `entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
  `name`, `subname`, `IconName`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`,
  `speed_walk`, `speed_run`, `speed_swim`, `speed_flight`, `detection_range`, `rank`, `dmgschool`,
  `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
  `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`, `pickpocketloot`,
  `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`, `MovementType`, `HoverHeight`,
  `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`, `RacialLeader`, `movementId`,
  `RegenHealth`, `CreatureImmunitiesId`, `flags_extra`, `ScriptName`, `VerifiedBuild`
) VALUES (
  @PURRLI_ENTRY, 0, 0, 0, 0, 0,
  'Purrli', 'Wind Curl Cat', NULL, 0, 1, 1, 0, 188, 0,
  1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
  0.25, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 0, 8, 0, 0, 0,
  0, 0, 0, 0, 0, '', 1, 1,
  0.05, 1, 1, 1, 0, 0,
  1, 0, 0, '', 12340
);

-- Existing cat displays from AzerothCore base:
-- 5555/5556/5585/5586 are reused by creature 6368 Cat.
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(@PURRLI_ENTRY, 0, 5555, 0.75, 0.50, 12340),
(@PURRLI_ENTRY, 1, 5556, 0.75, 0.30, 12340),
(@PURRLI_ENTRY, 2, 5585, 0.75, 0.20, 12340);

-- Placeholder for future blue/wind visual aura. Keep empty until we choose a verified spell visual.
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(@PURRLI_ENTRY, 0, 0, 0, 1, 0, 0, NULL);

-- Test spawn near Northshire Abbey / Elwynn for easy GM/local validation.
-- Killing this entry triggers MorphDeck Purrli bonding via mod-morphdeck.
INSERT INTO `creature` (
  `guid`, `id1`, `id2`, `id3`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`,
  `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
  `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
  `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`
) VALUES (
  @PURRLI_GUID, @PURRLI_ENTRY, 0, 0, 0, 12, 87, 1, 1, 0,
  -8949.95, -132.49, 83.53, 0.0, 60, 5,
  0, 8, 0, 1, 0, 0, 0,
  '', 12340, 0, 'MorphDeck M3 test spawn: Purrli / Wind Curl Cat'
);
