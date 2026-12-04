#!/usr/bin/env bash
cd ~/Projects/wow-game
docker exec -i ac-database sh -c 'mysql -uroot -p"$MYSQL_ROOT_PASSWORD" acore_world' < modules/mod-morphdeck/data/sql/db-world/2026_09_14_02_morphdeck_act1_level_curve.sql 2>&1 | grep -v Warning
docker exec ac-database sh -c 'mysql -uroot -p"$MYSQL_ROOT_PASSWORD" -N -e "select entry,HealthModifier,DamageModifier from acore_world.creature_template where entry=900115; select ID,RewardXPDifficulty from acore_world.quest_template where ID in (900001,900005,900010)"' 2>&1 | grep -v Warning
docker restart ac-worldserver >/dev/null; for i in $(seq 1 60); do nc -z 127.0.0.1 8085 2>/dev/null && nc -z 127.0.0.1 7878 2>/dev/null && break; sleep 3; done; sleep 15; echo "world up"
curl -s -m 15 -u 'GMAGENT:Gmagent123' -H 'Content-Type: text/xml' --data '<?xml version="1.0"?><SOAP-ENV:Envelope xmlns:SOAP-ENV="http://schemas.xmlsoap.org/soap/envelope/" xmlns:ns1="urn:AC"><SOAP-ENV:Body><ns1:executeCommand><command>account set password WOWEEQA2 Qa2pass123 Qa2pass123</command></ns1:executeCommand></SOAP-ENV:Body></SOAP-ENV:Envelope>' http://127.0.0.1:7878/ | grep -o 'The password was changed'
# worst case: force level 1 / 72 HP at the nest, fight the tuned Alpha with Swoop
Q(){ docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
Q "update acore_characters.characters set level=1, xp=0, health=72, position_x=-8775, position_y=-250, position_z=81 where guid=3 and online=0"
cd "$HOME/.openclaw/workspace/tmp/wowee-mac/WoWee"
./build/bin/world_entry_probe 127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys --watch-entry 900115 --kill --cast 5708 --kill-timeout-ms 110000 --observe-ms 105000 > /tmp/gatec/raw-alpha2.log 2>&1
grep -E 'TARGET SELECTED|KILL |VERDICT' /tmp/gatec/raw-alpha2.log | tail -3; grep 'PLAYER HP' /tmp/gatec/raw-alpha2.log | tail -1
grep -E 'target=0x3 ' /tmp/gatec/raw-alpha2.log | awk '{print $2}' | sort | uniq -c
