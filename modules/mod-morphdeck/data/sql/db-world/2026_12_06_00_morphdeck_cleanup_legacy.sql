-- MorphDeck M0: remove hand-applied legacy content (demozone map 9000, generator Purrli 910001).
-- Pure deletes; re-running is a no-op. Retired IDs: SPEC-00 §2.
DELETE FROM `creature` WHERE `guid` IN (9000010, 910001);
DELETE FROM `creature` WHERE `id` IN (900000, 910001);
DELETE FROM `creature_queststarter` WHERE `quest` = 900002;
DELETE FROM `creature_questender` WHERE `quest` = 900002;
DELETE FROM `quest_template_addon` WHERE `ID` = 900002;
DELETE FROM `quest_template` WHERE `ID` = 900002;
DELETE FROM `creature_template_addon` WHERE `entry` IN (900000, 910001);
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (900000, 910001);
DELETE FROM `creature_template` WHERE `entry` IN (900000, 910001);
DELETE FROM `creature_model_info` WHERE `DisplayID` = 910001;
