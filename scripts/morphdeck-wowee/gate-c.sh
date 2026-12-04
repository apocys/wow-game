#!/usr/bin/env bash
# GATE C — the PRD "playable first hour": fresh character -> Human Shape -> craft a usable spell
# -> >=3 absorbs -> complete Act 1 (900001..900011) -> logout/login keeps everything.
# Zero chat commands inside the run; GM commands only in the out-of-band RESET block.
set -u
W="${WOWEE_REPO:-$HOME/.openclaw/workspace/tmp/wowee-mac/WoWee}"; S="$HOME/Projects/wow-game/scripts/morphdeck-wowee"
Q() { docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
G=3; OUT=/tmp/gatec-full; mkdir -p $OUT; T=/tmp/gatec-scripts; mkdir -p $T
drain(){ for i in $(seq 1 30); do [ "$(Q "select online from acore_characters.characters where guid=$G")" = "0" ] && return; sleep 5; done; }
banner(){ echo; echo "#################### $1 ####################"; }
soap(){ curl -s -m 15 -u 'GMAGENT:Gmagent123' -H 'Content-Type: text/xml' --data "<?xml version=\"1.0\"?><SOAP-ENV:Envelope xmlns:SOAP-ENV=\"http://schemas.xmlsoap.org/soap/envelope/\" xmlns:ns1=\"urn:AC\"><SOAP-ENV:Body><ns1:executeCommand><command>$1</command></ns1:executeCommand></SOAP-ENV:Body></SOAP-ENV:Envelope>" http://127.0.0.1:7878/ | grep -o '<result>[^<]*' | head -1; }

banner "RESET (GM, out of band) — Apocys back to a level-1 Mote with nothing"
pkill -x world_entry_probe 2>/dev/null; pkill -x wowee 2>/dev/null; drain
soap "account set password WOWEEQA2 Qa2pass123 Qa2pass123"
Q "delete from acore_characters.character_morphdeck_cards where guid=$G;
   delete from acore_characters.character_morphdeck_fragments where guid=$G;
   delete from acore_characters.character_morphdeck_recipes where guid=$G;
   delete from acore_characters.character_queststatus where guid=$G and quest between 900001 and 900030;
   delete from acore_characters.character_queststatus_rewarded where guid=$G and quest between 900001 and 900030;
   delete from acore_characters.character_spell where guid=$G and spell in (2973,2978,5708,701,2136,2141,8921,521,17,1277);
   delete from acore_characters.character_aura where guid=$G;
   delete from acore_characters.corpse where guid=$G;
   update acore_characters.character_morphdeck_state set active_form='Slime' where guid=$G;
   update acore_characters.characters set level=1, xp=0, health=1, position_x=-8947, position_y=-130, position_z=83.6, map=0, zone=12 where guid=$G;"
# the fixed binary must own the session after the reset: bounce the world so no in-memory copy re-saves stale state
docker restart ac-worldserver >/dev/null; for i in $(seq 1 60); do nc -z 127.0.0.1 8085 2>/dev/null && nc -z 127.0.0.1 7878 2>/dev/null && break; sleep 3; done; sleep 15
soap "account set password WOWEEQA2 Qa2pass123 Qa2pass123"
cd "$W"; ./build/bin/wowee --auto-login 127.0.0.1 3724 WOWEEQA2 Qa2pass123 --auto-character Apocys --auto-chat-seq '7000=.revive' --auto-exit-ms 11000 >/dev/null 2>&1; drain
echo "fresh: $(Q "select concat('lvl=',level,' hp=',health,' form=',(select active_form from acore_characters.character_morphdeck_state where guid=$G),' cards=',(select count(*) from acore_characters.character_morphdeck_cards where guid=$G),' quests=',(select count(*) from acore_characters.character_queststatus_rewarded where guid=$G and quest between 900001 and 900030)) from acore_characters.characters where guid=$G")"

# stage the gate scripts: strip their own RESET blocks, point at the current forge spell (5708 Swoop)
sed -e '/^step "RESET/,/^echo "state:/d' -e 's/2973/5708/g' -e "s#cd ~/.openclaw/workspace/tmp/wowee-mac/WoWee#cd \"$W\"#" "$S/gate-b.sh" > $T/b.sh
sed -e '/^pkill -x world_entry_probe/d' -e '/^Q "delete from acore_characters.character_queststatus where guid=$G and quest between 900002/d' -e "s#cd ~/.openclaw/workspace/tmp/wowee-mac/WoWee#cd \"$W\"#" "$S/gate-c1.sh" > $T/c1.sh
sed -e 's/2973/5708/g' -e "s#cd ~/.openclaw/workspace/tmp/wowee-mac/WoWee#cd \"$W\"#" "$S/gate-c1b.sh" > $T/c1b.sh
sed -e '/^pkill -x world_entry_probe/d' -e '/^Q "delete from acore_characters.character_queststatus where guid=$G and quest between 900007/d' -e '/^\.\/build\/bin\/wowee --auto-login.*\.revive/d' -e 's/2973/5708/g' -e "s#cd \"\${WOWEE_REPO.*#cd \"$W\"#" "$S/gate-c2.sh" > $T/c2.sh

banner "GATE B — Warden's Test, first absorb, Human Shape, forge Wind Curl (Swoop), Shape, relog"
bash $T/b.sh 2>&1 | tee $OUT/gate-b.log | grep -vE '^\s*$'
banner "C.1 — Sky Nursery chain 900002..900006 (beats 1-5)"
bash $T/c1.sh 2>&1 | tee $OUT/gate-c1.log | sed -n '1,/^== 6\./p'
banner "C.1b — Sky-Nest Alpha with Wind Curl casts + turn-ins"
bash $T/c1b.sh 2>&1 | tee $OUT/gate-c1b.log
banner "C.2 — Hunger arc 900007..900011"
bash $T/c2.sh 2>&1 | tee $OUT/gate-c2.log

banner "PERSISTENCE — relog with the real client, screenshot at the hub, DB state after logout"
soap "account set password WOWEEQA2 Qa2pass123 Qa2pass123"
cd "$W"; ./build/bin/wowee --auto-login 127.0.0.1 3724 WOWEEQA2 Qa2pass123 --auto-character Apocys --auto-shot "12000=$OUT/final-hub.png;16000=$OUT/final-hub-2.png" --auto-exit-ms 19000 > $OUT/final-client.log 2>&1; drain
ls -la $OUT/final-hub.png 2>/dev/null | awk '{print "screenshot bytes:",$5}'
echo "FINAL STATE: $(Q "select concat('lvl=',level,' hp=',health,' form=',(select active_form from acore_characters.character_morphdeck_state where guid=$G),' cards=',(select count(*) from acore_characters.character_morphdeck_cards where guid=$G),' spells=',(select ifnull(group_concat(spell),'-') from acore_characters.character_spell where guid=$G and spell in (5708,701)),' recipe=',(select ifnull(group_concat(concat(recipe_id,':',spell_id)),'-') from acore_characters.character_morphdeck_recipes where guid=$G),' rewarded=',(select group_concat(quest order by quest) from acore_characters.character_queststatus_rewarded where guid=$G and quest between 900001 and 900011)) from acore_characters.characters where guid=$G")"
echo GATE_C_DONE
