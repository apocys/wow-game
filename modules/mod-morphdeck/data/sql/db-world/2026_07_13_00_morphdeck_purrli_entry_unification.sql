-- MorphDeck Purrli canonical entry unification.
-- Supersedes the early prototype entry/guid 900001/9000001 with canonical 910001.
-- The generated clean-content SQL below remains the source-aligned runtime candidate.

SET @OLD_PURRLI_ENTRY := 900001;
SET @OLD_PURRLI_GUID := 9000001;
SET @old_creature_id_column := (
  SELECT CASE WHEN COUNT(*) > 0 THEN 'id1' ELSE 'id' END
  FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME='creature' AND COLUMN_NAME='id1'
);
SET @delete_old_creature := CONCAT('DELETE FROM `creature` WHERE `guid`=? OR `', @old_creature_id_column, '`=?');
PREPARE delete_old_stmt FROM @delete_old_creature;
EXECUTE delete_old_stmt USING @OLD_PURRLI_GUID, @OLD_PURRLI_ENTRY;
DEALLOCATE PREPARE delete_old_stmt;
DELETE FROM `creature_template_addon` WHERE `entry`=@OLD_PURRLI_ENTRY;
DELETE FROM `creature_template_model` WHERE `CreatureID`=@OLD_PURRLI_ENTRY;
DELETE FROM `creature_template` WHERE `entry`=@OLD_PURRLI_ENTRY;

-- MorphDeck clean/original Purrli AzerothCore SQL candidate.
-- Idempotent and schema-drift aware for creature_template model columns.
SET @ENTRY := 910001;
SET @MODEL := 910001;
SET @ACORE_DISPLAY_ID := 5555;
SET @GUID := 910001;

-- creature.id vs creature.id1/id2/id3 drift: choose at import time using information_schema.
SET @creature_id_column := (
  SELECT CASE WHEN COUNT(*) > 0 THEN 'id1' ELSE 'id' END
  FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME='creature' AND COLUMN_NAME='id1'
);
SET @delete_creature := CONCAT('DELETE FROM `creature` WHERE `guid`=? OR `', @creature_id_column, '`=?');
PREPARE delete_stmt FROM @delete_creature;
EXECUTE delete_stmt USING @GUID, @ENTRY;
DEALLOCATE PREPARE delete_stmt;
DELETE FROM `creature_template_addon` WHERE `entry`=@ENTRY;
DELETE FROM `creature_template_model` WHERE `CreatureID`=@ENTRY;
DELETE FROM `creature_template` WHERE `entry`=@ENTRY;
-- Keep @MODEL as the clean catalog model id. AzerothCore runtime uses a verified in-client cat display id.
DELETE FROM `creature_template_model` WHERE `CreatureID`=@ENTRY;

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
  @ENTRY, 0, 0, 0, 0, 0,
  'Purrli', 'MorphDeck Clean Sample', NULL, 0, 5, 5, 0, 35, 0,
  1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
  0.25, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 0, 1, 0, 0, 0,
  0, 0, 0, 0, 0, '', 1, 1,
  1, 1, 1, 1, 0, 0,
  1, 0, 0, '', 0
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(@ENTRY, 0, @ACORE_DISPLAY_ID, 0.7, 1.0, 0);

INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(@ENTRY, 0, 0, 0, 1, 0, 0, NULL);

SET @insert_creature := IF(@creature_id_column='id1',
  'INSERT INTO `creature` (`guid`,`id1`,`id2`,`id3`,`map`,`zoneId`,`areaId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES (?, ?, 0, 0, ?, ?, 0, ?, ?, ?, ?, 300, 3, 1)',
  'INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES (?, ?, ?, ?, 0, ?, ?, ?, ?, 300, 3, 1)'
);
PREPARE stmt FROM @insert_creature;
SET @map := 0; SET @zone := 12; SET @x := -8949.95; SET @y := -132.493; SET @z := 83.5312; SET @o := 0.0;
EXECUTE stmt USING @GUID, @ENTRY, @map, @zone, @x, @y, @z, @o;
DEALLOCATE PREPARE stmt;
