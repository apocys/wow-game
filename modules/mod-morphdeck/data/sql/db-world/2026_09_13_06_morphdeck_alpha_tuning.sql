-- MorphDeck C.1 — Sky-Nest Alpha tuned against a real level-1/2 Mote.
--
-- Live finding 2026-09-13 (probe at the cat nest): with HealthModifier 2.5 the
-- alpha had 215 HP; a Mote white-hitting for 4-8 per swing took it to 192 and
-- then the neutral alpha leashed and healed to full. The "face the alpha"
-- beat is meant to be a 30-45 s fight that Wind Curl (the freshly forged
-- Raptor Strike) visibly shortens — not a wall.
--   HealthModifier 2.5 -> 1.1  (~95 HP at level 4)
--   DamageModifier 0.8 -> 0.6
-- Faction stays 188 (neutral); the hp=215 reset seen in the log was the
-- alpha evading after the probe's target dropped out of melee range, which a
-- player who keeps swinging does not trigger.
UPDATE `creature_template`
SET `HealthModifier` = 1.1, `DamageModifier` = 0.6
WHERE `entry` = 900115;
-- It stands its ground at the nest (no 5-yd random wander): a guardian, and
-- a stable melee target for a first-hour player.
UPDATE `creature` SET `MovementType` = 0, `wander_distance` = 0 WHERE `id` = 900115;
