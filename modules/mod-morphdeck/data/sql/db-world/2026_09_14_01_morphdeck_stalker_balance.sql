-- MorphDeck C.2 — the Hungermaw Stalker must be a winnable capstone for a level-3 Mote.
--
-- Live finding 2026-09-14 (gate runs 6-7 + isolated probe): Stalker 129 HP hitting 2-3 every
-- 2 s vs a Mote with 102 HP hitting 2-3 every 2 s -> pure DPS race the player loses every time
-- (102 -> 6 HP with the Stalker still at 43). Crafted Wind Curl cannot rescue it (see B.4).
-- Target: ~85 HP / ~1.2 dmg per swing -> a 60-70 s fight the Mote finishes around 40% HP.
UPDATE `creature_template` SET `HealthModifier` = 1.0, `DamageModifier` = 0.35 WHERE `entry` = 900152;
