#!/usr/bin/env bash
# Stormbreak QA runtime reset (P1.5).
#
# Every P1.5 capture failure so far was environmental, never a module defect. This script
# restores the exact preconditions a live two-client run needs, in the one order that works.
#
# The order matters: the worldserver must be STOPPED before the DB is cleaned, otherwise its
# shutdown re-saves the very instance binds we just deleted.
#
# Usage: stormbreak_qa_reset.sh [--no-restart]
set -euo pipefail

WORLDSERVER=/Users/apocys/.openclaw/workspace/tmp/wow-game/build/src/server/apps/worldserver
CONF_DIR=/Users/apocys/.openclaw/workspace/tmp/wow-game/env/dist/etc
LOG=/tmp/ws-qa.log
DB_CONTAINER=ac-database
RESTART=1
[ "${1:-}" = "--no-restart" ] && RESTART=0

say() { printf '\n== %s\n' "$1"; }

# The worldserver is normally launched from its own directory as `./worldserver -c ...`, so the
# cmdline does NOT contain "apps/worldserver". Matching on that path made both the kill and the
# verification silently no-op: the script printed "stopped", then cleaned the DB while the server
# was still UP (which it re-saves on shutdown), and finally failed to bind port 8085. Match the
# executable name instead, and confirm against the LISTEN port - that is the fact that matters.
WORLD_PORT=8085

say "stopping worldserver"
pkill -9 -f "[w]orldserver -c" 2>/dev/null || true
for _ in $(seq 1 20); do
  lsof -nP -iTCP:"$WORLD_PORT" -sTCP:LISTEN >/dev/null 2>&1 || break
  sleep 1
done
if lsof -nP -iTCP:"$WORLD_PORT" -sTCP:LISTEN >/dev/null 2>&1; then
  echo "FATAL: something still listens on $WORLD_PORT"; lsof -nP -iTCP:"$WORLD_PORT" -sTCP:LISTEN; exit 1
fi
pgrep -f "[w]orldserver -c" >/dev/null && { echo "FATAL: worldserver process still running"; exit 1; }
echo "stopped (port $WORLD_PORT released)"

say "resetting DB state"
# 1. ghost auras: a DEAD player is never teleported. `.stormbreak enter` still answers
#    "entering arena" and status reports "inside", but no SMSG_NEW_WORLD is ever sent and the
#    countdown ends in COUNTDOWN_ABORT map=0. This is the single most misleading failure mode.
# 2. instance binds: stale rows pin a character to a dead map-44 instance so re-entry never
#    transfers. Safe to wipe wholesale here - the arena is the only instance this env uses.
# 3. online flags: a probe killed mid-session leaves account.online=1, which blocks the next login.
docker exec "$DB_CONTAINER" mysql -uacore -pacore -e "
  DELETE FROM acore_characters.character_aura WHERE spell IN (8326, 2457, 20584, 9036);
  UPDATE acore_characters.characters
     SET online = 0, health = GREATEST(health, 100),
         map = 0, zone = 12,
         position_x = -8699.78, position_y = -39.4506, position_z = 107.763;
  UPDATE acore_auth.account SET online = 0;
  DELETE FROM acore_characters.character_instance;
  DELETE FROM acore_characters.instance;
  DELETE FROM acore_characters.account_instance_times;
" 2>&1 | grep -v '\[Warning\]' || true

docker exec "$DB_CONTAINER" mysql -uacore -pacore -N -e "
  SELECT CONCAT('ghost_auras=', (SELECT COUNT(*) FROM acore_characters.character_aura WHERE spell = 8326),
                ' binds=',      (SELECT COUNT(*) FROM acore_characters.character_instance),
                ' instances=',  (SELECT COUNT(*) FROM acore_characters.instance),
                ' online=',     (SELECT COUNT(*) FROM acore_auth.account WHERE online = 1));
" 2>&1 | grep -v '\[Warning\]'

if [ "$RESTART" = "0" ]; then
  say "done (worldserver left stopped)"
  exit 0
fi

say "starting worldserver"
cd "$CONF_DIR"
nohup "$WORLDSERVER" -c ./worldserver.conf > "$LOG" 2>&1 &
for _ in $(seq 1 120); do
  grep -q 'ready\.\.\.' "$LOG" 2>/dev/null && break
  sleep 1
done
if grep -q 'ready\.\.\.' "$LOG"; then
  echo "worldserver ready (log: $LOG)"
else
  echo "FATAL: worldserver did not become ready; see $LOG"; exit 1
fi
