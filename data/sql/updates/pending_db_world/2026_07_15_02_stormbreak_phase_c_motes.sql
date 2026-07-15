-- Stormbreak Phase C Gate C5: summon-only passive Mending Mote reusing the verified base wolf model.
-- Non-attackable (unit_flags 2), friendly faction 35, no AI or script — picked up automatically by
-- the nearest wounded contestant (player or rival bot) within reach, mirroring the passive cache.
SET @MOTE := 900106;

DELETE FROM `creature_template_model` WHERE `CreatureID` = @MOTE;
DELETE FROM `creature_template` WHERE `entry` = @MOTE;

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
  @MOTE, 0, 0, 0, 0, 0, 'Mending Mote', 'Stormbreak Mote', NULL, 0, 80, 80, 2, 35, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 0, 0, 1.0, 2000, 2000, 1, 1, 1,
  2, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  1.0, 1, 1, 1, 0, 0, 1, 0, 0, '', 12340
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@MOTE, 0, 1141, 1.0, 1.0, 12340);
