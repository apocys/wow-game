-- MorphDeck C.3 — The Hollow Larder (D1): a 3-room "sealed pantry" dungeon on the Deadmines
-- map (36), in a private phase (32) so vanilla Deadmines content never renders for a Mote.
--
-- Rooms follow the mine's first stretch (proven ground: every spawn copies a base-DB Defias
-- coordinate, every ward-lock stands exactly where a vanilla door stands):
--   Room 1  entrance hall        (-40..-130, -364..-396)   ward-lock 1 at the Factory Door spot
--   Room 2  Rhahk'Zor's landing  (-183..-231, -440..-486)  ward-lock 2 at the Heavy Door (26183)
--   Room 3  lumber yard          (-263..-297, -560..-579)  ward-lock 3 at the Mast Room Door
--   Vault   Sneed's floor        (-282..-313, -592..-608)  Broodmother Bunbelle + 3 Fading Kits
-- Gimmick (STORYLINE.md D1, portion control): absorb each room smallest-first — see
-- modules/mod-morphdeck/src/morphdeck_larder.h for the order table and the door logic.

SET @KEEPER      := 900155;
SET @BROODMOTHER := 900156;
SET @KIT         := 900157;
SET @ECHO        := 900158;   -- absorb-only proxy: "room sealed" / kit rescued credit
SET @VAULT       := 900159;   -- absorb-only proxy: Broodmother preserved credit
SET @KITKEPT     := 900161;   -- absorb-only proxy: Fading Kit preserved credit (900160 is the Lich King echo)
SET @Q_PORTION   := 900028;
SET @Q_KITS      := 900029;
SET @Q_BROOD     := 900030;
SET @GO_WARD1    := 900510;
SET @GO_WARD2    := 900511;
SET @GO_WARD3    := 900512;
SET @PHASE       := 32;

-- ---------------------------------------------------------------- access
-- Deadmines' stock access row demands level 10; the Larder is a level-4 Act 1 dungeon on the
-- same map (vanilla content lives in phase 1 and is never reachable by a Mote). Live finding
-- 2026-09-14: TeleportTo silently refused a level-2 Mote (Player::Satisfy levelMin). Open it.
UPDATE `dungeon_access_template` SET `min_level` = 1 WHERE `map_id` = 36;

-- ---------------------------------------------------------------- creature templates
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (@KEEPER, @BROODMOTHER, @KIT, @ECHO, @VAULT, @KITKEPT);
DELETE FROM `creature_template` WHERE `entry` IN (@KEEPER, @BROODMOTHER, @KIT, @ECHO, @VAULT, @KITKEPT);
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
(@KEEPER, 0, 0, 0, 0, 0,
 'Larder Keeper', 'Warden of the Sealed Pantries', NULL, 0, 60, 60, 0, 35, 3,
 1.0, 1.14286, 1.0, 1.0, 20, 0, 0,
 1.0, 2000, 2000, 1, 1, 1,
 768, 2048, 0, 0, 7, 0, 0, 0,
 0, 0, 0, 0, 0, '', 0, 1,
 1.0, 1, 1, 1, 0, 0,
 1, 0, 0, 'npc_morphdeck_larder_keeper', 12340),
(@BROODMOTHER, 0, 0, 0, 0, 0,
 'Broodmother Bunbelle', 'The Grain Vault', NULL, 0, 5, 5, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 14, 1, 0,
 0.5, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 1, 0, 0, 0,
 0, 0, 0, 0, 0, '', 0, 1,
 2.4, 1, 1.2, 1, 0, 0,
 1, 0, 0, '', 12340),
