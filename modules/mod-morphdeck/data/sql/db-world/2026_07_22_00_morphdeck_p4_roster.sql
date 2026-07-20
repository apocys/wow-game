-- MorphDeck Phase 4 (P4.2/P4.3): the first 12 curated creatures — world data.
--
-- Purrli (entry 900001, card 1) already lives in
-- 2026_07_10_01_morphdeck_purrli_world.sql; this file adds the remaining 11
-- roster creatures (entries 900116–900126, matching morphdeck_creatures.h,
-- RegistryVersion 1).
--
-- Reuse-first, zero new-asset risk — every display id is evidenced in the
-- base db_world dump (source entry noted per row):
--   * 1100  Faylix   (fox)      <- 2958  Prairie Wolf
--   * 328   Bunbelle (rabbit)   <- 721   Rabbit
--   * 10832 Hootor   (owl)      <- 1995  Strigid Owl
--   * 1244  Terrapin (turtle)   <- 5448  Tamed Turtle
--   * 1079  Aqualotl (axolotl)  <- 1028  Bluegill Muckdweller
--   * 654   Dewfawn  (deer)     <- 890   Fawn
--   * 10990 Pandyre  (red panda)<- 11325 Panda Cub
--   * 2428  Oteri    (otter)    <- 4408  (sea lion family)
--   * 6295  Lilypad  (frog)     <- 7549  Tree Frog
--   * 17574 Lumoth   (moth)     <- 16520 Vale Moth
--   * 26452 Pengi    (penguin)  <- 29726 Mr. Chilly
--
-- Behavior is native creature_template AI (P4.3): attackable (faction 188,
-- same as the Sky-Nest Alpha), low-level, soft-tuned (DamageModifier /
-- HealthModifier 0.5 like the alpha), MovementType 1 wander — aggro, leash
-- and respawn (spawntimesecs 120, matching Purrli) are core behavior; no
-- module AI code.
--
-- All spawns sit at the double-evidenced Northshire point
-- (-8949.95, -132.49, 83.53, map 0) with wander_distance 5–10 for natural
-- spread. Placement polish on observed live ground Z is deferred to runtime
-- QA, exactly as Phases 2–3 did; no unverified Z is guessed here.
--
-- The Weaken/Absorb loop itself is module runtime (morphdeck_creatures.cpp):
-- no lootid, no kill rewards here — death grants nothing by design.

SET @FAYLIX   := 900116;
SET @BUNBELLE := 900117;
SET @HOOTOR   := 900118;
SET @TERRAPIN := 900119;
SET @AQUALOTL := 900120;
SET @DEWFAWN  := 900121;
SET @PANDYRE  := 900122;
SET @OTERI    := 900123;
SET @LILYPAD  := 900124;
SET @LUMOTH   := 900125;
SET @PENGI    := 900126;

DELETE FROM `creature` WHERE `guid` BETWEEN 9000016 AND 9000026;
DELETE FROM `creature_template_model` WHERE `CreatureID` BETWEEN @FAYLIX AND @PENGI;
DELETE FROM `creature_template` WHERE `entry` BETWEEN @FAYLIX AND @PENGI;

