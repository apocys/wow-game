#!/usr/bin/env bash
# Gate C resume: C.1 step 7 turn-ins -> C.2 -> persistence (after the Alpha kill landed in /tmp/alpha-repro.sh)
set -u
W="$HOME/.openclaw/workspace/tmp/wowee-mac/WoWee"; OUT=/tmp/gatec-full; T=/tmp/gatec-scripts
Q() { docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
G=3; drain(){ for i in $(seq 1 30); do [ "$(Q "select online from acore_characters.characters where guid=$G")" = "0" ] && return; sleep 5; done; }
rw(){ Q "select count(*) from acore_characters.character_queststatus_rewarded where guid=$G and quest=$1"; }
banner(){ echo; echo "#################### $1 ####################"; }
soap(){ curl -s -m 15 -u 'GMAGENT:Gmagent123' -H 'Content-Type: text/xml' --data "<?xml version=\"1.0\"?><SOAP-ENV:Envelope xmlns:SOAP-ENV=\"http://schemas.xmlsoap.org/soap/envelope/\" xmlns:ns1=\"urn:AC\"><SOAP-ENV:Body><ns1:executeCommand><command>$1</command></ns1:executeCommand></SOAP-ENV:Body></SOAP-ENV:Envelope>" http://127.0.0.1:7878/ | grep -o '<result>[^<]*' | head -1; }
cd "$W"; P=./build/bin/world_entry_probe; A="127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys"
pkill -x world_entry_probe 2>/dev/null; drain
banner "C.1 step 7 — back in hops, turn in 900005 at the Forge Warden, 900006 at the Warden"
for leg in "-8840,-205,82" "-8900,-160,82" "-8948,-111,83.3"; do $P $A --goto $leg --observe-ms 3000 >/dev/null 2>&1; drain; done
$P $A --observe-ms 16000 --gossip-seq "3000=900114:Sky-Nest;9000=900114:First Fall" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/c1-7a.log | head -5
drain
$P $A --goto -8946,-129,83.5 --observe-ms 12000 --gossip-seq "3000=900111:First Fall" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|MOTE CHAT' | tee $OUT/c1-7b.log | head -4
drain; echo "C.1 FINAL: 900005 rewarded=$(rw 900005) 900006 rewarded=$(rw 900006)"
banner "C.2 — Hunger arc 900007..900011"
bash $T/c2.sh 2>&1 | tee $OUT/gate-c2.log
banner "PERSISTENCE — relog with the real client, screenshot at the hub, DB state after logout"
soap "account set password WOWEEQA2 Qa2pass123 Qa2pass123"
cd "$W"; ./build/bin/wowee --auto-login 127.0.0.1 3724 WOWEEQA2 Qa2pass123 --auto-character Apocys --auto-shot "12000=$OUT/final-hub.png;16000=$OUT/final-hub-2.png" --auto-exit-ms 19000 > $OUT/final-client.log 2>&1; drain
ls -la $OUT/final-hub.png 2>/dev/null | awk '{print "screenshot bytes:",$5}'
echo "FINAL STATE: $(Q "select concat('lvl=',level,' hp=',health,' form=',(select active_form from acore_characters.character_morphdeck_state where guid=$G),' cards=',(select count(*) from acore_characters.character_morphdeck_cards where guid=$G),' spells=',(select ifnull(group_concat(spell),'-') from acore_characters.character_spell where guid=$G and spell in (5708,701)),' recipe=',(select ifnull(group_concat(concat(recipe_id,':',spell_id)),'-') from acore_characters.character_morphdeck_recipes where guid=$G),' rewarded=',(select group_concat(quest order by quest) from acore_characters.character_queststatus_rewarded where guid=$G and quest between 900001 and 900011)) from acore_characters.characters where guid=$G")"
echo GATE_C_DONE
