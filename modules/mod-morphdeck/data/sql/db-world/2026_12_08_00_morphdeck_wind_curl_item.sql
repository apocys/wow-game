-- MorphDeck M2: Wind Curl item (SPEC-M2 §4.1). On use casts stock spell 50216 "Zephyr" (+50% run speed, 10 s),
-- which no stock item uses: the core keeps item cooldowns per spell id, so sharing a potion's spell (2379) would
-- make Wind Curl and Swiftness Potion block each other. Item-level cooldown 30 s, spell category 0 (no shared
-- category cooldown). Icon 13291 from stock item 6894 (Whirlwind Heart).
-- Unused spell slots keep their schema default of -1 for spellcooldown_N / spellcategorycooldown_N.
DELETE FROM `item_template` WHERE `entry` = 900203;
INSERT INTO `item_template` (`entry`, `class`, `subclass`, `SoundOverrideSubclass`, `name`, `displayid`, `Quality`,
    `BuyCount`, `InventoryType`, `AllowableClass`, `AllowableRace`, `ItemLevel`, `RequiredLevel`, `maxcount`,
    `stackable`, `spellid_1`, `spelltrigger_1`, `spellcharges_1`, `spellppmRate_1`, `spellcooldown_1`,
    `spellcategory_1`, `spellcategorycooldown_1`, `bonding`, `description`, `Material`, `VerifiedBuild`) VALUES
(900203, 15, 0, -1, 'Wind Curl', 13291, 2, 1, 0, -1, -1, 5, 1, 1, 1, 50216, 0, 0, 0, 30000, 0, -1, 1, 'Purrli''s bond, curled into a breath of wind. Each use spends Wind Curl energy.', 4, 0);
