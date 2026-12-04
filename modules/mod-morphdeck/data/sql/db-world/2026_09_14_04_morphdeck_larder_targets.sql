-- MorphDeck C.3 — Larder room creatures must weaken like Purrli.
--
-- Live finding 2026-09-14 (gate-c3 run 2): Oteri/Faylix/Dewfawn/Terrapin/Pandyre/Hootor answered
-- the Absorb with "it still resists" although they had just been driven to <=20%: with the
-- default (faction-driven) AI and neutral faction 188 they do not fight back, so the moment the
-- player stops swinging they leave combat and OnUnitExitCombat clears the Weakened mark.
-- Purrli/Lilypad already run NullCreatureAI (pure tutorial targets) and absorb fine. The
-- Larder is the same lesson taught nine times: make every roster creature spawned INSIDE the
-- Larder a NullCreatureAI target. Vanilla-world spawns of the same species are untouched
-- (template-level change, but every one of these 8 species is only spawned by the module).
UPDATE `creature_template` SET `AIName` = 'NullCreatureAI', `MovementType` = 0
WHERE `entry` IN (900117, 900116, 900118, 900119, 900121, 900122, 900123, 900124);
UPDATE `creature` SET `MovementType` = 0, `wander_distance` = 0 WHERE `guid` BETWEEN 9000202 AND 9000210;
-- Fading Kits: 17 HP dies to one Swoop crit before the 20% window exists. 0.4 -> 1.2 health.
UPDATE `creature_template` SET `HealthModifier` = 1.2 WHERE `entry` = 900157;
