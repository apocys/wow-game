-- MorphDeck Act 1 finale — "Hungermaw Den" (quests 900012–900014).
-- The den is Echo Ridge Mine's outer works: every spawn point below is an
-- exact base-DB Kobold Laborer coordinate (proven ground/Z), so nothing
-- floats. The Hunger has hollowed the mine; its brood pours out.
--
-- Chain: continues from Stormbreak's Call (900011).
--   900012 "Into the Den"      — Warden: slay 6 Hungermaw Broodlings.
--   900013 "The Broodmother"   — Warden: slay Mawmother Vexis (boss).
--   900014 "What the Den Kept" — return to the Warden; Act 1 closes.
-- All native kill credit — no module hooks needed for these three.

SET @BROODLING := 900153;
SET @MAWMOTHER := 900154;

SET @Q_DEN    := 900012;
SET @Q_BROOD  := 900013;
SET @Q_KEPT   := 900014;

SET @WARDEN := 900111;

-- ---------------------------------------------------------------------------
-- Creatures
-- ---------------------------------------------------------------------------

DELETE FROM `creature` WHERE `guid` BETWEEN 9000060 AND 9000072;
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (@BROODLING, @MAWMOTHER);
DELETE FROM `creature_template` WHERE `entry` IN (@BROODLING, @MAWMOTHER);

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
-- Hungermaw Broodling: den trash, small hostile slime (faction 14).
(@BROODLING, 0, 0, 0, 0, 0,
 'Hungermaw Broodling', 'Spawn of the Den', NULL, 0, 3, 4, 0, 14, 0,
 1.0, 1.14286, 1.0, 1.0, 14, 0, 0,
 0.6, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 4, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.8, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
-- Mawmother Vexis: den boss, rank 1, broodmother spider (display 2541 —
-- Mother Fang, base-DB evidenced).
(@MAWMOTHER, 0, 0, 0, 0, 0,
 'Mawmother Vexis', 'The Den''s Hunger', NULL, 0, 5, 5, 0, 14, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 1, 0,
 1.0, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 4, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 4.0, 1, 1.5, 1, 0, 0,
 1, 0, 0, '', 12340);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(@BROODLING, 0, 358,  0.60, 1.0, 12340),
(@MAWMOTHER, 0, 2541, 1.50, 1.0, 12340);

-- Spawns: exact base-DB Kobold Laborer points along the Echo Ridge approach
-- (shallow -> deep), boss at the deepest evidenced point.
INSERT INTO `creature` (
  `guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`,
  `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
  `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
  `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`
) VALUES
(9000060, @BROODLING, 0, 12, 88, 1, 1, 0, -8671.83, -123.34, 92.11, 4.0, 90, 5,
 0, 60, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Den: Broodling (900012)'),
(9000061, @BROODLING, 0, 12, 88, 1, 1, 0, -8654.91, -127.01, 89.66, 3.5, 90, 5,
 0, 60, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Den: Broodling (900012)'),
(9000062, @BROODLING, 0, 12, 88, 1, 1, 0, -8640.19, -143.56, 86.88, 3.0, 90, 5,
 0, 60, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Den: Broodling (900012)'),
(9000063, @BROODLING, 0, 12, 88, 1, 1, 0, -8632.33, -143.75, 86.38, 3.0, 90, 5,
 0, 60, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Den: Broodling (900012)'),
(9000064, @BROODLING, 0, 12, 88, 1, 1, 0, -8613.77, -152.98, 86.26, 2.8, 90, 5,
 0, 60, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Den: Broodling (900012)'),
(9000065, @BROODLING, 0, 12, 88, 1, 1, 0, -8610.92, -171.60, 85.79, 2.5, 90, 5,
 0, 60, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Den: Broodling (900012)'),
(9000066, @BROODLING, 0, 12, 88, 1, 1, 0, -8596.08, -173.87, 87.24, 2.5, 90, 5,
 0, 60, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Den: Broodling (900012)'),
(9000067, @BROODLING, 0, 12, 88, 1, 1, 0, -8582.82, -171.93, 91.15, 2.2, 90, 5,
 0, 60, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Den: Broodling (900012)'),
(9000068, @BROODLING, 0, 12, 88, 1, 1, 0, -8564.94, -203.70, 84.38, 2.0, 90, 5,
 0, 60, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Den: Broodling (900012)'),
(9000069, @BROODLING, 0, 12, 88, 1, 1, 0, -8559.72, -210.56, 84.41, 2.0, 90, 5,
 0, 60, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Den: Broodling (900012)'),
-- Boss at the deepest evidenced point, slow respawn, no wander.
(9000070, @MAWMOTHER, 0, 12, 88, 1, 1, 0, -8534.00, -199.00, 83.78, 2.6, 300, 0,
 0, 400, 0, 0, 0, 0, 0, '', 12340, 0, 'MorphDeck Den boss: Mawmother Vexis (900013)');

-- ---------------------------------------------------------------------------
-- Quests 900012–900014
-- ---------------------------------------------------------------------------

DELETE FROM `creature_queststarter` WHERE `quest` IN (@Q_DEN, @Q_BROOD, @Q_KEPT);
DELETE FROM `creature_questender`   WHERE `quest` IN (@Q_DEN, @Q_BROOD, @Q_KEPT);
DELETE FROM `quest_offer_reward`    WHERE `ID` IN (@Q_DEN, @Q_BROOD, @Q_KEPT);
DELETE FROM `quest_template_addon`  WHERE `ID` IN (@Q_DEN, @Q_BROOD, @Q_KEPT);
DELETE FROM `quest_template`        WHERE `ID` IN (@Q_DEN, @Q_BROOD, @Q_KEPT);

INSERT INTO `quest_template` (
  `ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`, `QuestInfoID`,
  `RewardXPDifficulty`, `RewardMoney`, `Flags`,
  `LogTitle`, `LogDescription`, `QuestDescription`, `QuestCompletionLog`,
  `RequiredNpcOrGo1`, `RequiredNpcOrGoCount1`,
  `ObjectiveText1`, `VerifiedBuild`
) VALUES
(@Q_DEN, 2, 4, 1, 12, 0,
 2, 200, 8,
 'Into the Den',
 'Slay 6 Hungermaw Broodlings on the Echo Ridge approach.',
 'The Stalker was one mouth, Mote. The Den is where the rest are grown. The miners fled Echo Ridge weeks ago — now we know what they fled FROM.$B$BThe approach crawls with broodlings: small, empty, hungry. Cut a path. I will not send you into the dark until the daylight is ours.',
 'Return to the Stormbreak Warden.',
 @BROODLING, 6,
 'Hungermaw Broodlings slain', 12340),
(@Q_BROOD, 2, 5, 1, 12, 0,
 2, 400, 8,
 'The Broodmother',
 'Slay Mawmother Vexis at the deep end of the Hungermaw Den.',
 'Every mouth in that den was grown in one womb. The kobolds called her a spider-god and left her offerings; the Hunger called her Vexis and left her a purpose.$B$BShe is at the deep end, past the broodlings you thinned. Kill the Mawmother, and the Den dies with her. This is the storm''s first true breaking, Mote — go.',
 'Return to the Stormbreak Warden.',
 @MAWMOTHER, 1,
 'Mawmother Vexis slain', 12340),
(@Q_KEPT, 2, 5, 1, 12, 0,
 2, 500, 8,
 'What the Den Kept',
 'Speak with the Stormbreak Warden at the Sky Nursery.',
 'It is done. Come home, Mote — the nursery still stands, and the sky is one mouth quieter.$B$BThere is something I must say to you, and it should be said under the open sky.',
 'Speak with the Stormbreak Warden.',
 0, 0,
 '', 12340);

INSERT INTO `quest_offer_reward` (`ID`, `RewardText`, `VerifiedBuild`) VALUES
(@Q_DEN,   'Daylight holds. You fight like something that knows exactly what it is protecting — because you are carrying all of it with you.', 12340),
(@Q_BROOD, 'The Den is silent. Vexis is unwritten — no. Not unwritten. ENDED. There is a difference, and you taught me it.', 12340),
(@Q_KEPT,  'When you fell out of the storm, you were a drop of hunger with a choice in it. Look at your deck, Mote. Every shape in it is a life the Hunger does not get. Act one of your story is over — and the sky itself is watching what you become next.', 12340);

-- Chain: continues from Stormbreak's Call (900011).
INSERT INTO `quest_template_addon` (`ID`, `MaxLevel`, `AllowableClasses`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`) VALUES
(@Q_DEN,   0, 0, 900011,   0, 0),
(@Q_BROOD, 0, 0, @Q_DEN,   0, 0),
(@Q_KEPT,  0, 0, @Q_BROOD, 0, 0);

INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(@WARDEN, @Q_DEN),
(@WARDEN, @Q_BROOD),
(@WARDEN, @Q_KEPT);

INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(@WARDEN, @Q_DEN),
(@WARDEN, @Q_BROOD),
(@WARDEN, @Q_KEPT);
