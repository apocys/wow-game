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
  35,           -- faction: friendly
  2,            -- npcflag: quest giver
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

-- Wind Wisp (creature template 900001 — used as quest objective)
DELETE FROM `creature_template` WHERE `entry` = 900001;
INSERT INTO `creature_template` (`entry`, `name`, `subname`, `minlevel`, `maxlevel`,
  `faction`, `npcflag`, `unit_class`, `HealthModifier`, `ManaModifier`,
  `DamageModifier`, `ArmorModifier`, `speed_walk`, `speed_run`, `BaseAttackTime`,
  `unit_flags`, `type`, `type_flags`, `AIName`, `ScriptName`)
VALUES (
  900001,
  'Wind Wisp',
  NULL,
  3, 3,
  35,           -- faction: friendly
  0,            -- npcflag: none
  1,            -- unit_class: warrior
  0.5, 0,       -- HealthModifier, ManaModifier
  0.8, 0.8,     -- DamageModifier, ArmorModifier
  1.0, 1.14286, -- speed_walk, speed_run
  2000,          -- BaseAttackTime
  0,             -- unit_flags
  4,             -- type: elemental
  0,             -- type_flags
  '', ''         -- AIName, ScriptName
);

-- Purrli (creature template 900002 — mascot cat)
DELETE FROM `creature_template` WHERE `entry` = 900002;
INSERT INTO `creature_template` (`entry`, `name`, `subname`, `minlevel`, `maxlevel`,
  `faction`, `npcflag`, `unit_class`, `HealthModifier`, `ManaModifier`,
  `DamageModifier`, `ArmorModifier`, `speed_walk`, `speed_run`, `BaseAttackTime`,
  `unit_flags`, `type`, `type_flags`, `AIName`, `ScriptName`)
VALUES (
  900002,
  'Purrli',
  'Forest Companion',
  5, 5,
  35,           -- faction: friendly
  0,            -- npcflag: none
  1,            -- unit_class: warrior
  1.0, 0,       -- HealthModifier, ManaModifier
  0.8, 0.8,     -- DamageModifier, ArmorModifier
  1.0, 1.14286, -- speed_walk, speed_run
  2000,          -- BaseAttackTime
  0,             -- unit_flags
  1,             -- type: beast
  0,             -- type_flags
  '', ''         -- AIName, ScriptName
);
