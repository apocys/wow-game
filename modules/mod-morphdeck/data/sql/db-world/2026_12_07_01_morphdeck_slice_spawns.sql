-- MorphDeck M1: slice spawns (SPEC-M1 §4). Northshire Valley (map 0) and Valley of Trials (map 1).
-- Coordinates derived from stock spawns in data/sql/base/db_world/creature.sql; zoneId/areaId 0 (core computes).
-- Northshire Purrli 9000001-9000003 belong to 2026_07_12_00 and are not touched here.
DELETE FROM `creature` WHERE `guid` IN (9000004, 9000005, 9000006, 9000020, 9000021, 9000030, 9000031, 9000032, 9000033, 9000034, 9000035, 9000036, 9000037, 9000038, 9000039);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `Comment`) VALUES
(9000020, 900003, 0, 0, 0, 1, 1, 0, -8944.50, -137.20, 83.65, 3.33, 60, 0, 0, 'MorphDeck M1: Warden Bramblewick (Northshire Valley)'),
(9000030, 900002, 0, 0, 0, 1, 1, 0, -8967.20, -84.60, 87.20, 3.97, 90, 6, 1, 'MorphDeck M1: Thornback (Northshire Valley)'),
(9000031, 900002, 0, 0, 0, 1, 1, 0, -8949.10, -80.90, 88.40, 5.93, 90, 6, 1, 'MorphDeck M1: Thornback (Northshire Valley)'),
(9000032, 900002, 0, 0, 0, 1, 1, 0, -8915.70, -70.90, 88.40, 5.72, 90, 6, 1, 'MorphDeck M1: Thornback (Northshire Valley)'),
(9000033, 900002, 0, 0, 0, 1, 1, 0, -8916.30, -49.70, 88.00, 0.30, 90, 6, 1, 'MorphDeck M1: Thornback (Northshire Valley)'),
(9000034, 900002, 0, 0, 0, 1, 1, 0, -8884.00, -82.50, 85.40, 1.99, 90, 6, 1, 'MorphDeck M1: Thornback (Northshire Valley)'),
(9000021, 900003, 1, 0, 0, 1, 1, 0, -606.00, -4249.50, 39.10, 3.28, 60, 0, 0, 'MorphDeck M1: Warden Bramblewick (Valley of Trials)'),
(9000035, 900002, 1, 0, 0, 1, 1, 0, -672.70, -4347.40, 44.70, 0.50, 90, 6, 1, 'MorphDeck M1: Thornback (Valley of Trials)'),
(9000036, 900002, 1, 0, 0, 1, 1, 0, -546.20, -4418.30, 42.20, 5.21, 90, 6, 1, 'MorphDeck M1: Thornback (Valley of Trials)'),
(9000037, 900002, 1, 0, 0, 1, 1, 0, -482.50, -4378.50, 48.40, 4.28, 90, 6, 1, 'MorphDeck M1: Thornback (Valley of Trials)'),
(9000038, 900002, 1, 0, 0, 1, 1, 0, -677.90, -4281.80, 40.10, 1.85, 90, 6, 1, 'MorphDeck M1: Thornback (Valley of Trials)'),
(9000039, 900002, 1, 0, 0, 1, 1, 0, -449.90, -4419.00, 50.50, 4.97, 90, 6, 1, 'MorphDeck M1: Thornback (Valley of Trials)'),
(9000004, 900001, 1, 0, 0, 1, 1, 0, -614.00, -4257.50, 39.10, 0.00, 60, 5, 1, 'MorphDeck M1: Purrli (Valley of Trials)'),
(9000005, 900001, 1, 0, 0, 1, 1, 0, -683.90, -4287.80, 40.10, 2.40, 60, 5, 1, 'MorphDeck M1: Purrli (Valley of Trials)'),
(9000006, 900001, 1, 0, 0, 1, 1, 0, -669.70, -4353.40, 44.70, 1.10, 60, 8, 1, 'MorphDeck M1: Purrli (Valley of Trials)');
