-- Stormbreak C23 (AC-10): per-slot rival roster templates.
--
-- The live client resolves creature names per ENTRY through its query cache
-- (CMSG_CREATURE_QUERY / SMSG_CREATURE_QUERY_RESPONSE), so the C22 runtime SetName can never
-- reach the screen while all five rivals share one template — the on-screen roster requires
-- one entry per canonical name. Slot 1 keeps the phase-A entry 900100 ('Brin',
-- 2026_07_14_00_stormbreak_phase_a.sql); this file adds the other four slots as exact clones
-- of that row — same level/exp/faction/speeds/detection/rank/damage arithmetic and the same
-- corrected HealthModifier 0.980392 (ceil(102 * 0.980392) = exactly 100 = Progression::BaseMaxHp
-- under the documented classlevelstats BaseHealth <= 1 fallback) — differing ONLY in entry and
-- name. The runtime pairs them 1:1 with Protocol::RivalNames via Protocol::RivalEntries
-- (unit-pinned), and every entry carries the shared 'stormbreak_rival' script, so AI behavior
-- is byte-identical across the roster.
--
-- NOTE: if the phase-A rival row (900100) is ever retuned, these four clones must be retuned in
-- the same change — the acceptance suite pins the shared stats fragments in BOTH files.
SET @CINDER := 900107;
SET @LUMA := 900108;
SET @MOSS := 900109;
SET @VALE := 900110;

DELETE FROM `creature_template_model` WHERE `CreatureID` IN (@CINDER, @LUMA, @MOSS, @VALE);
DELETE FROM `creature_template` WHERE `entry` IN (@CINDER, @LUMA, @MOSS, @VALE);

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
(
  @CINDER, 0, 0, 0, 0, 0, 'Cinder', 'Stormbreak Rival', NULL, 0, 5, 5, 2, 14, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 1, 0, 2.0, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  0.980392, 1, 1, 0, 0, 0, 1, 0, 0, 'stormbreak_rival', 12340
),
(
  @LUMA, 0, 0, 0, 0, 0, 'Luma', 'Stormbreak Rival', NULL, 0, 5, 5, 2, 14, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 1, 0, 2.0, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  0.980392, 1, 1, 0, 0, 0, 1, 0, 0, 'stormbreak_rival', 12340
),
(
  @MOSS, 0, 0, 0, 0, 0, 'Moss', 'Stormbreak Rival', NULL, 0, 5, 5, 2, 14, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 1, 0, 2.0, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  0.980392, 1, 1, 0, 0, 0, 1, 0, 0, 'stormbreak_rival', 12340
),
(
  @VALE, 0, 0, 0, 0, 0, 'Vale', 'Stormbreak Rival', NULL, 0, 5, 5, 2, 14, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 1, 0, 2.0, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  0.980392, 1, 1, 0, 0, 0, 1, 0, 0, 'stormbreak_rival', 12340
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES
(@CINDER, 0, 1141, 1.0, 1.0, 12340),
(@LUMA, 0, 1141, 1.0, 1.0, 12340),
(@MOSS, 0, 1141, 1.0, 1.0, 12340),
(@VALE, 0, 1141, 1.0, 1.0, 12340);
