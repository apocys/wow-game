-- MorphDeck M1: First Thorn loop templates (SPEC-M1 §3). Data-driven, no C++.
-- Warden Bramblewick 900003 offers quest 900301; Thornback 900002 drops Bramble Plate 900201 while the quest is
-- active; turn-in consumes the plate and rewards Leaf Charm 900202. Displays and icons are stock.

-- Creatures. Columns not listed keep their schema defaults (SPEC-00 §3.3).
DELETE FROM `creature_template` WHERE `entry` IN (900002, 900003);
INSERT INTO `creature_template` (`entry`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `faction`,
    `npcflag`, `speed_walk`, `speed_run`, `detection_range`, `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`,
    `BaseVariance`, `RangeVariance`, `unit_class`, `unit_flags`, `unit_flags2`, `family`, `type`, `lootid`, `AIName`,
    `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`,
    `RegenHealth`, `flags_extra`, `ScriptName`, `VerifiedBuild`) VALUES
(900002, 'Thornback', NULL, 0, 3, 4, 32, 0, 1, 0.85714, 10, 0.8, 2000, 2000, 1, 1, 1, 0, 2048, 5, 1, 900002, '', 1, 1, 1.4, 1, 1, 1, 1, 0, '', 0),
(900003, 'Warden Bramblewick', 'Sky Nursery Warden', 900400, 12, 12, 35, 3, 1, 1.14286, 18, 1, 2000, 2000, 1, 1, 1, 2, 2048, 0, 7, 0, '', 0, 1, 3, 1, 1, 1, 1, 2, '', 0);

-- Stock displays: 389 = Thistle Boar (creature 1985), 3033 = Timberling (creature 2022).
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (900002, 900003);
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(900002, 0, 389, 1.15, 1, 0),
(900003, 0, 3033, 1.3, 1, 0);

-- Items. Icons: 9158 from item 5853 (Intact Silithid Carapace), 18088 from item 765 (Silverleaf).
-- Leaf Charm stats: 7 = ITEM_MOD_STAMINA, 38 = ITEM_MOD_ATTACK_POWER, 45 = ITEM_MOD_SPELL_POWER.
DELETE FROM `item_template` WHERE `entry` IN (900201, 900202);
INSERT INTO `item_template` (`entry`, `class`, `subclass`, `SoundOverrideSubclass`, `name`, `displayid`, `Quality`,
    `BuyCount`, `BuyPrice`, `SellPrice`, `InventoryType`, `AllowableClass`, `AllowableRace`, `ItemLevel`,
    `RequiredLevel`, `maxcount`, `stackable`, `stat_type1`, `stat_value1`, `stat_type2`, `stat_value2`, `stat_type3`,
    `stat_value3`, `bonding`, `description`, `Material`, `VerifiedBuild`) VALUES
(900201, 12, 0, -1, 'Bramble Plate', 9158, 1, 1, 0, 0, 0, -1, -1, 5, 0, 1, 1, 0, 0, 0, 0, 0, 0, 4, 'A thorned plate shed by a Thornback. Warden Bramblewick can work it.', 5, 0),
(900202, 4, 0, -1, 'Leaf Charm', 18088, 2, 1, 0, 0, 12, -1, -1, 10, 1, 1, 1, 7, 3, 38, 8, 45, 5, 1, 'Bramble and breath, woven by the Warden. The Sky Nursery keeps its debts.', 4, 0);

-- Loot: quest-only, 100 %, one plate.
DELETE FROM `creature_loot_template` WHERE `Entry` = 900002;
INSERT INTO `creature_loot_template` (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(900002, 900201, 0, 100, 1, 1, 0, 1, 1, 'Thornback - Bramble Plate (quest 900301)');

-- Quest. Flags 8 = QUEST_FLAGS_SHARABLE. QuestSortID 0: the quest exists in two zones.
DELETE FROM `quest_template` WHERE `ID` = 900301;
INSERT INTO `quest_template` (`ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`, `QuestInfoID`,
    `RewardXPDifficulty`, `RewardMoney`, `Flags`, `RewardItem1`, `RewardAmount1`, `AllowableRaces`, `LogTitle`,
    `LogDescription`, `QuestDescription`, `QuestCompletionLog`, `RequiredItemId1`, `RequiredItemCount1`,
    `VerifiedBuild`) VALUES
(900301, 2, 4, 1, 0, 0, 3, 150, 8, 900202, 1, 0, 'First Thorn', 'Defeat a Thornback and bring its Bramble Plate to Warden Bramblewick.', 'The nursery isn''t safe today. A Thornback slipped past the wards - will you cut it down for me?$B$BFind the Thornback in the meadow, best it, and bring its shed plate back to me.', 'Return to Warden Bramblewick.', 900201, 1, 0);

-- Every quest_template_addon column has a default in the current schema (incl. BreadcrumbForQuestId, 2026_01_29_00).
DELETE FROM `quest_template_addon` WHERE `ID` = 900301;
INSERT INTO `quest_template_addon` (`ID`) VALUES (900301);

DELETE FROM `quest_request_items` WHERE `ID` = 900301;
INSERT INTO `quest_request_items` (`ID`, `EmoteOnComplete`, `EmoteOnIncomplete`, `CompletionText`) VALUES
(900301, 1, 1, 'You have the plate - I can smell the bramble on it. Come, let me make it worth your while.');

DELETE FROM `quest_offer_reward` WHERE `ID` = 900301;
INSERT INTO `quest_offer_reward` (`ID`, `Emote1`, `RewardText`) VALUES
(900301, 1, 'The Warden presses the plate between bark-rough palms; the thorns soften, curl, and knit into a leaf.$B$BFine work. Wear this Leaf Charm; the Sky Nursery keeps its debts to those who keep it whole.');

DELETE FROM `creature_queststarter` WHERE `quest` = 900301;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (900003, 900301);

DELETE FROM `creature_questender` WHERE `quest` = 900301;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (900003, 900301);

-- Gossip: greeting text; the core lists the quest beneath it (npcflag 3).
DELETE FROM `npc_text` WHERE `ID` = 900400;
INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `BroadcastTextID0`, `lang0`, `Probability0`) VALUES
(900400, 'The Sky Nursery remembers every creature that ever curled up in it. Stay a while, little Mote.', 'The Sky Nursery remembers every creature that ever curled up in it. Stay a while, little Mote.', 0, 0, 1);

DELETE FROM `gossip_menu` WHERE `MenuID` = 900400;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES (900400, 900400);
