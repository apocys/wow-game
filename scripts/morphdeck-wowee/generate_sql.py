#!/usr/bin/env python3
from __future__ import annotations
import re
from pathlib import Path
from generate_catalog import tiny_yaml
ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/'content/creatures/purrli.yaml'; OUT=ROOT/'dist/sql/world/2026_07_11_00_morphdeck_purrli.sql'; VERIFY=ROOT/'dist/sql/world/verify_morphdeck_purrli.sql'; EVID=ROOT/'docs/morphdeck-wowee/evidence/P6/sql-build.log'

def q(s): return "'"+str(s).replace("'","''")+"'"

def main():
    d=tiny_yaml(SRC.read_text()); s=d['stats']; sp=d['spawn']; e=d['entry']; mid=d['model_id']
    OUT.parent.mkdir(parents=True,exist_ok=True); EVID.parent.mkdir(parents=True,exist_ok=True)
    sql=f'''-- MorphDeck clean/original Purrli AzerothCore SQL candidate.
-- Idempotent and schema-drift aware for creature_template model columns.
SET @ENTRY := {e};
SET @MODEL := {mid};
SET @ACORE_DISPLAY_ID := 5555;
SET @GUID := {e};

-- creature.id vs creature.id1/id2/id3 drift: choose at import time using information_schema.
SET @creature_id_column := (
  SELECT CASE WHEN COUNT(*) > 0 THEN 'id1' ELSE 'id' END
  FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME='creature' AND COLUMN_NAME='id1'
);
SET @delete_creature := CONCAT('DELETE FROM `creature` WHERE `guid`=? OR `', @creature_id_column, '`=?');
PREPARE delete_stmt FROM @delete_creature;
EXECUTE delete_stmt USING @GUID, @ENTRY;
DEALLOCATE PREPARE delete_stmt;
DELETE FROM `creature_template_addon` WHERE `entry`=@ENTRY;
DELETE FROM `creature_template_model` WHERE `CreatureID`=@ENTRY;
DELETE FROM `creature_template` WHERE `entry`=@ENTRY;
-- Keep @MODEL as the clean catalog model id. AzerothCore runtime uses a verified in-client cat display id.
DELETE FROM `creature_template_model` WHERE `CreatureID`=@ENTRY;

INSERT INTO `creature_template` (
  `entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
  `name`, `subname`, `IconName`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`,
  `speed_walk`, `speed_run`, `speed_swim`, `speed_flight`, `detection_range`, `rank`, `dmgschool`,
  `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
  `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`, `pickpocketloot`,
  `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`, `MovementType`, `HoverHeight`,
  `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`, `RacialLeader`, `movementId`,
  `RegenHealth`, `CreatureImmunitiesId`, `flags_extra`, `ScriptName`, `VerifiedBuild`
) VALUES (
  @ENTRY, 0, 0, 0, 0, 0,
  {q(d['name'])}, {q(d['subname'])}, NULL, 0, {s['level']}, {s['level']}, 0, {s['faction']}, {s['npcflag']},
  {s['speed_walk']}, {s['speed_run']}, 1.0, 1.0, 18, 0, 0,
  0.25, 2000, 2000, 1, 1, 1,
  0, 2048, 0, 0, 1, 0, 0, 0,
  0, 0, 0, 0, 0, '', 1, 1,
  1, 1, 1, 1, 0, 0,
  1, 0, 0, '', 0
);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(@ENTRY, 0, @ACORE_DISPLAY_ID, {s['scale']}, 1.0, 0);

INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(@ENTRY, 0, 0, 0, 1, 0, 0, NULL);

SET @insert_creature := IF(@creature_id_column='id1',
  'INSERT INTO `creature` (`guid`,`id1`,`id2`,`id3`,`map`,`zoneId`,`areaId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES (?, ?, 0, 0, ?, ?, 0, ?, ?, ?, ?, 300, 3, 1)',
  'INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES (?, ?, ?, ?, 0, ?, ?, ?, ?, 300, 3, 1)'
);
PREPARE stmt FROM @insert_creature;
SET @map := {sp['map']}; SET @zone := {sp['zone']}; SET @x := {sp['position_x']}; SET @y := {sp['position_y']}; SET @z := {sp['position_z']}; SET @o := {sp['orientation']};
EXECUTE stmt USING @GUID, @ENTRY, @map, @zone, @x, @y, @z, @o;
DEALLOCATE PREPARE stmt;
'''
    OUT.write_text(sql)
    VERIFY.write_text(f'''SELECT `entry`, `name`, `subname` FROM `creature_template` WHERE `entry`={e};
SELECT `CreatureID`, `CreatureDisplayID`, `DisplayScale`, `Probability` FROM `creature_template_model` WHERE `CreatureID`={e};
SET @creature_id_column := (
  SELECT CASE WHEN COUNT(*) > 0 THEN 'id1' ELSE 'id' END
  FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME='creature' AND COLUMN_NAME='id1'
);
SET @verify_spawn := CONCAT('SELECT COUNT(*) AS purrli_spawn_rows FROM `creature` WHERE (`guid`={e}) OR (`', @creature_id_column, '`={e})');
PREPARE verify_stmt FROM @verify_spawn;
EXECUTE verify_stmt;
DEALLOCATE PREPARE verify_stmt;
''')
    EVID.write_text(f'Generated idempotent schema-aware SQL from {SRC}. Outputs: {OUT}, {VERIFY}\n')
    print(OUT)
if __name__=='__main__': main()
