-- Stormbreak Phase C: summon-only neutral PvE pack reusing the verified base wolf model.
-- Storm Marauder is the normal-rank grunt; Storm Warden is the elite anchor.
--
-- Faction 7 (Gate C4): neutral-but-attackable, no proximity/social aggro. Evidence from
-- factiontemplate_dbc row (ID,Faction,Flags,FactionGroup,FriendGroup,EnemyGroup,Enemies..,Friends..)
--   (7,7,0,0,0,0,0,0,0,0,0,0,0,0)
-- EnemyGroup=0 with an empty Enemies list => the pack is hostile to nobody, so it never
-- proximity-aggros; FriendGroup=0 with an empty Friends list => friendly to nobody, so
-- players read it as neutral (yellow) and can attack it; Flags=0 and no ally factions =>
-- no social/assist aggro. Confirmed in creature_template: the Advanced (24792) and
-- Grandmaster's (31144) Training Dummies use faction 7 — players attack them yet they
-- never aggro. This is NOT the friendly all-15 faction 35 (FriendGroup=1, Friend_1=31),
-- and it replaces the former hostile monster faction 14 (EnemyGroup=1 => aggros players).
SET @MARAUDER := 900103;

DELETE FROM `creature_template_model` WHERE `CreatureID` = @MARAUDER;
DELETE FROM `creature_template` WHERE `entry` = @MARAUDER;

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
  @MARAUDER, 0, 0, 0, 0, 0, 'Storm Marauder', 'Stormbreak Marauder', NULL, 0, 80, 80, 2, 7, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 0, 0, 1.0, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  1.0, 1, 1, 1, 0, 0, 1, 0, 0, 'stormbreak_rival', 12340
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@MARAUDER, 0, 1141, 1.0, 1.0, 12340);

-- Storm Warden: elite anchor of the pack — same verified model, larger scale.
SET @WARDEN := 900104;

DELETE FROM `creature_template_model` WHERE `CreatureID` = @WARDEN;
DELETE FROM `creature_template` WHERE `entry` = @WARDEN;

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
  @WARDEN, 0, 0, 0, 0, 0, 'Storm Warden', 'Stormbreak Warden', NULL, 0, 80, 80, 2, 7, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 1, 0, 1.5, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  3.0, 1, 1, 1, 0, 0, 1, 0, 0, 'stormbreak_rival', 12340
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@WARDEN, 0, 1141, 1.3, 1.0, 12340);
