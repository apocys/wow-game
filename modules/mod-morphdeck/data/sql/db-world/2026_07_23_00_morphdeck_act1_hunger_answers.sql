-- MorphDeck Act 1 Arc 2 — "The Hunger Answers" (quests 900007–900011).
-- Design: docs/morphdeck-wowee/ACT1_QUEST_PLAN.md
--
-- Reuse-first: displays 358 (slime) and 1100 (fox/wolf family) are both
-- runtime-proven in the WoWee client. All spawns sit on the double-evidenced
-- hub ground (-8950,-132,83.53, map 0), offset 15–25 yd like the P4 circle.
--
-- Credit model:
--   900007 / 900010 — native kill credit (group-aware).
--   900008 — absorb-only: module fires RewardPlayerAndGroupAtEvent(900151)
--            from TryAbsorb; 900151 is template-only and never spawned, so
--            no kill can ever satisfy the objective.
--   900009 / 900011 — native delivery quests.

SET @HUNGERLING := 900150;
SET @PROXY      := 900151;
SET @HUNGERMAW  := 900152;

SET @Q_FLESH   := 900007;
SET @Q_KEEP    := 900008;
SET @Q_BARGAIN := 900009;
SET @Q_MAW     := 900010;
SET @Q_CALL    := 900011;

SET @WARDEN := 900111;
SET @SABLE  := 900113;

-- ---------------------------------------------------------------------------
-- Creatures
-- ---------------------------------------------------------------------------

