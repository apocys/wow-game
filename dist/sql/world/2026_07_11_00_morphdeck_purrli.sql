-- MorphDeck clean/original Purrli AzerothCore SQL candidate.
-- Idempotent and schema-drift aware for creature_template model columns.
SET @ENTRY := 910001;
SET @MODEL := 910001;
SET @GUID := 910001;

DELETE FROM `creature` WHERE `guid`=@GUID OR `id1`=@ENTRY OR `id`=@ENTRY;
DELETE FROM `creature_template` WHERE `entry`=@ENTRY;
DELETE FROM `creature_model_info` WHERE `DisplayID`=@MODEL;

INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `Gender`, `DisplayID_Other_Gender`) VALUES
(@MODEL, 0.45, 0.75, 2, 0);

INSERT INTO `creature_template` (`entry`, `name`, `subname`, `minlevel`, `maxlevel`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `unit_class`, `unit_flags`, `type`, `type_flags`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`, `AIName`, `ScriptName`, `VerifiedBuild`) VALUES
(@ENTRY, 'Purrli', 'MorphDeck Clean Sample', 5, 5, 35, 0, 1.0, 1.14286, 0.7, 1, 0, 1, 0, 1, 1, 1, 1, 1, '', '', 0);

-- creature.id vs creature.id1/id2/id3 drift: choose at import time using information_schema.
SET @creature_id_column := (
  SELECT CASE WHEN COUNT(*) > 0 THEN 'id1' ELSE 'id' END
  FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME='creature' AND COLUMN_NAME='id1'
);
SET @insert_creature := IF(@creature_id_column='id1',
  'INSERT INTO `creature` (`guid`,`id1`,`id2`,`id3`,`map`,`zoneId`,`areaId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES (?, ?, 0, 0, ?, ?, 0, ?, ?, ?, ?, 300, 3, 1)',
  'INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES (?, ?, ?, ?, 0, ?, ?, ?, ?, 300, 3, 1)'
);
PREPARE stmt FROM @insert_creature;
SET @map := 0; SET @zone := 12; SET @x := -8949.95; SET @y := -132.493; SET @z := 83.5312; SET @o := 0.0;
EXECUTE stmt USING @GUID, @ENTRY, @map, @zone, @x, @y, @z, @o;
DEALLOCATE PREPARE stmt;
