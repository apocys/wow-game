-- Demozone Creature: Warden Bramblewick (creature template 900000)
-- Zone: demozone (mapId 9000, tile 32,32)
-- Created: 2026-07-12 P3 polish pass
-- Note: WoWee runtime uses creatures.json (not SQL), but this provides
-- AzerothCore server compatibility for hybrid deployments.

DELETE FROM `creature_template` WHERE `entry` = 900000;
INSERT INTO `creature_template` (`entry`, `name`, `subname`, `minlevel`, `maxlevel`,
  `faction`, `npcflag`, `unit_class`, `HealthModifier`, `ManaModifier`,
  `DamageModifier`, `ArmorModifier`, `speed_walk`, `speed_run`, `BaseAttackTime`,
  `unit_flags`, `type`, `type_flags`, `AIName`, `ScriptName`)
VALUES (
  900000,
  'Warden Bramblewick',
  'Shrine Guardian',
  12, 12,
  35,           -- faction: friendly to all
  3,            -- npcflag: gossip+quest giver
  1,            -- unit_class: warrior
  1.2, 0,       -- HealthModifier, ManaModifier
  1.0, 1.0,     -- DamageModifier, ArmorModifier
  1.0, 1.14286, -- speed_walk, speed_run
  2000,          -- BaseAttackTime
  0,             -- unit_flags
  7,             -- type: humanoid
  0,             -- type_flags
  '', ''         -- AIName, ScriptName
);

-- Note: creature 900001 = Purrli (managed by modules/mod-morphdeck, NOT overwritten here).
-- Wind Wisps exist in WoWee-side zone data (creatures.json IDs 8,9,10) but use
-- Purrli (900001) as kill target in AzerothCore since Wind Wisps are WoWee-only.

-- Spawn: Warden Bramblewick in demozone map 9000 (WoWee custom zone)
DELETE FROM `creature` WHERE `guid` = 9000010;
INSERT INTO `creature` (
  `guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
  `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`,
  `spawntimesecs`, `wander_distance`, `currentwaypoint`,
  `curhealth`, `curmana`, `MovementType`,
  `npcflag`, `unit_flags`, `dynamicflags`,
  `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`
) VALUES (
  9000010, 900000, 9000, 0, 0, 1, 1,
  0, 5.0, -140.0, 100.0, 0.0,
  300, 0, 0,
  510, 0, 0,
  0, 0, 0,
  '', 12340, 0, 'MorphDeck P3: Warden Bramblewick — quest NPC at Morph Shrine'
);