(@KIT, 0, 0, 0, 0, 0,
 'Fading Kit', 'Bunbelle Brood', NULL, 0, 1, 1, 0, 188, 0,
 1.0, 1.14286, 1.0, 1.0, 10, 0, 0,
 0.2, 2000, 2000, 1, 1, 1,
 0, 2048, 0, 0, 1, 0, 0, 0,
 0, 0, 0, 0, 0, 'NullCreatureAI', 0, 1,
 0.4, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@ECHO, 0, 0, 0, 0, 0,
 'Larder Ward Unsealed', NULL, NULL, 0, 1, 1, 0, 35, 0,
 1.0, 1.14286, 1.0, 1.0, 0, 0, 0,
 1.0, 2000, 2000, 1, 1, 1,
 768, 2048, 0, 0, 10, 0, 0, 0,
 0, 0, 0, 0, 0, 'NullCreatureAI', 0, 1,
 1.0, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@VAULT, 0, 0, 0, 0, 0,
 'Broodmother Preserved', NULL, NULL, 0, 1, 1, 0, 35, 0,
 1.0, 1.14286, 1.0, 1.0, 0, 0, 0,
 1.0, 2000, 2000, 1, 1, 1,
 768, 2048, 0, 0, 10, 0, 0, 0,
 0, 0, 0, 0, 0, 'NullCreatureAI', 0, 1,
 1.0, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340),
(@KITKEPT, 0, 0, 0, 0, 0,
 'Fading Kit Preserved', NULL, NULL, 0, 1, 1, 0, 35, 0,
 1.0, 1.14286, 1.0, 1.0, 0, 0, 0,
 1.0, 2000, 2000, 1, 1, 1,
 768, 2048, 0, 0, 10, 0, 0, 0,
 0, 0, 0, 0, 0, 'NullCreatureAI', 0, 1,
 1.0, 1, 1, 1, 0, 0,
 1, 0, 0, '', 12340);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(@KEEPER,      0, 5369, 1.00, 1.0, 12340),   -- runtime-proven Warden model
(@BROODMOTHER, 0,  328, 2.20, 1.0, 12340),   -- Bunbelle rabbit, overgrown
(@KIT,         0,  328, 0.45, 1.0, 12340),   -- Bunbelle rabbit, tiny
(@ECHO,        0,  328, 0.10, 1.0, 12340),
(@VAULT,       0,  328, 0.10, 1.0, 12340),
(@KITKEPT,     0,  328, 0.10, 1.0, 12340);

-- Kits and the Broodmother are Bunbelle VARIANTS: Larder::AbsorbAlias maps 900156/900157 to
-- 900117 in the weaken hook and in TryAbsorb, so they preserve as Bunbelle (same card, same
-- Pollen Puff fragment) and the collection stays 138.

