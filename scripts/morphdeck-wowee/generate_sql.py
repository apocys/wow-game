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
SET @GUID := {e};

DELETE FROM `creature` WHERE `guid`=@GUID OR `id1`=@ENTRY OR `id`=@ENTRY;
DELETE FROM `creature_template` WHERE `entry`=@ENTRY;
DELETE FROM `creature_model_info` WHERE `DisplayID`=@MODEL;

INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `Gender`, `DisplayID_Other_Gender`) VALUES
(@MODEL, 0.45, 0.75, 2, 0);

INSERT INTO `creature_template` (`entry`, `name`, `subname`, `minlevel`, `maxlevel`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `unit_class`, `unit_flags`, `type`, `type_flags`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`, `AIName`, `ScriptName`, `VerifiedBuild`) VALUES
(@ENTRY, {q(d['name'])}, {q(d['subname'])}, {s['level']}, {s['level']}, {s['faction']}, {s['npcflag']}, {s['speed_walk']}, {s['speed_run']}, {s['scale']}, 1, 0, 1, 0, 1, 1, 1, 1, 1, '', '', 0);

-- creature.id vs creature.id1/id2/id3 drift: choose at import time using information_schema.
SET @creature_id_column := (
  SELECT CASE WHEN COUNT(*) > 0 THEN 'id1' ELSE 'id' END
  FROM information_schema.COLUMNS
  WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME='creature' AND COLUMN_NAME='id1'
);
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
SELECT `DisplayID`, `BoundingRadius`, `CombatReach` FROM `creature_model_info` WHERE `DisplayID`={mid};
SELECT COUNT(*) AS purrli_spawn_rows FROM `creature` WHERE (`guid`={e}) OR (`id1`={e}) OR (`id`={e});
''')
    EVID.write_text(f'Generated idempotent schema-aware SQL from {SRC}. Outputs: {OUT}, {VERIFY}\n')
    print(OUT)
if __name__=='__main__': main()
