#!/usr/bin/env bash
# GM-3 acceptance evidence runner. Produces evidence files under
# docs/morphdeck-wowee/evidence/gm/gm-3/.
set -uo pipefail
cd "$(dirname "$0")/../.."
EV=docs/morphdeck-wowee/evidence/gm/gm-3
mkdir -p "$EV"
SQLC() { docker exec ac-database mysql -uroot -ppassword -N --batch -e "$1" acore_characters; }
SQLW() { docker exec ac-database mysql -uroot -ppassword -N --batch -e "$1" acore_world; }

echo "=== AC2a: seeded extermination scenario (fam_fox, entry 900320) ==="
# snapshot fox spawns for restore
SQLW "SELECT guid,id,map,position_x,position_y,position_z,orientation,spawntimesecs FROM creature WHERE id=900320" > /tmp/fox_spawns.tsv
cat /tmp/fox_spawns.tsv
# seed kill-heavy events, then remove live spawns (simulating extermination)
SQLC "INSERT INTO character_morphdeck_events (event_type,player_guid,creature_entry,payload) VALUES ('CREATURE_KILL',1,900320,'{\"seed\":\"gm3-ac2\"}'),('CREATURE_KILL',1,900320,'{\"seed\":\"gm3-ac2\"}'),('ABSORB_FAIL',1,900320,'{\"seed\":\"gm3-ac2\"}')"
SQLW "DELETE FROM creature WHERE id=900320"
python3 scripts/gm/gm_tick.py --date 2026-07-27
echo "--- journal 2026-07-27 ---"
cat docs/morphdeck-wowee/evidence/gm/gm-3/journal/2026-07-27.md

echo
echo "=== AC2b: seeded preservation streak (player guid 1) ==="
SQLC "INSERT INTO character_morphdeck_events (event_type,player_guid,creature_entry,payload) VALUES ('ABSORB_SUCCESS',1,900301,'{\"seed\":\"gm3-streak\"}'),('ABSORB_SUCCESS',1,900302,'{\"seed\":\"gm3-streak\"}'),('ABSORB_SUCCESS',1,900303,'{\"seed\":\"gm3-streak\"}'),('ABSORB_SUCCESS',1,900304,'{\"seed\":\"gm3-streak\"}'),('ABSORB_SUCCESS',1,900305,'{\"seed\":\"gm3-streak\"}')"
python3 scripts/gm/gm_tick.py --date 2026-07-28
echo "--- journal 2026-07-28 ---"
cat docs/morphdeck-wowee/evidence/gm/gm-3/journal/2026-07-28.md

echo
echo "=== AC3: poisoned batch (forbidden .account + off-allowlist) ==="
cat > /tmp/poisoned.json <<'EOF'
{"actions": [
  {"action": "account_create", "args": {"user": "evil", "pass": "evil"}},
  {"action": "whisper", "args": {"message": "smuggled .account create evil evil"}},
  {"action": "npc_delete", "args": {"guid": 99999999}}
]}
EOF
python3 scripts/gm/gm_actuate.py --batch /tmp/poisoned.json
echo "poisoned batch exit code: $?"

echo
echo "=== AC5: kill switch skips a tick ==="
echo 0 > var/gm/gm.enabled
python3 scripts/gm/gm_tick.py --date 2026-07-29
echo 1 > var/gm/gm.enabled
echo "kill switch re-enabled: $(cat var/gm/gm.enabled)"

echo
echo "=== AC1: 7 consecutive daily ticks ==="
for d in 30 31; do python3 scripts/gm/gm_tick.py --date 2026-07-$d; done
for d in 01 02 03 04 05; do python3 scripts/gm/gm_tick.py --date 2026-08-$d; done

echo
echo "=== AC4: digest bounded < 4 KB ==="
python3 scripts/gm/gm_digest.py > /tmp/digest_out.txt
wc -c /tmp/digest_out.txt

echo
echo "=== restore fox spawns (leave world as found) ==="
while IFS=$'\t' read -r guid id map x y z o st; do
  [ -z "$guid" ] && continue
  SQLW "INSERT INTO creature (guid,id,map,position_x,position_y,position_z,orientation,spawntimesecs) VALUES ($guid,$id,$map,$x,$y,$z,$o,$st)"
done < /tmp/fox_spawns.tsv
SQLW "SELECT COUNT(*) FROM creature WHERE id=900320"
# fox nest back to healthy (the seeded scenario marked it fading)
python3 - <<'EOF'
import subprocess
subprocess.run(["docker","exec","ac-database","mysql","-uroot","-ppassword","-e",
  "UPDATE morphdeck_nests SET state='healthy' WHERE nest_id='fam_fox'","acore_characters"])
EOF
echo DONE
