SELECT `entry`, `name`, `subname` FROM `creature_template` WHERE `entry`=910001;
SELECT `CreatureID`, `CreatureDisplayID`, `DisplayScale`, `Probability` FROM `creature_template_model` WHERE `CreatureID`=910001;
SET @creature_id_column := (
  SELECT CASE WHEN COUNT(*) > 0 THEN 'id1' ELSE 'id' END
  FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME='creature' AND COLUMN_NAME='id1'
);
SET @verify_spawn := CONCAT('SELECT COUNT(*) AS purrli_spawn_rows FROM `creature` WHERE (`guid`=910001) OR (`', @creature_id_column, '`=910001)');
PREPARE verify_stmt FROM @verify_spawn;
EXECUTE verify_stmt;
DEALLOCATE PREPARE verify_stmt;
