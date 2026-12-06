-- MorphDeck M0: character state schema v1 -> v2 (SPEC-M0 §3).
-- v1 tables first, in their original shape, so this also works if the v1 file never ran.
CREATE TABLE IF NOT EXISTS `character_morphdeck_state` (
    `guid` INT UNSIGNED NOT NULL,
    `deck_capacity` SMALLINT UNSIGNED NOT NULL DEFAULT 12,
    `wind_curl_energy` SMALLINT UNSIGNED NOT NULL DEFAULT 100,
    `mote_level` SMALLINT UNSIGNED NOT NULL DEFAULT 1,
    `mote_xp` INT UNSIGNED NOT NULL DEFAULT 0,
    `active_form` VARCHAR(64) NOT NULL DEFAULT 'Mote',
    `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE
        CURRENT_TIMESTAMP,
    PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `character_morphdeck_cards` (
    `guid` INT UNSIGNED NOT NULL,
    `card_id` INT UNSIGNED NOT NULL,
    `creature_entry` INT UNSIGNED NOT NULL,
    `card_name` VARCHAR(64) NOT NULL,
    `absorbed_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (`guid`, `card_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `character_morphdeck_fragments` (
    `guid` INT UNSIGNED NOT NULL,
    `fragment_id` INT UNSIGNED NOT NULL,
    `fragment_name` VARCHAR(64) NOT NULL,
    `quantity` INT UNSIGNED NOT NULL DEFAULT 1,
    `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE
        CURRENT_TIMESTAMP,
    PRIMARY KEY (`guid`, `fragment_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- v2: energy timestamp (unix seconds of the last energy write; 0 = never written).
SET @morphdeck_ddl := IF(EXISTS(SELECT 1 FROM `information_schema`.`COLUMNS` WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'character_morphdeck_state' AND `COLUMN_NAME` = 'wind_curl_energy_ts'), 'DO 0', 'ALTER TABLE `character_morphdeck_state` ADD COLUMN `wind_curl_energy_ts` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `wind_curl_energy`');
PREPARE morphdeck_stmt FROM @morphdeck_ddl;
EXECUTE morphdeck_stmt;
DEALLOCATE PREPARE morphdeck_stmt;

-- v2: names are static (morphdeck_defs.h); module SQL writes integers only (SPEC-00 §4.1.2).
SET @morphdeck_ddl := IF(EXISTS(SELECT 1 FROM `information_schema`.`COLUMNS` WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'character_morphdeck_cards' AND `COLUMN_NAME` = 'card_name'), 'ALTER TABLE `character_morphdeck_cards` DROP COLUMN `card_name`', 'DO 0');
PREPARE morphdeck_stmt FROM @morphdeck_ddl;
EXECUTE morphdeck_stmt;
DEALLOCATE PREPARE morphdeck_stmt;

SET @morphdeck_ddl := IF(EXISTS(SELECT 1 FROM `information_schema`.`COLUMNS` WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'character_morphdeck_fragments' AND `COLUMN_NAME` = 'fragment_name'), 'ALTER TABLE `character_morphdeck_fragments` DROP COLUMN `fragment_name`', 'DO 0');
PREPARE morphdeck_stmt FROM @morphdeck_ddl;
EXECUTE morphdeck_stmt;
DEALLOCATE PREPARE morphdeck_stmt;

-- Retired quest 900002 (map 9000 demozone) must not be sent to clients.
DELETE FROM `character_queststatus` WHERE `quest` = 900002;
DELETE FROM `character_queststatus_rewarded` WHERE `quest` = 900002;
