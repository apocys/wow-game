-- Stormbreak P1.1: the Warden gatekeeper NPC — first command-free player entry route.
--
-- Template entry 900111 (module range; next free after the Stormbreak roster 900100–900110,
-- pinned by StormbreakGateTest). ScriptName 'stormbreak_warden_gate' binds the gossip
-- CreatureScript in stormbreak_phase_a.cpp; the menu reuses the exact accepted
-- enter/leave transitions, so no match logic lives in content.
--
-- Reuse-first, zero new-asset risk:
--   * Display 1141 is the ONLY humanoid display runtime-proven to render in the WoWee
--     client (rival roster, C24 live captures); the Warden reuses it at a larger scale
--     so the gatekeeper reads as kin to the rivals it admits you against.
--   * faction 35 (friendly to all), npcflag 1 (gossip) — base-data conventions
--     (cf. base creature_template gossip NPCs, e.g. entry 14822 'Sayge').
--
-- Spawn coordinate is EVIDENCE-BASED, not guessed: -8949.95,-132.49,83.53 (map 0,
-- zone 12, area 87) is double-proven ground — the Purrli demo spawn
-- (2026_07_10_01_morphdeck_purrli_world.sql) stands there and the C8 runtime evidence
-- pins the test character's homebind to the same point. It co-locates with the Purrli
-- demo spawn (guid 9000001, a 0.75-scale wandering cat) — accepted deliberately: any
-- offset would use an unverified ground Z. Placement polish (a few yards of separation
-- once live ground height is observed in-world) is deferred to the P1.1 runtime QA
-- slice rather than guessed here.

SET @WARDEN_ENTRY := 900111;
SET @WARDEN_GUID  := 9000011;

DELETE FROM `creature` WHERE `guid` = @WARDEN_GUID;
DELETE FROM `creature_template_model` WHERE `CreatureID` = @WARDEN_ENTRY;
DELETE FROM `creature_template` WHERE `entry` = @WARDEN_ENTRY;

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
  @WARDEN_ENTRY, 0, 0, 0, 0, 0,
  'Stormbreak Warden', 'Gatekeeper of the Stormbreak', NULL, 0, 60, 60, 0, 35, 1,
  1.0, 1.14286, 1.0, 1.0, 20, 0, 0,
  1.0, 2000, 2000, 1, 1, 1,
  768, 2048, 0, 0, 7, 0, 0, 0,
  0, 0, 0, 0, 0, '', 0, 1,
  1.0, 1, 1, 1, 0, 0,
  1, 0, 0, 'stormbreak_warden_gate', 12340
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (@WARDEN_ENTRY, 0, 1141, 1.25, 1.0, 12340);

-- Demo-hub spawn at the double-evidenced Northshire point (see header). Stationary
-- (MovementType 0, wander 0) so the gatekeeper is always exactly where evidence says.
INSERT INTO `creature` (
  `guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`,
  `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
  `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
  `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`
) VALUES (
  @WARDEN_GUID, @WARDEN_ENTRY, 0, 12, 87, 1, 1, 0,
  -8949.95, -132.49, 83.53, 3.14159, 300, 0,
  0, 1, 0, 0, 0, 0, 0,
  '', 12340, 0, 'Stormbreak P1.1: Warden gatekeeper — command-free arena entry'
);
