-- MorphDeck C — the Sky-Nest Alpha is a destination, not a spawn-point decoration.
--
-- Live finding 2026-09-13: 900115 stood at (-8950,-132), 5 yd from the Cradle
-- Bloom, stacked on Sable / the Forge Warden / the Fading Nest — a level-3 cat
-- with 0.5 health mod. "Face the alpha of the Wind Curl cats" (900005) was a
-- 10-second click at the spawn.
--
-- Fix: the alpha guards the cat family nest (morphdeck_nests fam_cat is at
-- -8769,-254 — ~215 yd walk from the cradle, a real 90-second journey), and
-- reads as an alpha: level 4, 2.5x health, 0.8 damage, neutral (fight it on
-- purpose, not ambushed). Ground proof: nest ring already spawns roster cats
-- at z 81 there (2026_07_25 nests SQL).
UPDATE `creature_template`
SET `minlevel` = 4, `maxlevel` = 4, `HealthModifier` = 2.5, `DamageModifier` = 0.8, `faction` = 188, `rank` = 1
WHERE `entry` = 900115;
UPDATE `creature` SET `position_x` = -8769, `position_y` = -254, `position_z` = 81.0, `spawntimesecs` = 120 WHERE `id` = 900115;
