#!/usr/bin/env bash
# GATE B — first 15 minutes, zero chat commands.
# Only wires used: gossip/quest packets (what clicking does) and the two Mote-panel wires
# (".morphdeck absorb" / ".morphdeck form" — exactly what the panel buttons send).
# GM commands are used ONLY in the reset block, never inside the run.
set -u
cd ~/.openclaw/workspace/tmp/wowee-mac/WoWee
Q() { docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
P=./build/bin/world_entry_probe; A="127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys"
G=3; OUT=/tmp/gateb; rm -rf $OUT; mkdir -p $OUT
step(){ echo; echo "== $1"; }
# Each probe session ends with an abrupt socket close; the server keeps the player "online" until
# SocketTimeOutTimeActive (60s) and only then saves + logs out. Wait for that before the next login,
# otherwise the next session loads STALE state and the DB reads race the async save.
drain(){ for i in $(seq 1 30); do [ "$(Q "select online from acore_characters.characters where guid=$G")" = "0" ] && return; sleep 5; done; }

step "RESET (GM, out of band): wipe Apocys' MorphDeck progress, stand at the Cradle Bloom"
pkill -x world_entry_probe 2>/dev/null; pkill -x wowee 2>/dev/null; sleep 3
Q "delete from acore_characters.character_morphdeck_cards where guid=$G;
   delete from acore_characters.character_morphdeck_fragments where guid=$G;
   delete from acore_characters.character_morphdeck_recipes where guid=$G;
   delete from acore_characters.character_queststatus where guid=$G and quest between 900001 and 900030;
   delete from acore_characters.character_queststatus_rewarded where guid=$G and quest between 900001 and 900030;
   delete from acore_characters.character_spell where guid=$G and spell=2973;
   update acore_characters.character_morphdeck_state set active_form='Slime' where guid=$G;"
./build/bin/wowee --auto-login 127.0.0.1 3724 WOWEEQA2 Qa2pass123 --auto-character Apocys --auto-chat-seq '7000=.revive;8500=.go xyz -8947 -130 83.6' --auto-exit-ms 12000 >/dev/null 2>&1
drain
echo "state: online=$(Q "select online from acore_characters.characters where guid=$G") cards=$(Q "select count(*) from acore_characters.character_morphdeck_cards where guid=$G") quests=$(Q "select count(*) from acore_characters.character_queststatus where guid=$G and quest=900001") form=$(Q "select active_form from acore_characters.character_morphdeck_state where guid=$G")"

step "1. Talk to the Stormbreak Warden -> accept The Warden's Test"
$P $A --observe-ms 14000 --gossip-seq "5000=900111:Warden" 2>&1 | grep -E 'GOSSIP QUEST|QUEST DETAILS|QUEST INVALID|MOTE' | tee $OUT/1-accept.log | head -5
drain; echo "quest 900001 status: $(Q "select status from acore_characters.character_queststatus where guid=$G and quest=900001")"

step "2. Fight Purrli, hold at <=20%, press Absorb (panel wire)"
$P $A --watch-entry 900001 --kill --kill-timeout-ms 70000 --observe-ms 65000 --stop-at-pct 20 --absorb-on-weakened 2>&1 | grep -E 'TARGET SELECTED|WALK done|WEAKENED|ABSORB WIRE|MOTE CHAT' | tee $OUT/2-absorb.log | head -6
drain; echo "cards=$(Q "select count(*) from acore_characters.character_morphdeck_cards where guid=$G") wind-curl-essence=$(Q "select ifnull(sum(quantity),0) from acore_characters.character_morphdeck_fragments where guid=$G and fragment_id=900101") quest=$(Q "select status from acore_characters.character_queststatus where guid=$G and quest=900001")"

step "3. Return to the Warden -> turn in (Human Shape unlock)"
$P $A --observe-ms 14000 --gossip-seq "5000=900111:Warden" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|MOTE CHAT' | tee $OUT/3-turnin.log | head -4
drain; echo "rewarded=$(Q "select count(*) from acore_characters.character_queststatus_rewarded where guid=$G and quest=900001")"

step "4. Forge Warden -> Forge Wind Curl (craft with the Purrli essence)"
$P $A --observe-ms 14000 --gossip-seq "5000=900114:Forge Wind Curl" 2>&1 | grep -E 'GOSSIP OPTION id=0|GOSSIP SELECT sent|FORGE CHAT' | tee $OUT/4-forge.log | head -4
drain; echo "recipe=$(Q "select recipe_id,spell_id from acore_characters.character_morphdeck_recipes where guid=$G") essence-left=$(Q "select ifnull(sum(quantity),0) from acore_characters.character_morphdeck_fragments where guid=$G and fragment_id=900101")"

step "5. Shape -> Human (panel wire)"
$P $A --observe-ms 8000 --chat-seq '3000=.morphdeck form' 2>&1 | grep -E 'MOTE CHAT' | tee $OUT/5-shape.log | head -2
drain

step "6. Relog: Human form + Wind Curl persist"
echo "form=$(Q "select active_form from acore_characters.character_morphdeck_state where guid=$G") spell2973=$(Q "select count(*) from acore_characters.character_spell where guid=$G and spell=2973") deck=$(Q "select count(*) from acore_characters.character_morphdeck_cards where guid=$G")"
./build/bin/wowee --auto-login 127.0.0.1 3724 WOWEEQA2 Qa2pass123 --auto-character Apocys --auto-shot "14000=$OUT/6-relog.png" --auto-exit-ms 17000 > $OUT/6-relog.log 2>&1
ls -la $OUT/6-relog.png | awk '{print "screenshot bytes:",$5}'
