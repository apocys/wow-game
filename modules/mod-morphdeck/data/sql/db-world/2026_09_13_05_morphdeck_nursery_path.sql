-- MorphDeck C.1 — the Sky Nursery opening chain is a PATH, not a pile.
--
-- Live finding 2026-09-13: Fading Nest (900112), Sable (900113) and the Forge
-- Warden (900114) all stood on the same 5-yd spot as Purrli, 5 yd from the
-- Cradle Bloom. Six quests were six clicks without moving. Spread them along
-- the abbey approach so each beat is a short walk with something to see:
--   Fading Nest   -8929,-148  (z 81.8 — vanilla 26752 stands there)   ~20 yd from the Bloom, "the nest is being unwritten"
--   Sable         -8919,-135  (z 80.5 — vanilla 26747)                ~33 yd, the Gaunt waits by the road
--   Forge Warden  -8950,-109  (z 83.3 — vanilla 26740 row)            ~28 yd, the forge at the abbey wall
-- The Stormbreak Warden stays at the Bloom (start/end of the loop); the
-- Sky-Nest Alpha guards the cat nest (2026_09_13_04).
UPDATE `creature` SET `position_x` = -8929, `position_y` = -148, `position_z` = 81.8, `orientation` = 2.0 WHERE `id` = 900112;
UPDATE `creature` SET `position_x` = -8919, `position_y` = -135, `position_z` = 80.5, `orientation` = 3.1 WHERE `id` = 900113;
UPDATE `creature` SET `position_x` = -8950, `position_y` = -109, `position_z` = 83.3, `orientation` = 4.7 WHERE `id` = 900114;
