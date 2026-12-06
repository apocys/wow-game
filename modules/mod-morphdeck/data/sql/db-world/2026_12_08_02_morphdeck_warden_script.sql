-- MorphDeck M2: Warden Bramblewick gossip script (deck page, Wind Curl re-issue). Separate file because the M1
-- template file is frozen once applied. Without the compiled script the core falls back to DB gossip.
UPDATE `creature_template` SET `ScriptName` = 'npc_morphdeck_warden' WHERE `entry` = 900003;
