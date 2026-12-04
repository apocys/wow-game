-- MorphDeck C.1 — the Sky-Nest Alpha needs an AI.
--
-- Live finding 2026-09-13 (probe at the cat nest, 3 runs): with no AIName the
-- alpha has no combat brain — it stutter-steps 15-20 yd from the player,
-- takes 5-10 damage, evades and heals to full. Same for every roster creature
-- that ships without AIName. Give the alpha SmartAI (stock melee chase-and-
-- fight, evade only on leash) and the template's MovementType 0 so it holds
-- the nest.
UPDATE `creature_template` SET `AIName` = 'SmartAI', `MovementType` = 0 WHERE `entry` = 900115;
-- A single SmartAI row is enough to give it the default chase-and-melee brain;
-- this one makes it roar when first attacked (feedback that the fight started).
DELETE FROM `smart_scripts` WHERE `entryorguid` = 900115 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(900115, 0, 0, 0, 4, 0, 100, 0, 0, 0, 0, 0, 5, 15, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Sky-Nest Alpha - On Aggro - Roar emote');
