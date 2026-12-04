-- GM-4.2 — nest lifecycle tracking columns (idempotent).
-- state_since: when the current state was entered (warning-window clock).
-- Applied to acore_characters.

SET @col := (SELECT COUNT(*) FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'morphdeck_nests'
    AND COLUMN_NAME = 'state_since');
SET @ddl := IF(@col = 0,
  'ALTER TABLE morphdeck_nests ADD COLUMN state_since TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP',
  'SELECT 1');
PREPARE stmt FROM @ddl; EXECUTE stmt; DEALLOCATE PREPARE stmt;
