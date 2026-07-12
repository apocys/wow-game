-- Demozone Quest: The Lost Warden (quest 900002)
-- Creature: Warden Bramblewick (creature template 900000)
-- Zone: demozone (mapId 9000, tile 32,32)
-- Created: 2026-07-12 P3 polish pass

-- Quest template
DELETE FROM `quest_template` WHERE `ID` = 900002;
INSERT INTO `quest_template` (`ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`,
  `QuestInfoID`, `SuggestedGroupNum`, `Flags`, `LogTitle`, `LogDescription`,
  `QuestDescription`, `QuestCompletionLog`,
  `RequiredNpcOrGo1`, `RequiredNpcOrGoCount1`,
  `RewardXPDifficulty`, `RewardMoney`, `VerifiedBuild`)
VALUES (
  900002,        -- ID
  2,             -- QuestType: normal
  5,             -- QuestLevel
  1,             -- MinLevel
  0,             -- QuestSortID
  0,             -- QuestInfoID
  0,             -- SuggestedGroupNum
  0,             -- Flags
  'The Lost Warden',
  'Investigate the Wind Wisps near the Morph Shrine and report back to Warden Bramblewick.',
  'Warden Bramblewick has stood vigil at the Morph Shrine for longer than anyone can remember. The forest whispers of a darkness creeping from the north — shadowy wisps that flicker between the trees, drawn to the shrine''s ancient power. The Warden needs your help to drive them back before the shrine''s light falters.',
  'Return to Warden Bramblewick at the Morph Shrine.',
  900000,        -- RequiredNpcOrGo1: kill/interact Wind Wisps (creature template 900000 = Warden, objectives in quests.json use local IDs)
  3,             -- RequiredNpcOrGoCount1: investigate 3 wisps
  2,             -- RewardXPDifficulty → ~250 XP at level 5
  250,           -- RewardMoney: 2s50c
  12340          -- VerifiedBuild
);

-- Quest template addon (for quest giver/turnin linking)
DELETE FROM `quest_template_addon` WHERE `ID` = 900002;
INSERT INTO `quest_template_addon` (`ID`, `MaxLevel`, `AllowableClasses`,
  `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`)
VALUES (900002, 0, 0, 0, 0, 0);

-- Creature quest giver: Warden Bramblewick offers quest 900002
DELETE FROM `creature_queststarter` WHERE `id` = 900000 AND `quest` = 900002;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (900000, 900002);

-- Creature quest ender: Warden Bramblewick accepts turnin of quest 900002
DELETE FROM `creature_questender` WHERE `id` = 900000 AND `quest` = 900002;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (900000, 900002);
