#!/usr/bin/env bash
# C.1 — Sky Nursery opening chain, zero chat commands, continuing from the Gate B state (900001 rewarded, Human, Wind Curl crafted).
set -u
cd ~/.openclaw/workspace/tmp/wowee-mac/WoWee
Q() { docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
P=./build/bin/world_entry_probe; A="127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys"; G=3; OUT=/tmp/gatec; mkdir -p $OUT
drain(){ for i in $(seq 1 30); do [ "$(Q "select online from acore_characters.characters where guid=$G")" = "0" ] && return; sleep 5; done; }
qs(){ Q "select status from acore_characters.character_queststatus where guid=$G and quest=$1"; }
rw(){ Q "select count(*) from acore_characters.character_queststatus_rewarded where guid=$G and quest=$1"; }
step(){ echo; echo "== $1"; }
pkill -x world_entry_probe 2>/dev/null; pkill -x wowee 2>/dev/null; drain
Q "delete from acore_characters.character_queststatus where guid=$G and quest between 900002 and 900006; delete from acore_characters.character_queststatus_rewarded where guid=$G and quest between 900002 and 900006;"
echo "start: 900001 rewarded=$(rw 900001) pos=$(Q "select concat(round(position_x),',',round(position_y)) from acore_characters.characters where guid=$G")"

step "1. Warden -> accept The Fading Nest (900002)"
$P $A --observe-ms 12000 --gossip-seq "4000=900111:Fading Nest" 2>&1 | grep -E 'WALK|QUEST DETAILS|QUEST INVALID' | tee $OUT/1.log | head -3
drain; echo "900002 status=$(qs 900002)"

step "2. Walk to the Fading Nest (-8929,-148), inspect it (gossip)"
$P $A --goto -8927,-146 --observe-ms 12000 --gossip-seq "3000=900112:Inspect" 2>&1 | grep -E 'GOTO|WALK|GOSSIP SELECT|MOTE CHAT' | tee $OUT/2.log | head -4
drain; echo "900002 status=$(qs 900002)"

step "3. Back to the Warden -> turn in 900002, accept Herald of Hunger (900003)"
$P $A --goto -8946,-129 --observe-ms 16000 --gossip-seq "3000=900111:Fading Nest;9000=900111:Herald" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/3.log | head -5
drain; echo "900002 rewarded=$(rw 900002) 900003 status=$(qs 900003)"

step "4. Walk to Sable (-8919,-135) -> turn in 900003, accept The First Forge (900004)"
$P $A --goto -8921,-133 --observe-ms 16000 --gossip-seq "3000=900113:Herald;9000=900113:First Forge" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/4.log | head -5
drain; echo "900003 rewarded=$(rw 900003) 900004 status=$(qs 900004)"

step "5. Walk to the Forge Warden (-8950,-109) -> turn in 900004, accept The Sky-Nest Alpha (900005)"
$P $A --goto -8948,-111 --observe-ms 16000 --gossip-seq "3000=900114:First Forge;9000=900114:Sky-Nest" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/5.log | head -5
drain; echo "900004 rewarded=$(rw 900004) 900005 status=$(qs 900005)"

step "6. Journey to the cat nest (-8769,-254), kill the Sky-Nest Alpha"
$P $A --goto -8775,-250 --watch-entry 900115 --kill --kill-timeout-ms 120000 --observe-ms 115000 2>&1 | grep -E 'GOTO|TARGET SELECTED|WALK done|PLAYER HP|KILL|DEAD|KILLING' | tee $OUT/6.log | tail -5
drain; echo "900005 status=$(qs 900005) player hp=$(Q "select health from acore_characters.characters where guid=$G")"

step "7. Back to the Forge Warden -> turn in 900005, accept The First Fall (900006); then Warden -> turn in 900006"
$P $A --goto -8948,-111 --observe-ms 16000 --gossip-seq "3000=900114:Sky-Nest;9000=900114:First Fall" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/7a.log | head -5
drain
$P $A --goto -8946,-129 --observe-ms 12000 --gossip-seq "3000=900111:First Fall" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|MOTE CHAT' | tee $OUT/7b.log | head -4
drain; echo "FINAL: 900005 rewarded=$(rw 900005) 900006 rewarded=$(rw 900006)"
