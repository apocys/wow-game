-- MorphDeck QA pass: clear the starting hub (-8950, -132, Northshire abbey yard).
--
-- 1) Vanilla wildlife despawn: turkeys, rabbits and diseased wolves wander into
--    the hub, aggro fresh Motes and clutter the first-quest space.
-- 2) Roster mobs (bats/critters, guid 9000100-9000299) placed inside the hub
--    ring made the area unreadable; keep only spawns >= 60m from hub center.
--    Plenty of duplicates of each card remain further out.
-- 3) Duplicate Purrli spawns near the hub confused the Warden's Test target;
--    keep only the quest Purrli at the hub center (guid 9000001).

-- 1) Vanilla wildlife within 120m of the hub.
DELETE FROM `creature`
WHERE `map` = 0
  AND `id` IN (32820, 721, 299, 69)  -- Wild Turkey, Rabbit, Diseased Young/Timber Wolf
  AND SQRT(POW(`position_x` - (-8950), 2) + POW(`position_y` - (-132), 2)) < 120;

-- 2) Roster spawns inside the hub ring.
DELETE FROM `creature`
WHERE `guid` BETWEEN 9000100 AND 9000299
  AND SQRT(POW(`position_x` - (-8950), 2) + POW(`position_y` - (-132), 2)) < 60;

-- 3) Duplicate Purrlis (keep the quest one at hub center).
DELETE FROM `creature`
WHERE `id` = 900001 AND `guid` <> 9000001;

-- 4) The Warden and Purrli were spawned on the exact same coordinates, making
--    the quest giver nearly impossible to click. Separate them.
UPDATE `creature` SET `position_x` = -8944.0, `position_y` = -126.0, `orientation` = 3.9
WHERE `guid` = 9000011;  -- Stormbreak Warden
UPDATE `creature` SET `position_x` = -8952.0, `position_y` = -137.0
WHERE `guid` = 9000001;  -- Purrli

-- 5) Alliance Bell doodad next to Northshire abbey: tolls every hour and
--    spams overlapping BellTollAlliance samples at the hub. Remove it.
DELETE FROM `gameobject` WHERE `guid` = 26743;
DELETE FROM `game_event_gameobject` WHERE `guid` = 26743;
