-- 2026_07_26_02: declutter the Northshire starting point.
-- 1) Remove the 11-creature demo display circle (900116..900126) that ringed
--    the player spawn — they were showcase spawns, not quest content.
-- 2) Remove roster wildlife spawns (900300..900430) within ~200yd of the
--    start point so the first-login experience is focused on the quest NPCs.
-- 3) Remove every bat-family roster spawn ("Wind Gust*Bat" templates) —
--    reported as visual noise.
-- Quest-critical NPCs are untouched: Purrli (900001), Stormbreak Warden
-- (900111), Fading Nest (900112), Sable (900113), Forge Warden (900114),
-- Sky-Nest Alpha (900115), Hungerlings (900150), Hungermaw chain (90015x).

DELETE FROM `creature` WHERE `id` BETWEEN 900116 AND 900126;

DELETE FROM `creature`
WHERE `id` BETWEEN 900300 AND 900430
  AND `map` = 0
  AND ABS(`position_x` - (-8950)) < 200
  AND ABS(`position_y` - (-132)) < 200;

DELETE c FROM `creature` c
JOIN `creature_template` ct ON ct.`entry` = c.`id`
WHERE c.`id` BETWEEN 900300 AND 900430
  AND ct.`subname` LIKE '%Bat%';
