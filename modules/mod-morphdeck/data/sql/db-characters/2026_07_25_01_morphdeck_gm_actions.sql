-- GM-1 (AI Game Master) — actuator audit table, append-only.
-- Every GM action (dry-run or live) lands here BEFORE execution; the result
-- and any inverse (for reverts) are recorded after. Additive and idempotent.

CREATE TABLE IF NOT EXISTS `morphdeck_gm_actions` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `ts` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `batch_id` VARCHAR(64) NOT NULL DEFAULT '',
  `action` VARCHAR(32) NOT NULL,
  `args` VARCHAR(1024) NOT NULL DEFAULT '{}',
  `dry_run` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `status` VARCHAR(16) NOT NULL DEFAULT 'pending',
  `result` VARCHAR(1024) NOT NULL DEFAULT '',
  `inverse` VARCHAR(2048) NOT NULL DEFAULT '',
  `reverted_by` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`),
  KEY `idx_ts` (`ts`),
  KEY `idx_action_ts` (`action`, `ts`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