-- ---------------------------------------------------------------- ward-locks (doors)
DELETE FROM `gameobject_template` WHERE `entry` IN (@GO_WARD1, @GO_WARD2, @GO_WARD3);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`, `Data0`, `Data1`, `AIName`, `ScriptName`, `VerifiedBuild`) VALUES
(@GO_WARD1, 0, 394, 'Ward-Lock of the First Pantry',  '', '', '', 1, 0, 0, '', '', 12340),
(@GO_WARD2, 0, 400, 'Ward-Lock of the Second Pantry', '', '', '', 1, 0, 0, '', '', 12340),
(@GO_WARD3, 0, 394, 'Ward-Lock of the Grain Vault',   '', '', '', 1, 0, 0, '', '', 12340);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 9000510 AND 9000519;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `VerifiedBuild`, `Comment`) VALUES
(9000510, @GO_WARD1, 36, 0, 0, 1, @PHASE, -191.415, -457.446, 54.439, 1.6580, 0, 0, 0.748955, 0.662621, 7200, 100, 1, '', 12340, 'MorphDeck Larder ward-lock 1 (Factory Door spot)'),
(9000511, @GO_WARD2, 36, 0, 0, 1, @PHASE, -262.714, -482.361, 49.435, 3.1241, 0, 0, -0.00872612, 0.999962, 7200, 100, 1, '', 12340, 'MorphDeck Larder ward-lock 2 (Heavy Door spot)'),
(9000512, @GO_WARD3, 36, 0, 0, 1, @PHASE, -290.294, -536.960, 49.435, 1.5533, 0, 0, 0.700909, 0.713251, 7200, 100, 1, '', 12340, 'MorphDeck Larder ward-lock 3 (Mast Room Door spot)');

-- ---------------------------------------------------------------- spawns (phase 32)
DELETE FROM `creature` WHERE `guid` BETWEEN 9000200 AND 9000229;
INSERT INTO `creature` (
  `guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`,
  `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
  `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
  `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`
) VALUES
-- Keeper: outside at the Cradle (phase 1), and a twin inside the entrance hall (phase 32) to leave
(9000200, @KEEPER, 0, 12, 88, 1, 1, 0, -8944.00, -140.00, 82.80, 1.50, 300, 0, 0, 1, 0, 0, 3, 0, 0, '', 12340, 0, 'MorphDeck Larder Keeper (Cradle)'),
(9000201, @KEEPER, 36, 0, 0, 1, @PHASE, 0, -13.30, -376.70, 60.70, 4.00, 300, 0, 0, 1, 0, 0, 3, 0, 0, '', 12340, 0, 'MorphDeck Larder Keeper (inside)'),
-- Room 1: Lilypad -> Bunbelle -> Purrli (smallest first)
(9000202, 900124, 36, 0, 0, 1, @PHASE, 0,  -52.65, -368.03, 55.59, 1.41, 60, 3, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'Larder room 1: Lilypad'),
(9000203, 900117, 36, 0, 0, 1, @PHASE, 0,  -79.07, -382.14, 55.39, 4.64, 60, 3, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'Larder room 1: Bunbelle'),
(9000204, 900001, 36, 0, 0, 1, @PHASE, 0, -128.30, -384.09, 59.19, 3.11, 60, 3, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'Larder room 1: Purrli'),
-- Room 2: Oteri -> Faylix -> Dewfawn
(9000205, 900123, 36, 0, 0, 1, @PHASE, 0, -183.26, -440.67, 54.20, 2.00, 60, 3, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'Larder room 2: Oteri'),
(9000206, 900116, 36, 0, 0, 1, @PHASE, 0, -202.17, -453.28, 54.29, 1.00, 60, 3, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'Larder room 2: Faylix'),
(9000207, 900121, 36, 0, 0, 1, @PHASE, 0, -231.31, -476.99, 49.34, 0.50, 60, 3, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'Larder room 2: Dewfawn'),
-- Room 3: Terrapin -> Pandyre -> Hootor
(9000208, 900119, 36, 0, 0, 1, @PHASE, 0, -283.23, -560.00, 49.51, 5.00, 60, 3, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'Larder room 3: Terrapin'),
(9000209, 900122, 36, 0, 0, 1, @PHASE, 0, -263.51, -571.29, 51.05, 3.00, 60, 3, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'Larder room 3: Pandyre'),
(9000210, 900118, 36, 0, 0, 1, @PHASE, 0, -297.79, -567.18, 50.07, 0.20, 60, 3, 0, 1, 0, 1, 0, 0, 0, '', 12340, 0, 'Larder room 3: Hootor'),
-- Grain vault: Broodmother + 3 kits (kits respawn in 20 s when killed; runtime sets it too)
(9000211, @BROODMOTHER, 36, 0, 0, 1, @PHASE, 0, -292.77, -608.24, 47.70, 1.57, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', 12340, 0, 'Larder vault: Broodmother Bunbelle'),
(9000212, @KIT, 36, 0, 0, 1, @PHASE, 0, -281.69, -601.38, 50.84, 2.00, 20, 0, 0, 1, 0, 0, 0, 0, 0, '', 12340, 0, 'Larder vault: Fading Kit'),
(9000213, @KIT, 36, 0, 0, 1, @PHASE, 0, -305.66, -579.79, 48.84, 1.00, 20, 0, 0, 1, 0, 0, 0, 0, 0, '', 12340, 0, 'Larder vault: Fading Kit'),
(9000214, @KIT, 36, 0, 0, 1, @PHASE, 0, -313.12, -592.62, 48.57, 0.50, 20, 0, 0, 1, 0, 0, 0, 0, 0, '', 12340, 0, 'Larder vault: Fading Kit');

-- ---------------------------------------------------------------- quests (chained off 900011)
DELETE FROM `creature_queststarter` WHERE `quest` IN (@Q_PORTION, @Q_KITS, @Q_BROOD);
DELETE FROM `creature_questender`   WHERE `quest` IN (@Q_PORTION, @Q_KITS, @Q_BROOD);
DELETE FROM `quest_offer_reward`    WHERE `ID` IN (@Q_PORTION, @Q_KITS, @Q_BROOD);
DELETE FROM `quest_template_addon`  WHERE `ID` IN (@Q_PORTION, @Q_KITS, @Q_BROOD);
DELETE FROM `quest_template`        WHERE `ID` IN (@Q_PORTION, @Q_KITS, @Q_BROOD);
INSERT INTO `quest_template` (
  `ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`, `QuestInfoID`,
  `RewardXPDifficulty`, `RewardMoney`, `Flags`,
  `LogTitle`, `LogDescription`, `QuestDescription`, `QuestCompletionLog`,
  `RequiredNpcOrGo1`, `RequiredNpcOrGoCount1`,
  `ObjectiveText1`, `VerifiedBuild`
) VALUES
(@Q_PORTION, 2, 4, 1, 36, 0,
 6, 300, 8,
 'Portion Control',
 'Unseal the three pantries of the Hollow Larder by preserving each room''s creatures smallest first.',
 'The Larder was the Feast Court''s pantry, Mote — and its doors still keep the Court''s etiquette. Every room is warded shut until its portion is served in order: the smallest creature first, the largest last.$B$BYou do not kill what is on the table. You keep it. Weaken each one, Absorb it, and the ward-lock will hear the order and unseal.',
 'Return to the Larder Keeper.',
 @ECHO, 3,
 'Pantries unsealed', 12340),
(@Q_KITS, 2, 5, 1, 36, 0,
 6, 300, 8,
 'The Fading Kits',
 'Preserve the three Fading Kits in the Grain Vault before the Broodmother lets you near her.',
 'Deepest in, past the third ward, a Bunbelle grew large on the Court''s grain and never left. She shields three kits — fading, half-forgotten, hungry. She will not fight while they can still be lost.$B$BDo not strike them down. Weaken each kit, then Absorb it: preserved, it is safe. Only then will she turn from the nest.',
 'Return to the Larder Keeper.',
 @KITKEPT, 3,
 'Fading Kits preserved', 12340),
(@Q_BROOD, 2, 5, 1, 36, 0,
 7, 500, 8,
 'Broodmother Bunbelle',
 'Preserve Broodmother Bunbelle in the Grain Vault of the Hollow Larder.',
 'With her kits kept, the Broodmother will fight — and she is more than a rabbit now. Bring her to Weakened and keep her, as you kept the others. The Feast Court''s murals wait behind her; they show how the Hunger was first fed.',
 'Return to the Larder Keeper.',
 @VAULT, 1,
 'Broodmother Bunbelle preserved', 12340);
INSERT INTO `quest_template_addon` (`ID`, `MaxLevel`, `AllowableClasses`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`) VALUES
(@Q_PORTION, 0, 0, 900011,     0, 0),
(@Q_KITS,    0, 0, @Q_PORTION, 0, 0),
(@Q_BROOD,   0, 0, @Q_KITS,    0, 0);
INSERT INTO `quest_offer_reward` (`ID`, `Emote1`, `Emote2`, `Emote3`, `Emote4`, `EmoteDelay1`, `EmoteDelay2`, `EmoteDelay3`, `EmoteDelay4`, `RewardText`, `VerifiedBuild`) VALUES
(@Q_PORTION, 1, 0, 0, 0, 0, 0, 0, 0, 'Three doors, three portions, served in order. The Court would have called you well-mannered. Now the vault.', 12340),
(@Q_KITS,    1, 0, 0, 0, 0, 0, 0, 0, 'Kept, all three. That is what this place was for — before it forgot.', 12340),
(@Q_BROOD,   1, 0, 0, 0, 0, 0, 0, 0, 'You saw the murals. The Hunger was fed on purpose — course by course, species by species. Appeasement was the first wrong answer. Carry that to the Warden.', 12340);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (@KEEPER, @Q_PORTION), (@KEEPER, @Q_KITS), (@KEEPER, @Q_BROOD);
INSERT INTO `creature_questender`   (`id`, `quest`) VALUES (@KEEPER, @Q_PORTION), (@KEEPER, @Q_KITS), (@KEEPER, @Q_BROOD);
