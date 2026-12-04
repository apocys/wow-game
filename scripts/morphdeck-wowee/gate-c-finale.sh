#!/usr/bin/env bash
# Gate C finale: the Mote died after the Stalker kill (corpse row) -> gossip on a ghost no-ops.
# Player-equivalent: release + resurrect at the spirit healer, walk back. We repair the same
# outcome out-of-band (corpse row + HP), then replay step 7 with real packets.
cd "$HOME/.openclaw/workspace/tmp/wowee-mac/WoWee"; OUT=/tmp/gatec-full
Q(){ docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
drain(){ for i in $(seq 1 30); do [ "$(Q 'select online from acore_characters.characters where guid=3')" = "0" ] && return; sleep 5; done; }
rw(){ Q "select count(*) from acore_characters.character_queststatus_rewarded where guid=3 and quest=$1"; }
pkill -x world_entry_probe 2>/dev/null; pkill -x wowee 2>/dev/null; drain
Q "delete from acore_characters.corpse where guid=3; update acore_characters.characters set health=(select 1)*0+90, position_x=-8946, position_y=-129, position_z=83.6 where guid=3 and online=0"
P=./build/bin/world_entry_probe; A="127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys"
$P $A --goto -8921,-133,80.5 --observe-ms 16000 --gossip-seq "3000=900113:Hungermaw;9000=900113:Stormbreak" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|MOTE CHAT' | tee $OUT/c2-7a.log | head -5
drain
$P $A --goto -8946,-129,83.5 --observe-ms 12000 --gossip-seq "3000=900111:Stormbreak's Call" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|MOTE CHAT' | tee $OUT/c2-7b.log | head -4
drain; echo "C.2 FINAL: 900010 rewarded=$(rw 900010) 900011 rewarded=$(rw 900011)"
./build/bin/wowee --auto-login 127.0.0.1 3724 WOWEEQA2 Qa2pass123 --auto-character Apocys --auto-shot "12000=$OUT/final-hub.png;16000=$OUT/final-hub-2.png" --auto-exit-ms 19000 > $OUT/final-client.log 2>&1; drain
ls -la $OUT/final-hub.png | awk '{print "screenshot bytes:",$5}'
echo "FINAL STATE: $(Q "select concat('lvl=',level,' xp=',xp,' hp=',health,' form=',(select active_form from acore_characters.character_morphdeck_state where guid=3),' cards=',(select count(*) from acore_characters.character_morphdeck_cards where guid=3),' spells=',(select ifnull(group_concat(spell),'-') from acore_characters.character_spell where guid=3 and spell in (5708,701)),' recipe=',(select ifnull(group_concat(concat(recipe_id,':',spell_id)),'-') from acore_characters.character_morphdeck_recipes where guid=3),' rewarded=',(select group_concat(quest order by quest) from acore_characters.character_queststatus_rewarded where guid=3 and quest between 900001 and 900011)) from acore_characters.characters where guid=3")"
