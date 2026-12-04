#!/usr/bin/env bash
# C.1 alpha leg: reach the cat nest in short hops (server movement validation rejects a 200-yd straight leg), kill the alpha, turn in 900005 + 900006.
set -u
cd ~/.openclaw/workspace/tmp/wowee-mac/WoWee
Q() { docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
P=./build/bin/world_entry_probe; A="127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys"; G=3; OUT=/tmp/gatec
drain(){ for i in $(seq 1 30); do [ "$(Q "select online from acore_characters.characters where guid=$G")" = "0" ] && return; sleep 5; done; }
pos(){ Q "select concat_ws(',',round(position_x),round(position_y),round(position_z,1)) from acore_characters.characters where guid=$G"; }
rw(){ Q "select count(*) from acore_characters.character_queststatus_rewarded where guid=$G and quest=$1"; }
qs(){ Q "select status from acore_characters.character_queststatus where guid=$G and quest=$1"; }
pkill -x world_entry_probe 2>/dev/null; drain
echo "start pos=$(pos) 900005=$(qs 900005)"
for leg in "-8900,-160,82" "-8840,-205,82" "-8790,-240,81.5" "-8775,-250,81"; do
  $P $A --goto $leg --observe-ms 4000 2>&1 | grep -E 'GOTO done' | head -1
  drain; echo "  hop -> $(pos)"
done
echo "== fight the Sky-Nest Alpha"
$P $A --watch-entry 900115 --kill --cast 2973 --kill-timeout-ms 110000 --observe-ms 105000 2>&1 | grep -E "TARGET SELECTED|WALK done|RE-APPROACH|CAST|SPELL_GO|TARGET HP|KILL |DEAD|PLAYER HP" | tee $OUT/6b.log | tail -6
drain; echo "900005=$(qs 900005) hp=$(Q "select health from acore_characters.characters where guid=$G") pos=$(pos)"
echo "== back in hops, turn in at Forge Warden + Warden"
for leg in "-8840,-205,82" "-8900,-160,82" "-8948,-111,83.3"; do $P $A --goto $leg --observe-ms 3000 >/dev/null 2>&1; drain; done
$P $A --observe-ms 16000 --gossip-seq "3000=900114:Sky-Nest;9000=900114:First Fall" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/7a.log | head -5
drain
$P $A --goto -8946,-129,83.5 --observe-ms 12000 --gossip-seq "3000=900111:First Fall" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|MOTE CHAT' | tee $OUT/7b.log | head -4
drain; echo "FINAL: 900005 rewarded=$(rw 900005) 900006 rewarded=$(rw 900006)"
