-- Stormbreak Phase A: one summon-only arena rival using a verified base wolf model.
SET @ENTRY := 900100;

DELETE FROM `creature_template_model` WHERE `CreatureID` = @ENTRY;
DELETE FROM `creature_template` WHERE `entry` = @ENTRY;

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
  @ENTRY, 0, 0, 0, 0, 0, 'Brin', 'Stormbreak Rival', NULL, 0, 80, 80, 2, 14, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 1, 0, 1.0, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  3.0, 1, 1, 1, 0, 0, 1, 0, 0, 'stormbreak_rival', 12340
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@ENTRY, 0, 1141, 1.0, 1.0, 12340);

-- Stormbreak boundary marker: visible, inert, untargetable summon-only storm pillars.
-- C17 (AC-11): the original display 11686 is the invisible-trigger model (CreatureDisplayInfo
-- row 11686 -> CreatureModelData 1731, empty texture) so the ring never actually rendered.
-- Display 5187 is the air-elemental vortex (model 591, Creature\AirElemental\AirElemental.mdx,
-- opacity 255) — a visible swirling wind pillar; DisplayScale 1.75 makes the ring readable
-- from across the arena.
SET @BOUNDARY := 900101;

DELETE FROM `creature_template_model` WHERE `CreatureID` = @BOUNDARY;
DELETE FROM `creature_template` WHERE `entry` = @BOUNDARY;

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
  @BOUNDARY, 0, 0, 0, 0, 0, 'Storm Boundary', '', NULL, 0, 1, 1, 2, 35, 0,
  1.0, 1.0, 1.0, 1.0, 0, 0, 0, 0, 2000, 2000, 1, 1, 1,
  33554434, 2048, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  1, 1, 1, 1, 0, 0, 0, 0, 0, '', 12340
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@BOUNDARY, 0, 5187, 1.75, 1.0, 12340);

-- Stormbreak Storm Wisp: fragile summon-only elemental consumed to rank up Gale Arc.
SET @WISP := 900102;

DELETE FROM `creature_template_model` WHERE `CreatureID` = @WISP;
DELETE FROM `creature_template` WHERE `entry` = @WISP;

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
  @WISP, 0, 0, 0, 0, 0, 'Storm Wisp', 'Stormbreak Wisp', NULL, 0, 80, 80, 2, 14, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 0, 0, 0.5, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  0.5, 1, 1, 1, 0, 0, 1, 0, 0, '', 12340
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@WISP, 0, 4449, 1.0, 1.0, 12340);