DELETE FROM `creature` WHERE `guid` BETWEEN 9000050 AND 9000054;
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (@HUNGERLING, @PROXY, @HUNGERMAW);
DELETE FROM `creature_template` WHERE `entry` IN (@HUNGERLING, @PROXY, @HUNGERMAW);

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
-- Hungerling: hostile corrupted slime (faction 14), soft-tuned like the roster.
(@HUNGERLING, 0, 0, 0, 0, 0,
 'Hungerling', 'The Hunger''s Mockery', NULL, 0, 2, 3, 0, 14, 0,
 1.0, 1.14286, 1.0, 1.0, 14, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 4, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.6, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
-- Essence Preserved: proxy credit target, template-only, never spawned.
(@PROXY, 0, 0, 0, 0, 0,
 'Essence Preserved', NULL, NULL, 0, 1, 1, 0, 35, 0,
 1.0, 1.14286, 1.0, 1.0, 20, 0, 0,
 1.0, 2000, 2000, 1, 1, 1,
 768, 2048, 0, 0, 10, 0, 0, 0,
 0, 0, 0, 0, 0, '', 0, 1,
 1.0, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
-- Hungermaw Stalker: rank-1 mini-boss, the thing eating the nests.
(@HUNGERMAW, 0, 0, 0, 0, 0,
 'Hungermaw Stalker', 'Devourer of Nests', NULL, 0, 4, 4, 0, 14, 0,
 1.0, 1.14286, 1.0, 1.0, 16, 1, 0,
 0.7, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 4, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 1.5, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(@HUNGERLING, 0, 358,  0.70, 1.0, 12340),
(@PROXY,      0, 358,  0.30, 1.0, 12340),
(@HUNGERMAW,  0, 1100, 1.40, 1.0, 12340);

-- Spawns: 4 Hungerlings in a loose arc south of the hub, Hungermaw further out.
INSERT INTO `creature` (
  `guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`,
  `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
  `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
  `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`
) VALUES
(9000050, @HUNGERLING, 0, 12, 87, 1, 1, 0, -8965.0, -145.0, 83.53, 1.0, 60, 5,
 0, 30, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Act1: Hungerling (900007)'),
(9000051, @HUNGERLING, 0, 12, 87, 1, 1, 0, -8970.0, -138.0, 83.53, 0.5, 60, 5,
 0, 30, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Act1: Hungerling (900007)'),
(9000052, @HUNGERLING, 0, 12, 87, 1, 1, 0, -8968.0, -125.0, 83.53, 0.0, 60, 5,
 0, 30, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Act1: Hungerling (900007)'),
(9000053, @HUNGERLING, 0, 12, 87, 1, 1, 0, -8961.0, -152.0, 83.53, 1.2, 60, 5,
 0, 30, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Act1: Hungerling (900007)'),
(9000054, @HUNGERMAW, 0, 12, 87, 1, 1, 0, -8975.0, -155.0, 83.53, 0.8, 180, 8,
 0, 90, 0, 1, 0, 0, 0, '', 12340, 0, 'MorphDeck Act1: Hungermaw Stalker (900010)');

-- ---------------------------------------------------------------------------
-- Quests 900007–900011
-- ---------------------------------------------------------------------------

DELETE FROM `creature_queststarter` WHERE `quest` IN (@Q_FLESH, @Q_KEEP, @Q_BARGAIN, @Q_MAW, @Q_CALL);
DELETE FROM `creature_questender`   WHERE `quest` IN (@Q_FLESH, @Q_KEEP, @Q_BARGAIN, @Q_MAW, @Q_CALL);
DELETE FROM `quest_offer_reward`    WHERE `ID` IN (@Q_FLESH, @Q_KEEP, @Q_BARGAIN, @Q_MAW, @Q_CALL);
DELETE FROM `quest_template_addon`  WHERE `ID` IN (@Q_FLESH, @Q_KEEP, @Q_BARGAIN, @Q_MAW, @Q_CALL);
DELETE FROM `quest_template`        WHERE `ID` IN (@Q_FLESH, @Q_KEEP, @Q_BARGAIN, @Q_MAW, @Q_CALL);

INSERT INTO `quest_template` (
  `ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`, `QuestInfoID`,
  `RewardXPDifficulty`, `RewardMoney`, `Flags`,
  `LogTitle`, `LogDescription`, `QuestDescription`, `QuestCompletionLog`,
  `RequiredNpcOrGo1`, `RequiredNpcOrGoCount1`,
  `ObjectiveText1`, `VerifiedBuild`
) VALUES
(@Q_FLESH, 2, 2, 1, 12, 0,
 1, 50, 8,
 'Hunger Made Flesh',
 'Slay 4 Hungerlings near the Sky Nursery.',
 'The island fell, and the Hunger heard your name in the falling. Now it answers — look south, Mote. Slime, like you. Empty, unlike you. It makes mockeries of what it cannot understand.$B$BThey will not weaken. They will not yield. There is nothing in them to preserve — strike them down.',
 'Return to the Stormbreak Warden.',
 @HUNGERLING, 4,
 'Hungerlings slain', 12340),
(@Q_KEEP, 2, 2, 1, 12, 0,
 2, 75, 8,
 'What You Keep',
 'Preserve 3 creatures of the Sky Nursery with Absorb. Death preserves nothing.',
 'You can destroy — the Hungerlings proved that. Now prove you are not one of them. Go among the nursery''s creatures. Weaken them, but stay your killing blow — and take them whole, shape and warmth and memory.$B$BPreserve three. Kill a hundred if you like; the dead count for nothing.',
 'Return to the Stormbreak Warden.',
 @PROXY, 3,
 'Creatures preserved', 12340),
(@Q_BARGAIN, 2, 3, 1, 12, 0,
 1, 50, 8,
 'The Gaunt''s Bargain',
 'Sable the Gaunt knows what devours the nests. Hear its price.',
 'Sable has been watching you preserve, and it... unsettles the creature. Good. An unsettled Gaunt talks. It knows what has been eating the nests — a name it will not speak to me.$B$BGo. Bargain. And Mote — promise it nothing you cannot un-promise.',
 'Speak with Sable.',
 0, 0,
 '', 12340),
(@Q_MAW, 2, 4, 1, 12, 0,
 2, 150, 8,
 'The Hungermaw',
 'Slay the Hungermaw Stalker that devours the sky-nests.',
 'The name, then, since you keep what you take: Hungermaw. It stalks the nursery''s edge and unwrites what it swallows. I was to become one, before I became... less.$B$BKill it, preserver. It is past saving — even by you. That is my price: make the Hunger smaller by one.',
 'Return to Sable.',
 @HUNGERMAW, 1,
 'Hungermaw Stalker slain', 12340),
(@Q_CALL, 2, 4, 1, 12, 0,
 2, 250, 8,
 'Stormbreak''s Call',
 'Bring the Hungermaw''s remnant to the Stormbreak Warden.',
 'Take what is left of the Hungermaw to your Warden. Let the old sentinel read it and grow afraid — the Hunger is not a swarm, little preserver. It is ONE thing, wearing ten thousand mouths.$B$BAnd it has finished marking. Now it comes. Your Warden calls that hour Stormbreak.',
 'Speak with the Stormbreak Warden.',
 0, 0,
 '', 12340);

INSERT INTO `quest_offer_reward` (`ID`, `RewardText`, `VerifiedBuild`) VALUES
(@Q_FLESH,   'Empty, every one of them. The Hunger does not make — it hollows. Remember their faces, Mote; they are what you would be, unwritten.', 12340),
(@Q_BARGAIN, 'So. The preserver comes to bargain. Sit, little contradiction. Sable will name a price.', 12340),
(@Q_MAW,     'It is smaller now — the Hunger. By exactly one mouth. Sable finds the arithmetic... soothing.', 12340),
(@Q_CALL,    'A remnant that still whispers... one mind. One will. Ten thousand mouths. Then the storm the old songs promised is coming, and we must break it before it breaks the sky. Rest, Mote. You have earned the shape you wear — and tomorrow we make you a storm-breaker.', 12340),
(@Q_KEEP,    'Three lives, kept whole where the Hunger would have left holes. You are what I hoped, Mote: proof that taking and erasing are not the same thing.', 12340);

-- Chain: continues from The First Fall (900006).
INSERT INTO `quest_template_addon` (`ID`, `MaxLevel`, `AllowableClasses`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`) VALUES
(@Q_FLESH,   0, 0, 900006,     0, 0),
(@Q_KEEP,    0, 0, @Q_FLESH,   0, 0),
(@Q_BARGAIN, 0, 0, @Q_KEEP,    0, 0),
(@Q_MAW,     0, 0, @Q_BARGAIN, 0, 0),
(@Q_CALL,    0, 0, @Q_MAW,     0, 0);

INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(@WARDEN, @Q_FLESH),
(@WARDEN, @Q_KEEP),
(@WARDEN, @Q_BARGAIN),
(@SABLE,  @Q_MAW),
(@SABLE,  @Q_CALL);

INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(@WARDEN, @Q_FLESH),
(@WARDEN, @Q_KEEP),
(@SABLE,  @Q_BARGAIN),
(@SABLE,  @Q_MAW),
(@WARDEN, @Q_CALL);
