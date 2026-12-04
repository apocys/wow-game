#!/usr/bin/env bash
# B.4 follow-up: forge recipe 1 -> 5708 Swoop; prove migration on login + a real cast.
cd "${WOWEE_REPO:-$HOME/.openclaw/workspace/tmp/wowee-mac/WoWee}"
Q(){ docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
drain(){ for i in $(seq 1 30); do [ "$(Q 'select online from acore_characters.characters where guid=3')" = "0" ] && return; sleep 5; done; }
sleep 10
BODY='<?xml version="1.0"?><SOAP-ENV:Envelope xmlns:SOAP-ENV="http://schemas.xmlsoap.org/soap/envelope/" xmlns:ns1="urn:AC"><SOAP-ENV:Body><ns1:executeCommand><command>account set password WOWEEQA2 Qa2pass123 Qa2pass123</command></ns1:executeCommand></SOAP-ENV:Body></SOAP-ENV:Envelope>'
curl -s -m 15 -u 'GMAGENT:Gmagent123' -H 'Content-Type: text/xml' --data "$BODY" http://127.0.0.1:7878/ | grep -o 'The password was changed'
pkill -x world_entry_probe 2>/dev/null; drain
echo "before: recipes=$(Q 'select recipe_id,spell_id from acore_characters.character_morphdeck_recipes where guid=3') spells=$(Q 'select group_concat(spell) from acore_characters.character_spell where guid=3')"
P=./build/bin/world_entry_probe; A="127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys"
$P $A --goto -8850,-130,82 --watch-entry 900150 --kill --kill-count 1 --cast 5708 --kill-timeout-ms 80000 --observe-ms 75000 > /tmp/gatec2/raw-swoop.log 2>&1
grep -E 'CAST|KILL|SPELL_GO|VERDICT' /tmp/gatec2/raw-swoop.log | head -12
grep -E 'attacker=0x3 ' /tmp/gatec2/raw-swoop.log | awk '{print $4}' | sort | uniq -c | sort -k2
drain
echo "after: recipes=$(Q 'select recipe_id,spell_id from acore_characters.character_morphdeck_recipes where guid=3') spells=$(Q 'select group_concat(spell) from acore_characters.character_spell where guid=3')"
