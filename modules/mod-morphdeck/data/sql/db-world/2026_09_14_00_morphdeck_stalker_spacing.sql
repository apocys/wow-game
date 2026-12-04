-- MorphDeck C.2 — the Hungermaw Stalker must not chain-aggro during "Hunger Made Flesh".
--
-- Live finding 2026-09-14 (gate run 5): with the Stalker (900152, level 4) 12 yd from the
-- Hungerling pack at (-8800,-128), it joined every pack fight and did all the damage
-- (2-3 per swing vs 0 from the Hungerlings) — the level-2 Mote died at 1/4 kills.
-- Fix is PLACE again: 40 yd further east/south in the same wolf field, still clear of
-- faction 11/12 NPCs (nearest Kobold Worker at -8727,-134 is 38 yd away).
UPDATE `creature` SET `position_x` = -8765, `position_y` = -140, `position_z` = 82.0, `wander_distance` = 3 WHERE `id` = 900152;
