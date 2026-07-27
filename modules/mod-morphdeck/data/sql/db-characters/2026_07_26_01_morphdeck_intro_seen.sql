-- D4: track whether the login intro narration has been shown, so the
-- story beat plays exactly once per character.
SET @col_exists := (
  SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE()
    AND TABLE_NAME = 'character_morphdeck_state'
    AND COLUMN_NAME = 'intro_seen');

SET @ddl := IF(@col_exists = 0,
  'ALTER TABLE `character_morphdeck_state` ADD COLUMN `intro_seen` TINYINT UNSIGNED NOT NULL DEFAULT 0',
  'SELECT 1');

PREPARE stmt FROM @ddl;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
