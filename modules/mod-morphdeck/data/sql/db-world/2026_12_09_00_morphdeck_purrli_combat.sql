-- MorphDeck: make the Purrli (900001) kill reachable at level 1. Found by the WoWee client playtest, 2026-12-06.
-- Separate file: the earlier Purrli files are frozen once applied.
--
-- 1. type 8 (critter) -> 1 (beast) and AIName 'ReactorAI'. As a critter with AIName '' the core picked CritterAI, which
--    flees for 7 s when attacked and then evades home at full health, so a level-1 character or pet could barely
--    finish a level-5, 102 HP Purrli. A non-SmartAI critter is also forced to REACT_PASSIVE
--    (Creature::InitializeReactState), so any other AI on a critter would never hit back and an abandoned pull would
--    keep the player in combat. As a beast with ReactorAI it behaves like any neutral beast: it hits back, chases,
--    and evades by the normal rules. Side effect: it now gives normal kill XP (critters give none). type_flags stays
--    0, so it is not tameable.
-- 2. DamageModifier 0.5 -> 0.25 (its original M0 value): it now hits back, so keep it harmless to a level-1
--    character (about 1.3 damage every 2 s at level 5).
-- 3. flags_extra = CREATURE_FLAG_EXTRA_NO_PLAYER_DAMAGE_REQ (0x00200000 = 2097152; Purrli had no other extra flags,
--    see 2026_07_10_01). Without it, a kill made only by a pet (no damage from the player itself) clears the tap in
--    Unit::Kill (IsDamageEnoughForLootingAndReward), and the bond needs the tap, so the owner got no bond. The tap
--    itself still has to belong to a player or a player's pet.
UPDATE `creature_template` SET `type` = 1, `AIName` = 'ReactorAI', `DamageModifier` = 0.25 WHERE `entry` = 900001;
UPDATE `creature_template` SET `flags_extra` = 2097152 WHERE `entry` = 900001;
