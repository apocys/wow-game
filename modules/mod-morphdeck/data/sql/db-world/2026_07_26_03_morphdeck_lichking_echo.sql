-- MorphDeck: relocate DK storyline out of unrenderable Acherus (map 609)
-- The client has no WotLK map/asset data, so map 609 shows wrong terrain,
-- floating objects and an invisible Lich King. Stand-in uses the vanilla
-- Lich model (displayId 7971, Creature\Lich\Lich.mdx) which the client renders.

-- The Lich King — Echo of the Frozen Throne (stand-in NPC at Stormbreak shrine)
DELETE FROM `creature_template` WHERE `entry`=900160;
INSERT INTO `creature_template`
  (`entry`,`name`,`subname`,`minlevel`,`maxlevel`,`faction`,`npcflag`,`rank`,
   `unit_class`,`unit_flags`,`type`,`BaseAttackTime`,`RangeAttackTime`,
   `speed_walk`,`speed_run`,`AIName`,`MovementType`)
VALUES
  (900160,'The Lich King','Echo of the Frozen Throne',63,63,35,1,3,
   1,768,7,2000,2000,1.0,1.14286,'NullCreatureAI',0);

DELETE FROM `creature_template_model` WHERE `CreatureID`=900160;
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`)
VALUES (900160,0,7971,1.6,1);

DELETE FROM `creature` WHERE `guid`=9000016;
INSERT INTO `creature`
  (`guid`,`id`,`map`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,
   `spawntimesecs`,`wander_distance`,`MovementType`)
VALUES
  (9000016,900160,0,1,1,-8958.0,-127.0,83.6,5.2,300,0,0);

-- Gossip so he can be talked to
DELETE FROM `npc_text` WHERE `ID`=900160;
INSERT INTO `npc_text` (`ID`,`text0_0`) VALUES
  (900160,'So... a mote crawls out of the storm and dares to stand before an echo of the Frozen Throne. The Hunger you chase, little one, is a pale cousin of the cold I once commanded. Grow. Absorb. Become. And when your deck is full, we will speak of thrones.');

DELETE FROM `gossip_menu` WHERE `MenuID`=900160;
INSERT INTO `gossip_menu` (`MenuID`,`TextID`) VALUES (900160,900160);

UPDATE `creature_template` SET `gossip_menu_id`=900160 WHERE `entry`=900160;
