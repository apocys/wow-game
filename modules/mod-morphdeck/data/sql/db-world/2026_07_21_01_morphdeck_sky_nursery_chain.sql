-- MorphDeck Phase 3 (P3.1–P3.5, staged): the Sky Nursery opening quest chain.
--
-- Six ordered links; the Phase 2 Warden's Test (900001) is the chain opener
-- and already exists (2026_07_21_00_morphdeck_wardens_test.sql). Ordering is
-- enforced natively via quest_template_addon.PrevQuestID — no scripted
-- prerequisite logic, so prerequisites cannot be skipped and relog persistence
-- is core-owned quest-log state (P3.4).
--
--   900001  The Warden's Test   (Phase 2) awakening + first taste + Human Shape
--   900002  The Fading Nest     gossip-credit inspect at nest 900112
--   900003  Herald of Hunger    delivery: meet Sable the Gaunt 900113
--   900004  The First Forge     delivery: reach Forge Warden 900114; module
--                               grants staged Wind Curl on completion
--                               (temporary server-owned forge beat until Phase 5)
--   900005  The Sky-Nest Alpha  native kill objective: alpha 900115
--   900006  The First Fall      delivery back to the Warden; island-falls beat
--                               + Act 2 hook (module completion message)
--
-- Credit model (P3.4 acceptance: no double-credit, party-correct):
--   * 900002 is the ONLY scripted objective — one gossip action grants
--     per-player KilledMonsterCredit(900112); core caps credit at the
--     objective count so repeats cannot over-credit.
--   * 900003/900004/900006 are native delivery quests (the ender IS the
--     meeting) — no custom credit code exists to double-grant.
--   * 900005 uses native (group-aware) kill credit.
--
-- Reuse-first, zero new-asset risk (visual-style rule + P1.1 precedent):
--   * Humanoids (Sable 900113, Forge Warden 900114) reuse display 1141 — the
--     only humanoid display runtime-proven to render in the WoWee client.
--   * The alpha 900115 reuses the proven Purrli cat display family (5585) at
--     1.25 scale — reads as the matriarch of the cats the player has met.
--   * The nest 900112 reuses base display 358 (creature 364 'Slime') at 0.5 —
--     the same base-proven ooze mapping Phase 2 froze for Slime Form; a
--     dimming nest-mass reads through scale + subname until Phase 7 polish.
--   * All spawns sit at the double-evidenced Northshire point
--     (-8949.95, -132.49, 83.53, map 0) — the only ground with two
--     independent runtime proofs. Placement polish (yards of separation on
--     observed live ground Z) is deferred to runtime QA, exactly as the
--     accepted Warden gate SQL did; no unverified Z is guessed here.

SET @WARDEN       := 900111;
SET @NEST         := 900112;
SET @SABLE        := 900113;
SET @FORGEWARDEN  := 900114;
SET @ALPHA        := 900115;

SET @NEST_GUID        := 9000012;
SET @SABLE_GUID       := 9000013;
SET @FORGEWARDEN_GUID := 9000014;
SET @ALPHA_GUID       := 9000015;

SET @Q_NEST   := 900002;
SET @Q_HERALD := 900003;
SET @Q_FORGE  := 900004;
SET @Q_ALPHA  := 900005;
SET @Q_FALL   := 900006;

-- ---------------------------------------------------------------------------
-- Creature templates
-- ---------------------------------------------------------------------------

