-- GM-0 (AI Game Master) — event firehose, append-only gameplay event log.
-- The GM agent reads this stream (never chat) to observe play.
-- Additive and idempotent, same pattern as 2026_07_10_00_morphdeck_state.sql.

CREATE TABLE IF NOT EXISTS `character_morphdeck_events` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `ts` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `v` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `event_type` VARCHAR(32) NOT NULL,
  `player_guid` INT UNSIGNED NOT NULL DEFAULT 0,
  `creature_entry` INT UNSIGNED NOT NULL DEFAULT 0,
  `map` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `zone` INT UNSIGNED NOT NULL DEFAULT 0,
  `x` FLOAT NOT NULL DEFAULT 0,
  `y` FLOAT NOT NULL DEFAULT 0,
  `z` FLOAT NOT NULL DEFAULT 0,
  `payload` VARCHAR(255) NOT NULL DEFAULT '{}',
  PRIMARY KEY (`id`),
  KEY `idx_type_ts` (`event_type`, `ts`),
  KEY `idx_ts` (`ts`),
  KEY `idx_player` (`player_guid`, `ts`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
