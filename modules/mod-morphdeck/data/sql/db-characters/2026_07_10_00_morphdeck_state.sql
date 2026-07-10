-- MorphDeck persistent character state, first schema draft.
-- Kept additive and idempotent for early local dev servers.

CREATE TABLE IF NOT EXISTS `character_morphdeck_state` (
  `guid` INT UNSIGNED NOT NULL,
  `deck_capacity` SMALLINT UNSIGNED NOT NULL DEFAULT 12,
  `wind_curl_energy` SMALLINT UNSIGNED NOT NULL DEFAULT 100,
  `mote_level` SMALLINT UNSIGNED NOT NULL DEFAULT 1,
  `mote_xp` INT UNSIGNED NOT NULL DEFAULT 0,
  `active_form` VARCHAR(64) NOT NULL DEFAULT 'Mote',
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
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
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`guid`, `fragment_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
