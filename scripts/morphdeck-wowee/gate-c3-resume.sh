#!/usr/bin/env bash
# C.3 — The Hollow Larder (900028-900030), zero chat commands, continuing from the Act 1 state.
# Wires used: gossip/quest packets + the panel absorb wire. GM only in the RESET block.
set -u
cd "${WOWEE_REPO:-$HOME/.openclaw/workspace/tmp/wowee-mac/WoWee}"
Q() { docker exec ac-database sh -c "mysql -uroot -p\"\$MYSQL_ROOT_PASSWORD\" -N -e \"$1\"" 2>&1 | grep -v Warning; }
P=./build/bin/world_entry_probe; A="127.0.0.1 3724 WOWEEQA2 Qa2pass123 Apocys"; G=3; OUT=/tmp/gatec3; mkdir -p $OUT
drain(){ for i in $(seq 1 30); do [ "$(Q "select online from acore_characters.characters where guid=$G")" = "0" ] && return; sleep 5; done; }
qs(){ Q "select ifnull((select status from acore_characters.character_queststatus where guid=$G and quest=$1),'-')"; }
rw(){ Q "select count(*) from acore_characters.character_queststatus_rewarded where guid=$G and quest=$1"; }
mob(){ Q "select ifnull((select mobcount1 from acore_characters.character_queststatus where guid=$G and quest=$1),0)"; }
pos(){ Q "select concat('map ',map,' ',round(position_x),',',round(position_y),',',round(position_z,1)) from acore_characters.characters where guid=$G"; }
step(){ echo; echo "== $1"; }
# The server silently drops straight legs > ~60 yd, so every cross-Larder move is a hop chain.
VAULT_LEGS="-190,-450,54.4 -262,-482,49.4 -290,-537,49.4 -295,-590,48.8"
KEEPER_LEGS="-262,-482,49.4 -231,-477,49.3 -183,-441,54.2 -128,-384,59.2 -79,-382,55.4 -52,-368,55.6 -16,-383,61.8"
hops(){ for leg in $1; do $P $A --goto $leg --observe-ms 3000 >/dev/null 2>&1; drain; done; echo "  hops -> $(pos)"; }
absorb(){ # $1 entry, $2 label, $3 x,y,z of its spawn (walk there first, then fight from 3 yd)
  $P $A --goto $3 --watch-entry $1 --kill --kill-timeout-ms 80000 --observe-ms 75000 --stop-at-pct 20 --absorb-on-weakened 2>&1 | grep -E 'TARGET SELECTED|WEAKENED|ABSORB WIRE|MOTE CHAT|KILL |DEAD' | tee -a $OUT/absorbs.log | head -6
  drain; echo "  $2 -> $(pos)"
}
# resume from step 5 (rooms proven in the full run; character is inside the Larder)
pkill -x world_entry_probe 2>/dev/null; drain
echo "resume: 900028 status=$(qs 900028) rooms=$(mob 900028) $(pos)"
step "5. Keeper (inside) -> turn in 900028, accept The Fading Kits (900029)"
hops "-290,-537,49.4 $KEEPER_LEGS"
$P $A --goto -13,-377,60.7 --observe-ms 16000 --gossip-seq "3000=900155:Portion Control;9000=900155:Fading Kits" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|QUEST INVALID|GOSSIP|CHOOSE_REWARD' | tee $OUT/5.log | head -4
drain; echo "900028 rewarded=$(rw 900028) 900029 status=$(qs 900029)"

step "6. Grain vault: preserve 3 Fading Kits (Broodmother immune until then)"
hops "$VAULT_LEGS"
absorb 900157 "kit 1" -282,-601,50.8; echo "  kits=$(mob 900029)"; absorb 900157 "kit 2" -306,-580,48.8; echo "  kits=$(mob 900029)"; absorb 900157 "kit 3" -313,-593,48.6; echo "  kits=$(mob 900029)"
echo "900029 status=$(qs 900029)"

step "7. Keeper -> turn in 900029, accept Broodmother Bunbelle (900030); back to the vault, weaken + preserve her"
hops "-295,-590,48.8 -290,-537,49.4 $KEEPER_LEGS"
$P $A --goto -13,-377,60.7 --observe-ms 16000 --gossip-seq "3000=900155:Fading Kits;9000=900155:Broodmother" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST DETAILS|QUEST INVALID|GOSSIP|CHOOSE_REWARD' | tee $OUT/7a.log | head -4
drain; echo "900029 rewarded=$(rw 900029) 900030 status=$(qs 900030)"
hops "$VAULT_LEGS"
$P $A --goto -293,-606,47.7 --watch-entry 900156 --kill --cast 5708 --kill-timeout-ms 150000 --observe-ms 145000 --stop-at-pct 20 --absorb-on-weakened 2>&1 | grep -E 'TARGET SELECTED|WEAKENED|ABSORB WIRE|MOTE CHAT|PLAYER HP|DEAD|BADFACING' | tee $OUT/7b.log | tail -8
drain; echo "900030 status=$(qs 900030) hp=$(Q "select health from acore_characters.characters where guid=$G") pollen=$(Q "select ifnull(sum(quantity),0) from acore_characters.character_morphdeck_fragments where guid=$G and fragment_id=900202")"

step "8. Keeper -> turn in 900030, Leave the Larder"
hops "-295,-590,48.8 -290,-537,49.4 $KEEPER_LEGS"
$P $A --goto -13,-377,60.7 --observe-ms 16000 --gossip-seq "3000=900155:Broodmother;9000=900155:Leave the Larder" 2>&1 | grep -E 'QUEST OFFER|QUEST COMPLETE|QUEST INVALID|GOSSIP|NEW_WORLD|CHOOSE_REWARD' | tee $OUT/8.log | head -4
drain; echo "FINAL: 900028=$(rw 900028) 900029=$(rw 900029) 900030=$(rw 900030) $(pos) deck=$(Q "select count(*) from acore_characters.character_morphdeck_cards where guid=$G")"
echo C3_DONE