DELETE FROM `creature` WHERE `guid` IN (@NEST_GUID, @SABLE_GUID, @FORGEWARDEN_GUID, @ALPHA_GUID);
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (@NEST, @SABLE, @FORGEWARDEN, @ALPHA);
DELETE FROM `creature_template` WHERE `entry` IN (@NEST, @SABLE, @FORGEWARDEN, @ALPHA);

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
-- The Fading Nest: gossip-only inspect target (unit_flags 768 = non-attackable
-- + immune to PC, matching the Warden gate's untouchable-NPC convention).
(@NEST, 0, 0, 0, 0, 0,
 'Fading Nest', 'The Hunger''s Mark', NULL, 0, 1, 1, 0, 35, 1,
 1.0, 1.14286, 1.0, 1.0, 20, 0, 0,
 1.0, 2000, 2000, 1, 1, 1,
 768, 2048, 0, 0, 10, 0, 0, 0,
 0, 0, 0, 0, 0, '', 0, 1,
 1.0, 1, 1, 1, 0, 0,
 1, 0, 0, 'morphdeck_fading_nest', 12340),
-- Sable the Gaunt: quest ender/giver (npcflag 3 = gossip + questgiver).
(@SABLE, 0, 0, 0, 0, 0,
 'Sable', 'Herald of the Hunger', NULL, 0, 60, 60, 0, 35, 3,
 1.0, 1.14286, 1.0, 1.0, 20, 0, 0,
 1.0, 2000, 2000, 1, 1, 1,
 768, 2048, 0, 0, 7, 0, 0, 0,
 0, 0, 0, 0, 0, '', 0, 1,
 1.0, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
-- The Forge Warden: quest ender/giver at the staged first forge.
(@FORGEWARDEN, 0, 0, 0, 0, 0,
 'Forge Warden', 'Keeper of the First Forge', NULL, 0, 60, 60, 0, 35, 3,
 1.0, 1.14286, 1.0, 1.0, 20, 0, 0,
 1.0, 2000, 2000, 1, 1, 1,
 768, 2048, 0, 0, 7, 0, 0, 0,
 0, 0, 0, 0, 0, '', 0, 1,
 1.0, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
-- The Sky-Nest Alpha: attackable kill objective, Purrli's matriarch. Same
-- stat conventions as Purrli (unit_class 1, low modifiers) but a visible
-- rank-1 (elite-lite) tuning so it reads as the chain's first real fight.
(@ALPHA, 0, 0, 0, 0, 0,
 'Sky-Nest Alpha', 'Wind Curl Matriarch', NULL, 0, 3, 3, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 18, 0, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 8, 0, 0, 0,
 0, 0, 0, 0, 0, '', 1, 1,
 0.5, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(@NEST,        0, 358,  0.50, 1.0, 12340),
(@SABLE,       0, 1141, 1.00, 1.0, 12340),
(@FORGEWARDEN, 0, 1141, 1.10, 1.0, 12340),
(@ALPHA,       0, 5585, 1.25, 1.0, 12340);

-- Spawns at the double-evidenced point (see header). Stationary except the
-- alpha, which wanders like Purrli does.
INSERT INTO `creature` (
  `guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`,
  `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
  `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
  `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`
) VALUES
(@NEST_GUID, @NEST, 0, 12, 87, 1, 1, 0,
 -8949.95, -132.49, 83.53, 1.5708, 300, 0,
 0, 1, 0, 0, 0, 0, 0,
 '', 12340, 0, 'MorphDeck P3: Fading Nest — gossip-credit objective (900002)'),
(@SABLE_GUID, @SABLE, 0, 12, 87, 1, 1, 0,
 -8949.95, -132.49, 83.53, 4.71239, 300, 0,
 0, 1, 0, 0, 0, 0, 0,
 '', 12340, 0, 'MorphDeck P3: Sable the Gaunt — Herald of Hunger ender / First Forge giver'),
(@FORGEWARDEN_GUID, @FORGEWARDEN, 0, 12, 87, 1, 1, 0,
 -8949.95, -132.49, 83.53, 0.0, 300, 0,
 0, 1, 0, 0, 0, 0, 0,
 '', 12340, 0, 'MorphDeck P3: Forge Warden — First Forge ender / Alpha + First Fall giver'),
(@ALPHA_GUID, @ALPHA, 0, 12, 87, 1, 1, 0,
 -8949.95, -132.49, 83.53, 0.0, 120, 5,
 0, 42, 0, 1, 0, 0, 0,
 '', 12340, 0, 'MorphDeck P3: Sky-Nest Alpha — kill objective (900005)');

-- ---------------------------------------------------------------------------
-- Quests 900002–900006
-- ---------------------------------------------------------------------------

DELETE FROM `creature_queststarter` WHERE `quest` IN (@Q_NEST, @Q_HERALD, @Q_FORGE, @Q_ALPHA, @Q_FALL);
DELETE FROM `creature_questender`   WHERE `quest` IN (@Q_NEST, @Q_HERALD, @Q_FORGE, @Q_ALPHA, @Q_FALL);
DELETE FROM `quest_template_addon`  WHERE `ID` IN (@Q_NEST, @Q_HERALD, @Q_FORGE, @Q_ALPHA, @Q_FALL);
DELETE FROM `quest_template`        WHERE `ID` IN (@Q_NEST, @Q_HERALD, @Q_FORGE, @Q_ALPHA, @Q_FALL);

INSERT INTO `quest_template` (
  `ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`, `QuestInfoID`,
  `RewardXPDifficulty`, `Flags`,
  `LogTitle`, `LogDescription`, `QuestDescription`, `QuestCompletionLog`,
  `RequiredNpcOrGo1`, `RequiredNpcOrGoCount1`,
  `ObjectiveText1`, `VerifiedBuild`
) VALUES
(@Q_NEST, 2, 1, 1, 12, 0,
 1, 8,
 'The Fading Nest',
 'Inspect the fading nest near the Stormbreak Warden.',
 'You have your shapes now, Mote — use your eyes next. A nest lies close by, and its color is... leaving. That is not decay. Decay leaves something behind. Look closely at it, and understand what the Hunger does to what it touches.$B$BThen come back to me.',
 'Return to the Stormbreak Warden.',
 @NEST, 1,
 'Inspect the Fading Nest', 12340),
(@Q_HERALD, 2, 1, 1, 12, 0,
 1, 8,
 'Herald of Hunger',
 'Speak with Sable, the Gaunt who lingers near the nests.',
 'One of the Gaunt lingers here. Sable does not eat — Sable ERASES. Where you absorb and keep, the Hunger''s heralds unmake. Go and hear it speak, Mote. You should know the voice of the thing you are not.$B$BSable waits where the nests fade.',
 'Speak with Sable.',
 0, 0,
 '', 12340),
(@Q_FORGE, 2, 1, 1, 12, 0,
 1, 8,
 'The First Forge',
 'Find the Forge Warden and learn what absorbed essence can become.',
 'You keep what you take — so LEARN what you keep, little Mote. A Warden tends the first forge, where absorbed essence is folded into shape and spell. What you drew from the Wind Curl Cat is raw. Bring it to the forge, and it will curl to your will.$B$BErasure makes nothing. You could make everything.',
 'Speak with the Forge Warden.',
 0, 0,
 '', 12340),
(@Q_ALPHA, 2, 3, 1, 12, 0,
 1, 8,
 'The Sky-Nest Alpha',
 'Face the Sky-Nest Alpha, matriarch of the Wind Curl cats.',
 'Your essence curls now — good. But the nests still fade, and their matriarch rages at what she cannot fight. The Sky-Nest Alpha will not listen while the Hunger gnaws her brood. Face her, Mote. Preserve what the Hunger would erase.$B$BShe is strong. Be stronger.',
 'Return to the Forge Warden.',
 @ALPHA, 1,
 'Face the Sky-Nest Alpha', 12340),
(@Q_FALL, 2, 3, 1, 12, 0,
 1, 8,
 'The First Fall',
 'Tell the Stormbreak Warden what you have seen.',
 'It is done, and yet — look up, Mote. Look at the far island. Its color is going the way of the nest''s: out. What the Hunger has marked, it finishes. The Warden must hear of this from you, who preserved what could be preserved.$B$BGo. Before the sky loses another light.',
 'Speak with the Stormbreak Warden.',
 0, 0,
 '', 12340);

-- Ordering: native PrevQuestID chain from the Phase 2 Warden's Test (900001).
INSERT INTO `quest_template_addon` (`ID`, `MaxLevel`, `AllowableClasses`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`) VALUES
(@Q_NEST,   0, 0, 900001,    0, 0),
(@Q_HERALD, 0, 0, @Q_NEST,   0, 0),
(@Q_FORGE,  0, 0, @Q_HERALD, 0, 0),
(@Q_ALPHA,  0, 0, @Q_FORGE,  0, 0),
(@Q_FALL,   0, 0, @Q_ALPHA,  0, 0);

-- Givers/enders: Warden opens the chain and receives the finale; Sable and
-- the Forge Warden carry the middle beats (delivery quests end at the meeting).
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(@WARDEN,      @Q_NEST),
(@WARDEN,      @Q_HERALD),
(@SABLE,       @Q_FORGE),
(@FORGEWARDEN, @Q_ALPHA),
(@FORGEWARDEN, @Q_FALL);

INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(@WARDEN,      @Q_NEST),
(@SABLE,       @Q_HERALD),
(@FORGEWARDEN, @Q_FORGE),
(@FORGEWARDEN, @Q_ALPHA),
(@WARDEN,      @Q_FALL);
