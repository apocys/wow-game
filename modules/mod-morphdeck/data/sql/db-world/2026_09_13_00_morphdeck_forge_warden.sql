-- MorphDeck Phase 5 v0 — the Forge Warden (900114) becomes the crafting seam.
-- Script morphdeck_forge_warden lists recipes from morphdeck_forge.h with live
-- fragment counts; it calls PrepareQuestMenu() first so the P8.7 unlock quest
-- at this NPC (900023) keeps its "!". npcflag stays 3 (gossip + questgiver).
UPDATE `creature_template` SET `ScriptName` = 'morphdeck_forge_warden', `npcflag` = 3 WHERE `entry` = 900114;
