SELECT `entry`, `name`, `subname` FROM `creature_template` WHERE `entry`=910001;
SELECT `DisplayID`, `BoundingRadius`, `CombatReach` FROM `creature_model_info` WHERE `DisplayID`=910001;
SELECT COUNT(*) AS purrli_spawn_rows FROM `creature` WHERE (`guid`=910001) OR (`id1`=910001) OR (`id`=910001);
