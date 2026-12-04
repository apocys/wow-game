#!/usr/bin/env bash
# isolate C.2 step 3: turn in 900007 at the Warden, accept 900008
cd ~/.openclaw/workspace/tmp/wowee-mac/WoWee
pkill -x world_entry_probe 2>/dev/null; sleep 2
P=./build/bin/world_entry_probe; A="127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys"
drain(){ for i in $(seq 1 30); do [ "$(docker exec ac-database sh -c 'mysql -uroot -p"$MYSQL_ROOT_PASSWORD" -N -e "select online from acore_characters.characters where guid=3"' 2>/dev/null | grep -v Warning)" = "0" ] && return; sleep 5; done; }
drain
docker exec ac-database sh -c 'mysql -uroot -p"$MYSQL_ROOT_PASSWORD" -N -e "select quest,status,mobcount1 from acore_characters.character_queststatus where guid=3 and quest=900007; select round(position_x),round(position_y),round(position_z,1) from acore_characters.characters where guid=3"' 2>&1 | grep -v Warning
$P $A --goto -8946,-129,83.5 --observe-ms 3000 > /tmp/gatec2/raw3a.log 2>&1; drain
$P $A --observe-ms 16000 --gossip-seq "3000=900111:Hunger Made Flesh;9000=900111:What You Keep" > /tmp/gatec2/raw3b.log 2>&1; drain
grep -vE 'UPDATE_OBJECT|MOVE_|HEARTBEAT|ATTACKERSTATE' /tmp/gatec2/raw3b.log | grep -iE 'GOSSIP|QUEST|NPC|dist|VERDICT|MOTE' | head -20
docker exec ac-database sh -c 'mysql -uroot -p"$MYSQL_ROOT_PASSWORD" -N -e "select quest,status from acore_characters.character_queststatus where guid=3 and quest in (900007,900008); select count(*) from acore_characters.character_queststatus_rewarded where guid=3 and quest=900007"' 2>&1 | grep -v Warning
