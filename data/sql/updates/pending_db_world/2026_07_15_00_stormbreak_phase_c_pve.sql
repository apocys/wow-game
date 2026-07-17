-- Stormbreak Phase C: summon-only PvE pack reusing the verified base wolf model.
-- Storm Marauder is the normal-rank grunt; Storm Warden is the elite anchor.
--
-- Faction 1968 (Gate C7): "Murloc, Winterfin" — verified live from FactionTemplate.dbc as
-- ID=1968 faction=1079 flags=64 ourMask=0 friendlyMask=0 hostileMask=8 enemies=(19) friends=(1079),
-- and Faction.dbc reputationListID(1079)=-1 (no reputation). Combined with the reaction rules in
-- Unit::GetFactionReactionTo / FactionTemplateEntry (Unit.cpp:7218, DBCStructure.h:938) this gives:
--   * mob -> rival bot (faction 14, ourMask=8): hostileMask(8) & 8 => HOSTILE. The pack proximity-
--     aggros rival bots (detection_range 30), so a bot fights back and can land the killing blow —
--     the Gate C7 combat path (RivalAI::JustDied -> pveKillers[mob]=botSlot). This is the reason the
--     former faction 7 failed: 7 was hostile to nobody, so the bot<->mob combat never occurred.
--   * mob -> player (human template ourMask=3): hostileMask(8) & 3 => 0 => NOT hostile => the pack
--     never proximity-aggros players (Gate C4 property preserved).
--   * player -> mob: neutral (ourMask=0, no friendly overlap) AND reputationListID=-1, so the
--     "can't attack a neutral reputation creature" gate (Unit.cpp:10843) does not fire — players
--     read it as neutral (yellow) and can attack it, exactly like the training-dummy faction 7.
--   * mob -> mob (same faction): IsFriendlyTo self-faction short-circuit => FRIENDLY => no infight.
-- It is NOT the monster faction 14 (same value as the rival bot => mutually friendly, no combat),
-- and NOT a reputation faction (which would block the neutral player-attack path).
--
-- AC-09 target profiles (Phase E C18 match-flow tuning): the pack now carries the documented
-- production numbers — Marauder (Gustling profile) 38 HP / ~8 damage, Warden (Craggleam profile)
-- 110 HP / ~15 damage — instead of the level-80 placeholder stats. The placeholder pack (~8k HP
-- per mob) permanently locked all five rivals in PvE combat (zero KILL|owner=bot records across
-- every C17 window; only the two rivals adjacent to a warden ever reached the player to cast),
-- because faction 1968 makes the pack proximity-aggro rival bots. With profile HP a rival ends
-- an intercept in one swing and converges on the player — the AC-04/AC-10 match flow.
-- Exact arithmetic against this tree's creature_classlevelstats (class 1, level 5, exp 2):
--   * HP (corrected in C23): the raw basehp2 at level 5 is 1, but ObjectMgr::LoadCreatureClassLevelStats
--     treats BaseHealth <= 1 as "no data" and falls back to the highest lower-expansion value, so the
--     EFFECTIVE BaseHealth[exp=2] is basehp0 = 102 — the same live-proven fallback the phase-A rival
--     template documents (its HealthModifier 100 spawned 10,200-HP rivals, r118). The original C18
--     "HealthModifier IS the health" derivation missed it, so the pack lived at 3,876/11,220 HP
--     (the C20/C21 finding). health = ceil(102 * HealthModifier) * rank-rate (1.0), so
--     0.372549 -> ceil(37.999998) = exactly 38 and 1.078431 -> ceil(109.999962) = exactly 110.
--   * ExperienceModifier 1 -> 0 (C23): a 38/110-HP pack is killable by a low-level player, and its
--     death must never leak real character XP (AC-06 persistence isolation) — match XP flows only
--     through the module's session model, the same rationale as the phase-A rival's C20 change.
--   * Damage (StatSystem.cpp Creature::CalculateMinMaxDamage): damage_exp2(L5)=1.3708 (min) /
--     x1.5 (max), attackpower=18, BaseVariance=1, BaseAttackTime 2000 => per-hit
--     min=(1.3708+18/14)*2*M, max=(2.0562+18/14)*2*M. M=1.33 => 7.07..8.89 (avg 7.98 ~= 8);
--     M=2.5 => 13.28..16.71 (avg 15.0).
--   * detection_range 30 -> 10: at 30 the whole pack swarmed every rival the moment it spawned
--     (the entire arena is within 30 of the ring); 10 keeps aggro readable — only mobs near a
--     contestant's actual path engage (AC-09 "readable aggro").
SET @MARAUDER := 900103;

DELETE FROM `creature_template_model` WHERE `CreatureID` = @MARAUDER;
DELETE FROM `creature_template` WHERE `entry` = @MARAUDER;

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
  @MARAUDER, 0, 0, 0, 0, 0, 'Storm Marauder', 'Stormbreak Marauder', NULL, 0, 5, 5, 2, 1968, 0,
  1.0, 1.14286, 1.0, 1.0, 10, 0, 0, 1.33, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  0.372549, 1, 1, 0, 0, 0, 1, 0, 0, 'stormbreak_rival', 12340
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@MARAUDER, 0, 1141, 1.0, 1.0, 12340);

-- Storm Warden: elite anchor of the pack — same verified model, larger scale.
SET @WARDEN := 900104;

DELETE FROM `creature_template_model` WHERE `CreatureID` = @WARDEN;
DELETE FROM `creature_template` WHERE `entry` = @WARDEN;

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
  @WARDEN, 0, 0, 0, 0, 0, 'Storm Warden', 'Stormbreak Warden', NULL, 0, 5, 5, 2, 1968, 0,
  1.0, 1.14286, 1.0, 1.0, 10, 1, 0, 2.5, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1,
  1.078431, 1, 1, 0, 0, 0, 1, 0, 0, 'stormbreak_rival', 12340
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@WARDEN, 0, 1141, 1.3, 1.0, 12340);
