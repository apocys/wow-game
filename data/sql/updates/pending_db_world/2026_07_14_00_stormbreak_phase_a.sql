-- Stormbreak Phase A: one summon-only arena rival using a verified base wolf model.
--
-- AC-05 shared contestant vitals (Phase E C20 match-resolution slice): the rival now carries
-- the shared 100-HP ruleset instead of the level-80 placeholder (HealthModifier 3.0 at
-- level 80 exp 2 = 37,800 HP — under which eliminations, victory, and autonomous termination
-- could never resolve through combat; C19's VICTORY was storm-driven). Exact arithmetic
-- against this tree's creature_classlevelstats (class 1, level 5, exp 2):
--   * HP: the raw basehp2 at level 5 is 1, but ObjectMgr::LoadCreatureClassLevelStats treats
--     BaseHealth <= 1 as "no data" and falls back to the highest lower-expansion value, so the
--     EFFECTIVE BaseHealth[exp=2] is basehp0 = 102 (live-proven: HealthModifier 100 spawned
--     10,200-HP rivals, r118 raw run). health = ceil(102 * HealthModifier) * rank-rate (1.0),
--     so HealthModifier 0.980392 gives ceil(99.9999984) = exactly 100 = Progression::BaseMaxHp.
--     (The C18 "HealthModifier IS the health" derivation for the PvE pack missed this fallback;
--     the pack's true live pools are 102x its modifiers — recorded as a known discrepancy.)
--     Level-ups then grow the live creature to the model ceiling (+12/level) server-side, so
--     the model stays the one vitals authority.
--   * Damage (StatSystem.cpp Creature::CalculateMinMaxDamage): per-hit
--     min=(1.3708+18/14)*2*M = 5.313*M, max=(2.0562+18/14)*2*M = 6.684*M; M=2.0 gives
--     10.63..13.37, avg 12.0 — the AC-05 basic-attack profile (12 damage) at the native
--     2000 ms swing (evidence-backed cadence adaptation, the same mapping C18 used for the
--     Gustling/Craggleam profiles).
--   * ExperienceModifier 1 -> 0: a 100-HP level-5 rival is now killable by a low-level
--     player, and its death must never leak real character XP (AC-06 persistence isolation);
--     match XP flows only through the module's session model.
--   * The storm needs no retune: Storm::TickDamage is percent-of-max by design (C19).
SET @ENTRY := 900100;

DELETE FROM `creature_template` WHERE `entry` = @ENTRY;
INSERT INTO `creature_template` (
  `entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
  `name`, `subname`, `IconName`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`,
  `speed_walk`, `speed_run`, `speed_swim`, `speed_flight`, `detection_range`, `rank`, `dmgschool`,
  `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
  `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`, `pickpocketloot`,
  `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`, `MovementType`, `HoverHeight`,
  `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`, `RacialLeader`, `movementId`,
  `RegenHealth`, `CreatureImmunitiesId`, `flags_extra`, `ScriptName`, `VerifiedBuild`
) VALUES (
  @ENTRY, 0, 0, 0, 0, 0, 'Brin', 'Stormbreak Rival', NULL, 0, 5, 5, 2, 14, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 1, 0, 2.0, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  0.980392, 1, 1, 0, 0, 0, 1, 0, 0, 'stormbreak_rival', 12340
);

DELETE FROM `creature_template_model` WHERE `CreatureID` = @ENTRY;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@ENTRY, 0, 1141, 1.0, 1.0, 12340);

-- Stormbreak boundary marker: visible, inert, untargetable summon-only storm pillars.
-- C17 (AC-11): the original display 11686 is the invisible-trigger model (CreatureDisplayInfo
-- row 11686 -> CreatureModelData 1731, empty texture) so the ring never actually rendered.
-- Display 5187 is the air-elemental vortex (model 591, Creature\AirElemental\AirElemental.mdx,
-- opacity 255) — a visible swirling wind pillar; DisplayScale 1.75 makes the ring readable
-- from across the arena.
SET @BOUNDARY := 900101;

DELETE FROM `creature_template` WHERE `entry` = @BOUNDARY;
INSERT INTO `creature_template` (
  `entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
  `name`, `subname`, `IconName`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`,
  `speed_walk`, `speed_run`, `speed_swim`, `speed_flight`, `detection_range`, `rank`, `dmgschool`,
  `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
  `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`, `pickpocketloot`,
  `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`, `MovementType`, `HoverHeight`,
  `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`, `RacialLeader`, `movementId`,
  `RegenHealth`, `CreatureImmunitiesId`, `flags_extra`, `ScriptName`, `VerifiedBuild`
) VALUES (
  @BOUNDARY, 0, 0, 0, 0, 0, 'Storm Boundary', '', NULL, 0, 1, 1, 2, 35, 0,
  1.0, 1.0, 1.0, 1.0, 0, 0, 0, 0, 2000, 2000, 1, 1, 1,
  33554434, 2048, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  1, 1, 1, 1, 0, 0, 0, 0, 0, '', 12340
);

DELETE FROM `creature_template_model` WHERE `CreatureID` = @BOUNDARY;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@BOUNDARY, 0, 5187, 1.75, 1.0, 12340);

-- Stormbreak Storm Wisp: fragile summon-only elemental consumed to rank up Gale Arc.
-- The wisp is a PICKUP, not a combatant: the player kills it to bank a Gale Arc rank, and it must
-- never fight back. The original level 80 + hostile faction 14 + default AI made it exactly the
-- opposite — observed live one-shotting the level-5 contestants and the player for 364–429 damage
-- (player max hp is 136), which ended matches at time_ms~1000 with zero player agency. It is now
-- levelled with the rest of the roster and pinned passive: `NullCreatureAI` keeps it from ever
-- selecting a victim, and CREATURE_FLAG_EXTRA_CANNOT_ENTER_COMBAT (0x2000) guarantees it even if
-- something later assigns it an aggressive AI. Both leave it fully attackable and killable, which
-- is what ConsumeDeadWisps needs.
SET @WISP := 900102;

DELETE FROM `creature_template` WHERE `entry` = @WISP;
INSERT INTO `creature_template` (
  `entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
  `name`, `subname`, `IconName`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`,
  `speed_walk`, `speed_run`, `speed_swim`, `speed_flight`, `detection_range`, `rank`, `dmgschool`,
  `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
  `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`, `pickpocketloot`,
  `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`, `MovementType`, `HoverHeight`,
  `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`, `RacialLeader`, `movementId`,
  `RegenHealth`, `CreatureImmunitiesId`, `flags_extra`, `ScriptName`, `VerifiedBuild`
) VALUES (
  @WISP, 0, 0, 0, 0, 0, 'Storm Wisp', 'Stormbreak Wisp', NULL, 0, 5, 5, 2, 14, 0,
  1.0, 1.14286, 1.0, 1.0, 30, 0, 0, 0.5, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 'NullCreatureAI', 0, 1,
  0.5, 1, 1, 1, 0, 0, 1, 0, 8192, '', 12340
);

DELETE FROM `creature_template_model` WHERE `CreatureID` = @WISP;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@WISP, 0, 4449, 1.0, 1.0, 12340);
