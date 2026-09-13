-- MorphDeck B.2 — Purrli tuned for the FIRST absorb (0-3 min beat).
--
-- Live finding 2026-09-13: Purrli was still faction 7 (Creature, hostile
-- aggro) at level 5 with a 1.0 damage modifier; a level-1 Mote engaging it
-- died in ~20s (PLAYER HP 34 -> 22 -> 12 -> 0 on the probe) before it could
-- weaken it to the 20% absorb window. Every other roster creature ships at
-- faction 188 (neutral, no aggro) with 0.5 damage. Align Purrli with the
-- roster so the opening beat is a fight the player starts and survives:
--   faction 188 (neutral) — it only fights back
--   level 2 (gives ~30 HP: a level-1 Mote weakens it in ~8 white hits)
--   damage 0.5
UPDATE `creature_template`
SET `faction` = 188, `minlevel` = 2, `maxlevel` = 2, `DamageModifier` = 0.5, `HealthModifier` = 0.6
WHERE `entry` = 900001;
