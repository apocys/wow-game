#!/usr/bin/env bash
# C.2 — Act 1 Hunger arc (900007-900011), zero chat commands, continuing from the C.1 state.
set -u
cd ~/.openclaw/workspace/tmp/wowee-mac/WoWee
Q() { docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
P=./build/bin/world_entry_probe; A="127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys"; G=3; OUT=/tmp/gatec2; mkdir -p $OUT
drain(){ for i in $(seq 1 30); do [ "$(Q "select online from acore_characters.characters where guid=$G")" = "0" ] && return; sleep 5; done; }
qs(){ Q "select ifnull((select status from acore_characters.character_queststatus where guid=$G and quest=$1),'-')"; }
rw(){ Q "select count(*) from acore_characters.character_queststatus_rewarded where guid=$G and quest=$1"; }
mob(){ Q "select ifnull((select mobcount1 from acore_characters.character_queststatus where guid=$G and quest=$1),0)"; }
step(){ echo; echo "== $1"; }
pkill -x world_entry_probe 2>/dev/null; pkill -x wowee 2>/dev/null; drain
Q "delete from acore_characters.character_queststatus where guid=$G and quest between 900007 and 900011; delete from acore_characters.character_queststatus_rewarded where guid=$G and quest between 900007 and 900011;"
./build/bin/wowee --auto-login 127.0.0.1 3724 WOWEEQA2 Qa2pass123 --auto-character Apocys --auto-chat-seq '7000=.revive;8500=.go xyz -8946 -129 83.6' --auto-exit-ms 12000 >/dev/null 2>&1; drain
echo "start: 900006 rewarded=$(rw 900006) hp=$(Q "select health from acore_characters.characters where guid=$G") lvl=$(Q "select level from acore_characters.characters where guid=$G")"

step "1. Warden -> accept Hunger Made Flesh (900007: 4 Hungerlings)"
$P $A --observe-ms 12000 --gossip-seq "4000=900111:Hunger Made Flesh" 2>&1 | grep -E 'QUEST DETAILS|QUEST INVALID' | tee $OUT/1.log | head -2
drain; echo "900007 status=$(qs 900007)"

step "2. Walk to the Hungerling pack (wolf field, -8815,-128), kill 4 (melee + Wind Curl)"
$P $A --goto -8890,-130,82 --observe-ms 3000 >/dev/null 2>&1; drain
$P $A --goto -8850,-130,82 --watch-entry 900150 --kill --kill-count 4 --cast 2973 --kill-timeout-ms 230000 --observe-ms 225000 2>&1 | grep -E 'TARGET SELECTED|KILL [0-9]|CAST|DEAD' | tee $OUT/2.log | tail -8
drain; echo "900007 status=$(qs 900007) kills=$(mob 900007) hp=$(Q "select health from acore_characters.characters where guid=$G")"

step "3. Back to the Warden -> turn in 900007, accept What You Keep (900008: 3 absorbs)"
for leg in "-8890,-130,82" "-8946,-129,83.5"; do $P $A --goto $leg --observe-ms 3000 >/dev/null 2>&1; drain; done
$P $A --observe-ms 16000 --gossip-seq "3000=900111:Hunger Made Flesh;9000=900111:What You Keep" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/3.log | head -5
drain; echo "900007 rewarded=$(rw 900007) 900008 status=$(qs 900008)"

step "4. Absorb Purrli x3 (respawn 60s) — each absorb = one What-You-Keep credit"
for n in 1 2 3; do
  $P $A --watch-entry 900001 --kill --kill-timeout-ms 70000 --observe-ms 65000 --stop-at-pct 20 --absorb-on-weakened 2>&1 | grep -E 'WEAKENED|ABSORB WIRE|MOTE CHAT' | head -3
  drain; echo "  absorb $n -> credit=$(mob 900008) status=$(qs 900008)"
  [ "$(qs 900008)" = "1" ] && break
  sleep 45
done

step "5. Warden -> turn in 900008, accept The Gaunt's Bargain (900009); Sable -> turn in, accept The Hungermaw (900010)"
$P $A --observe-ms 16000 --gossip-seq "3000=900111:What You Keep;9000=900111:Gaunt" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/5a.log | head -5
drain
$P $A --goto -8921,-133,80.5 --observe-ms 16000 --gossip-seq "3000=900113:Gaunt;9000=900113:Hungermaw" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/5b.log | head -5
drain; echo "900008 rewarded=$(rw 900008) 900009 rewarded=$(rw 900009) 900010 status=$(qs 900010)"

step "6. Kill the Hungermaw Stalker (wolf field, -8800,-128)"
$P $A --goto -8890,-130,82 --observe-ms 3000 >/dev/null 2>&1; drain
$P $A --goto -8830,-128,82 --observe-ms 3000 >/dev/null 2>&1; drain
$P $A --goto -8812,-128,82.5 --watch-entry 900152 --kill --cast 2973 --kill-timeout-ms 150000 --observe-ms 145000 2>&1 | grep -E 'TARGET SELECTED|KILL [0-9]|CAST|PLAYER HP [0-9]*/1|DEAD' | tee $OUT/6.log | tail -8
drain; echo "900010 status=$(qs 900010) hp=$(Q "select health from acore_characters.characters where guid=$G")"

step "7. Sable -> turn in 900010, accept Stormbreak's Call (900011); Warden -> turn in"
$P $A --goto -8870,-130,81.5 --observe-ms 3000 >/dev/null 2>&1; drain
$P $A --goto -8921,-133,80.5 --observe-ms 16000 --gossip-seq "3000=900113:Hungermaw;9000=900113:Stormbreak" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/7a.log | head -5
drain
$P $A --goto -8946,-129,83.5 --observe-ms 12000 --gossip-seq "3000=900111:Stormbreak's Call" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|MOTE CHAT' | tee $OUT/7b.log | head -4
drain; echo "FINAL: 900010 rewarded=$(rw 900010) 900011 rewarded=$(rw 900011)"