INSERT INTO `creature_template` (
  `entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
  `name`, `subname`, `IconName`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`,
  `speed_walk`, `speed_run`, `speed_swim`, `speed_flight`, `detection_range`, `rank`, `dmgschool`,
  `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
  `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`, `pickpocketloot`,
  `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`, `MovementType`, `HoverHeight`,
  `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`, `RacialLeader`, `movementId`,
  `RegenHealth`, `CreatureImmunitiesId`, `flags_extra`, `ScriptName`, `VerifiedBuild`
) VALUES
(@FAYLIX, 0, 0, 0, 0, 0,
 'Faylix', 'Ember Wisp Fox', NULL, 0, 2, 3, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.5, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@BUNBELLE, 0, 0, 0, 0, 0,
 'Bunbelle', 'Pollen Puff Rabbit', NULL, 0, 1, 2, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.5, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@HOOTOR, 0, 0, 0, 0, 0,
 'Hootor', 'Dusk Feather Owl', NULL, 0, 2, 3, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.5, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@TERRAPIN, 0, 0, 0, 0, 0,
 'Terrapin', 'Root Shell Turtle', NULL, 0, 2, 3, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.8, 1, 1.5, 1, 0, 0,
 1, 0, 0, '', 12340),
(@AQUALOTL, 0, 0, 0, 0, 0,
 'Aqualotl', 'Dew Gill Axolotl', NULL, 0, 1, 2, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.5, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@DEWFAWN, 0, 0, 0, 0, 0,
 'Dewfawn', 'Dew Antler Deer', NULL, 0, 2, 3, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.5, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@PANDYRE, 0, 0, 0, 0, 0,
 'Pandyre', 'Ember Tail Red Panda', NULL, 0, 3, 4, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.6, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@OTERI, 0, 0, 0, 0, 0,
 'Oteri', 'River Curl Otter', NULL, 0, 2, 3, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.5, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@LILYPAD, 0, 0, 0, 0, 0,
 'Lilypad', 'Sky Hop Frog', NULL, 0, 1, 2, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.5, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@LUMOTH, 0, 0, 0, 0, 0,
 'Lumoth', 'Glow Dust Moth', NULL, 0, 2, 3, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.5, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@PENGI, 0, 0, 0, 0, 0,
 'Pengi', 'Frost Waddle Penguin', NULL, 0, 3, 4, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.6, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340);

-- Displays mirror morphdeck_creatures.h rows exactly (RegistryVersion 1).
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(@FAYLIX,   0, 1100,  0.80, 1.0, 12340),
(@BUNBELLE, 0, 328,   0.90, 1.0, 12340),
(@HOOTOR,   0, 10832, 0.90, 1.0, 12340),
(@TERRAPIN, 0, 1244,  0.90, 1.0, 12340),
(@AQUALOTL, 0, 1079,  0.80, 1.0, 12340),
(@DEWFAWN,  0, 654,   0.90, 1.0, 12340),
(@PANDYRE,  0, 10990, 0.90, 1.0, 12340),
(@OTERI,    0, 2428,  0.70, 1.0, 12340),
(@LILYPAD,  0, 6295,  0.90, 1.0, 12340),
(@LUMOTH,   0, 17574, 0.80, 1.0, 12340),
(@PENGI,    0, 26452, 0.90, 1.0, 12340);

-- Spawns at the double-evidenced point; wander gives natural spread from a
-- single proven coordinate (same convention as Purrli and the alpha).
INSERT INTO `creature` (
  `guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`,
  `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
  `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
  `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`
) VALUES
(9000016, @FAYLIX,   0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 0.0, 120, 8,  0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Faylix'),
(9000017, @BUNBELLE, 0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 0.5, 120, 8,  0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Bunbelle'),
(9000018, @HOOTOR,   0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 1.0, 120, 8,  0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Hootor'),
(9000019, @TERRAPIN, 0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 1.5, 120, 8,  0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Terrapin'),
(9000020, @AQUALOTL, 0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 2.0, 120, 8,  0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Aqualotl'),
(9000021, @DEWFAWN,  0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 2.5, 120, 8,  0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Dewfawn'),
(9000022, @PANDYRE,  0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 3.0, 120, 10, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Pandyre'),
(9000023, @OTERI,    0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 3.5, 120, 8,  0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Oteri'),
(9000024, @LILYPAD,  0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 4.0, 120, 8,  0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Lilypad'),
(9000025, @LUMOTH,   0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 4.5, 120, 10, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Lumoth'),
(9000026, @PENGI,    0, 12, 87, 1, 1, 0, -8949.95, -132.49, 83.53, 5.0, 120, 8,  0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck P4 Pengi');
