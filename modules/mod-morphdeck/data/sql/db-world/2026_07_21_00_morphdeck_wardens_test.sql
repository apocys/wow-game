-- MorphDeck Phase 2 (P2.3/P2.4): the Warden's Test — the minimal early quest
-- that grants Human Shape through normal play.
--
-- Reuse-first, zero new-asset risk:
--   * Quest 900001 (module range, matching creature range 9001xx conventions).
--   * Given and ended by the Stormbreak Warden (entry 900111,
--     2026_07_18_00_stormbreak_warden_gate.sql), who stands at the same
--     double-evidenced Northshire point as the Purrli demo spawn — the fresh
--     Mote spawns there on first login (morphdeck_mote.cpp), so giver,
--     objective and ender are all within sight of the birth point.
--   * Objective: prove yourself against Purrli (entry 900001, the wandering
--     Wind Curl Cat five yards away). Killing it already triggers the M3
--     Purrli bonding hook, so the test doubles as the first absorb.
--   * The Human Shape grant itself is SERVER-OWNED: the module's
--     OnPlayerCompleteQuest hook (morphdeck_mote.cpp) learns
--     SPELL_HUMAN_SHAPE_PLACEHOLDER — the quest carries no RewardSpell, so
--     nothing client-visible can bypass the module's authority.
--
-- The Warden gains QUESTGIVER (2) on top of GOSSIP (1): npcflag 1 -> 3.

SET @QUEST_ID     := 900001;
SET @WARDEN_ENTRY := 900111;
SET @PURRLI_ENTRY := 900001;

DELETE FROM `creature_queststarter` WHERE `quest` = @QUEST_ID;
DELETE FROM `creature_questender`   WHERE `quest` = @QUEST_ID;
DELETE FROM `quest_template_addon`  WHERE `ID` = @QUEST_ID;
DELETE FROM `quest_template`        WHERE `ID` = @QUEST_ID;

INSERT INTO `quest_template` (
  `ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`, `QuestInfoID`,
  `RewardXPDifficulty`, `Flags`,
  `LogTitle`, `LogDescription`, `QuestDescription`, `QuestCompletionLog`,
  `RequiredNpcOrGo1`, `RequiredNpcOrGoCount1`,
  `ObjectiveText1`, `VerifiedBuild`
) VALUES (
  @QUEST_ID, 2, 1, 1, 12, 0,
  1, 8,
  'The Warden''s Test',
  'Prove your hunger to the Stormbreak Warden: face Purrli, the Wind Curl Cat.',
  'You are small, Mote, and the world is large. Show me the hunger can act — face the Wind Curl Cat that wanders these grounds. Do this, and I will teach your slime to remember a human outline.$B$BReturn to me when it is done.',
  'Return to the Stormbreak Warden.',
  @PURRLI_ENTRY, 1,
  'Face Purrli, the Wind Curl Cat', 12340
);

INSERT INTO `quest_template_addon` (`ID`, `MaxLevel`, `AllowableClasses`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`)
VALUES (@QUEST_ID, 0, 0, 0, 0, 0);

INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (@WARDEN_ENTRY, @QUEST_ID);
INSERT INTO `creature_questender`   (`id`, `quest`) VALUES (@WARDEN_ENTRY, @QUEST_ID);

-- Promote the Warden to questgiver+gossip on both template and the live spawn
-- row (spawn override 0 keeps template flags authoritative where already 0).
UPDATE `creature_template` SET `npcflag` = 3 WHERE `entry` = @WARDEN_ENTRY;
