-- MorphDeck B.1 — the Cradle Bloom: dress the starter point so "wake beneath
-- the Cradle Bloom" is a place, not a chat line.
--
-- Reuse-first (no client patch): every displayId below is vanilla and present
-- in the local client's GameObjectDisplayInfo.dbc (verified 2026-09-13):
--   367 Shadowglen Moonwell  → the Bloom itself (type 5 generic, scaled 1.4)
--   155 Lunar Fungal Bloom   → four glowing petals at ~4 yd
--   269 Peacebloom           → four small blooms at ~6 yd
-- Entries in the module's 900xxx range; provenance = stock display ids only.
DELETE FROM `gameobject_template` WHERE `entry` IN (900500, 900501, 900502);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`, `AIName`, `ScriptName`, `VerifiedBuild`) VALUES
(900500, 5, 367, 'The Cradle Bloom', '', '', '', 1.4, '', '', 0),
(900501, 5, 155, 'Cradle Petal', '', '', '', 1.3, '', '', 0),
(900502, 5, 269, 'Cradle Sprout', '', '', '', 1.2, '', '', 0);

DELETE FROM `gameobject_template_addon` WHERE `entry` IN (900500, 900501, 900502);
INSERT INTO `gameobject_template_addon` (`entry`, `faction`, `flags`) VALUES (900500, 0, 0), (900501, 0, 0), (900502, 0, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 900500 AND 900508;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(900500, 900500, 0, 12, 9, 1, 1, -8953.00, -128.00, 83.53, 0, 0, 0, 0, 1, 120, 100, 1),
(900501, 900501, 0, 12, 9, 1, 1, -8949.00, -128.00, 83.53, 0, 0, 0, 0, 1, 120, 100, 1),
(900502, 900501, 0, 12, 9, 1, 1, -8957.00, -128.00, 83.53, 0, 0, 0, 0, 1, 120, 100, 1),
(900503, 900501, 0, 12, 9, 1, 1, -8953.00, -124.00, 83.53, 0, 0, 0, 0, 1, 120, 100, 1),
(900504, 900501, 0, 12, 9, 1, 1, -8953.00, -132.00, 83.53, 0, 0, 0, 0, 1, 120, 100, 1),
(900505, 900502, 0, 12, 9, 1, 1, -8948.50, -123.50, 83.53, 0, 0, 0, 0, 1, 120, 100, 1),
(900506, 900502, 0, 12, 9, 1, 1, -8957.50, -123.50, 83.53, 0, 0, 0, 0, 1, 120, 100, 1),
(900507, 900502, 0, 12, 9, 1, 1, -8957.50, -132.50, 83.53, 0, 0, 0, 0, 1, 120, 100, 1),
(900508, 900502, 0, 12, 9, 1, 1, -8948.50, -132.50, 83.53, 0, 0, 0, 0, 1, 120, 100, 1);
