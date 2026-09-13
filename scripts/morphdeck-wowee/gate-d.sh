#!/usr/bin/env bash
# Phase D — a Stormbreak match entered through the Warden's gossip (no .stormbreak enter), observed to RESULT.
# GM used only to revive out of band. The player is level 1 → defeat is the expected honest outcome;
# the assertion is the LIFECYCLE (HELLO→COUNTDOWN→FIGHT→...→RESULT) and the return teleport, not a win.
set -u
cd ~/.openclaw/workspace/tmp/wowee-mac/WoWee
Q() { docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
P=./build/bin/world_entry_probe; A="127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys"; G=3; OUT=/tmp/gated; mkdir -p $OUT
drain(){ for i in $(seq 1 30); do [ "$(Q "select online from acore_characters.characters where guid=$G")" = "0" ] && return; sleep 5; done; }
pkill -x world_entry_probe 2>/dev/null; pkill -x wowee 2>/dev/null; drain
./build/bin/wowee --auto-login 127.0.0.1 3724 WOWEEQA2 Qa2pass123 --auto-character Apocys --auto-chat-seq '7000=.revive;8500=.go xyz -8946 -129 83.6' --auto-exit-ms 12000 >/dev/null 2>&1; drain
echo "start: hp=$(Q "select health from acore_characters.characters where guid=$G") map=$(Q "select map from acore_characters.characters where guid=$G")"
echo "== enter via Warden gossip 'Enter the Stormbreak.', fight what comes (kill mode, no GM), observe 150s"
$P $A --gossip-seq "4000=900111:Enter the Stormbreak" --watch-entry 900100 --kill --kill-count 5 --kill-timeout-ms 140000 --observe-ms 150000 2>&1 \
  | grep -E 'GOSSIP SELECT|SBREC CHAT|TARGET SELECTED|KILL|PLAYER HP|TELEPORT|map=' | tee $OUT/match.log | grep -E 'SBREC|GOSSIP SELECT|KILL ' | head -40
drain
echo "after: map=$(Q "select map from acore_characters.characters where guid=$G") pos=$(Q "select concat_ws(',',round(position_x),round(position_y)) from acore_characters.characters where guid=$G") hp=$(Q "select health from acore_characters.characters where guid=$G")"
echo "phases seen: $(grep -oE 'phase=[A-Z_]+' $OUT/match.log | sort -u | tr '\n' ' ')"
