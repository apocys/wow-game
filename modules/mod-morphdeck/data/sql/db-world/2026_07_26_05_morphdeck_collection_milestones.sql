-- MorphDeck P8.7 — collection milestones: titles + unlock quests.
--
-- Model (mirrors morphdeck_milestones.h, the frozen contract):
--   * Four MARKER quests (900020/22/24/26): template-only, NO queststarter —
--     never visible or acceptable. The runtime (morphdeck_milestones.cpp)
--     flags them rewarded when the deck crosses 12/50/100/138 cards, and
--     simultaneously grants the milestone title (CharTitles.dbc reuse:
--     81 Seeker / 172 Patient / 125 Loremaster / 141 Immortal — no client
--     patch, all four ship in every 3.3.5 client).
--   * Four UNLOCK quests (900021/23/25/27): visible talk-to quests gated on
--     their marker via native PrevQuestID — the same core-owned ordering
--     stance as the Phase 3 chain. The giver "gains" a quest the moment the
--     milestone lands; availability persists through relog natively.
--   * Givers rotate through existing chain NPCs (all already npcflag 3,
--     unscripted gossip — no WardenGate-style suppression risk for Sable/
--     Forge Warden; the Warden's script already calls PrepareQuestMenu()):
--       900021 Sable the Gaunt      (900113) — 12 cards
--       900023 Forge Warden         (900114) — 50 cards
--       900025 Sable the Gaunt      (900113) — 100 cards
--       900027 Stormbreak Warden    (900111) — 138 cards, full deck
--   * Rewards are money+XP beats (RewardXPDifficulty), titles come from the
--     runtime at threshold time — the quests are the NPCs' *words*, not the
--     title source, so skipping the talk never delays the title.

SET @SABLE  := 900113;
SET @FORGE  := 900114;
SET @WARDEN := 900111;

SET @M12  := 900020; SET @U12  := 900021;
SET @M50  := 900022; SET @U50  := 900023;
SET @M100 := 900024; SET @U100 := 900025;
SET @M138 := 900026; SET @U138 := 900027;

DELETE FROM `creature_queststarter` WHERE `quest` IN (@U12, @U50, @U100, @U138);
DELETE FROM `creature_questender`   WHERE `quest` IN (@U12, @U50, @U100, @U138);
DELETE FROM `quest_offer_reward`    WHERE `ID` IN (@U12, @U50, @U100, @U138);
DELETE FROM `quest_template_addon`  WHERE `ID` IN (@M12, @M50, @M100, @M138, @U12, @U50, @U100, @U138);
DELETE FROM `quest_template`        WHERE `ID` IN (@M12, @M50, @M100, @M138, @U12, @U50, @U100, @U138);

-- ---------------------------------------------------------------------------
-- Markers: template-only, invisible (no starter rows). Flags 0.
-- ---------------------------------------------------------------------------
INSERT INTO `quest_template` (`ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`, `QuestInfoID`,
  `RewardXPDifficulty`, `Flags`, `LogTitle`, `VerifiedBuild`) VALUES
(@M12,  2, 1, 1, 12, 0, 0, 0, 'MorphDeck marker: 12 cards',  12340),
(@M50,  2, 1, 1, 12, 0, 0, 0, 'MorphDeck marker: 50 cards',  12340),
(@M100, 2, 1, 1, 12, 0, 0, 0, 'MorphDeck marker: 100 cards', 12340),
(@M138, 2, 1, 1, 12, 0, 0, 0, 'MorphDeck marker: 138 cards', 12340);

-- ---------------------------------------------------------------------------
-- Unlock quests: visible talk-to beats, gated on the markers.
-- ---------------------------------------------------------------------------
INSERT INTO `quest_template` (
  `ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`, `QuestInfoID`,
  `RewardXPDifficulty`, `RewardMoney`, `Flags`,
  `LogTitle`, `LogDescription`, `QuestDescription`, `QuestCompletionLog`,
  `VerifiedBuild`
) VALUES
(@U12, 2, 5, 1, 12, 0,
 2, 300, 8,
 'A Dozen Shapes',
 'Speak with Sable the Gaunt at the Sky Nursery.',
 'Twelve shapes, Mote. A full nursery ring lives inside you now — do you feel them jostle when you walk? The Hunger empties; you fill. That makes you the single most interesting thing left in this sky.$B$BThe wild ones will smell the ring on you. Some will come to be kept. Others will come to test what keeping means.',
 'Speak with Sable the Gaunt.',
 12340),
(@U50, 2, 20, 1, 12, 0,
 2, 1500, 8,
 'Fifty Lives Carried',
 'Speak with the Forge Warden at the First Forge.',
 'Fifty essences, and the forge hums when you pass it now — did you notice? Every shape you preserve is a coal the Hunger cannot snuff.$B$BYour slime is dense with borrowed memory, Mote. Patience like yours frightens a thing that only knows how to be empty. Keep going. The forge and I will keep the fires shaped for what you bring home.',
 'Speak with the Forge Warden.',
 12340),
(@U100, 2, 40, 1, 12, 0,
 2, 5000, 8,
 'A Hundred Echoes',
 'Speak with Sable the Gaunt at the Sky Nursery.',
 'One hundred. Say it slowly, Mote. There are scholars who spent lifetimes recording fewer lives than you now carry in your body.$B$BYou are no longer a survivor of this world — you are its library. When the storm asks what was here before it, the answer will be you.',
 'Speak with Sable the Gaunt.',
 12340),
(@U138, 2, 60, 1, 12, 0,
 2, 10000, 8,
 'The Deck Entire',
 'Speak with the Stormbreak Warden at the Sky Nursery.',
 'One hundred and thirty-eight. Every shape the sky ever grew, held in one small will that refused to let any of them go.$B$BWhen you fell out of the storm you were a drop of hunger with a choice in it. This is what the choice became: nothing was lost. Nothing, Mote. Stand with me a while — the sky wants to look at what it kept.',
 'Speak with the Stormbreak Warden.',
 12340);

INSERT INTO `quest_offer_reward` (`ID`, `RewardText`, `VerifiedBuild`) VALUES
(@U12,  'Seeker. That is the word for what you are now. Wear it — and let the wild ones read it on you.', 12340),
(@U50,  'The Patient. The Hunger devours in an instant; you preserve one life at a time. Of the two, yours is the power that lasts.', 12340),
(@U100, 'Loremaster. Not a title the sky gives lightly — you are the record now, Mote. Guard yourself accordingly.', 12340),
(@U138, 'The Immortal. Not because you cannot die — because as long as you stand, nothing that ever lived here is truly gone.', 12340);

-- Gate each unlock on its marker; markers themselves carry no ordering.
INSERT INTO `quest_template_addon` (`ID`, `MaxLevel`, `AllowableClasses`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`) VALUES
(@M12,  0, 0, 0, 0, 0),
(@M50,  0, 0, 0, 0, 0),
(@M100, 0, 0, 0, 0, 0),
(@M138, 0, 0, 0, 0, 0),
(@U12,  0, 0, @M12,  0, 0),
(@U50,  0, 0, @M50,  0, 0),
(@U100, 0, 0, @M100, 0, 0),
(@U138, 0, 0, @M138, 0, 0);

INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(@SABLE,  @U12),
(@FORGE,  @U50),
(@SABLE,  @U100),
(@WARDEN, @U138);

INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(@SABLE,  @U12),
(@FORGE,  @U50),
(@SABLE,  @U100),
(@WARDEN, @U138);
