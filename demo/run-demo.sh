#!/usr/bin/env bash
# MorphDeck one-command demo launcher.
# - Ensures the AzerothCore Docker stack is up (ac-database / ac-authserver / ac-worldserver)
# - Waits for "World Initialized"
# - Prints server + Purrli DB status
# - Serves the showcase from the repo root on http://localhost:8088 (so /dist/... resolves)
# Idempotent: safe to re-run; reuses running containers and a running web server.
set -u

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PORT=8088
MYSQL_PW="password"

cd "$REPO_ROOT"

bold() { printf '\033[1m%s\033[0m\n' "$*"; }
ok()   { printf '  \033[32m✓\033[0m %s\n' "$*"; }
warn() { printf '  \033[33m!\033[0m %s\n' "$*"; }

bold "MorphDeck demo launcher"
echo "Repo: $REPO_ROOT"
echo

# ---------- 1. Docker stack ----------
SERVER_OK=0
if ! command -v docker >/dev/null 2>&1 || ! docker info >/dev/null 2>&1; then
  warn "Docker not available — continuing in showcase-only mode."
else
  running() { docker ps --format '{{.Names}}' | grep -qx "$1"; }
  NEED_UP=0
  for c in ac-database ac-authserver ac-worldserver; do
    if running "$c"; then ok "$c is up"; else warn "$c is not running"; NEED_UP=1; fi
  done

  if [ "$NEED_UP" = "1" ]; then
    bold "Starting Docker stack (docker compose up -d)…"
    docker compose up -d ac-database ac-authserver ac-worldserver || warn "compose up failed — showcase-only mode"
  fi

  if running ac-worldserver; then
    bold "Waiting for worldserver 'World Initialized' (max 180s)…"
    DEADLINE=$(( $(date +%s) + 180 ))
    while [ "$(date +%s)" -lt "$DEADLINE" ]; do
      if docker logs ac-worldserver 2>&1 | grep -q "World Initialized"; then
        SERVER_OK=1
        ok "World Initialized"
        break
      fi
      sleep 3
    done
    [ "$SERVER_OK" = "1" ] || warn "worldserver did not report World Initialized in time"
  fi

  echo
  bold "Server status"
  docker ps --filter name=ac- --format '  {{.Names}}\t{{.Status}}' || true

  # ---------- 2. Purrli DB check ----------
  echo
  bold "Purrli DB check (acore_characters.character_morphdeck_cards)"
  if running ac-database; then
    docker exec ac-database mysql -uroot -p"$MYSQL_PW" acore_characters \
      -e "SELECT guid, card_id, creature_entry, card_name, absorbed_at FROM character_morphdeck_cards;" 2>/dev/null \
      | sed 's/^/  /' || warn "query failed (table may not exist yet — run the grant: see demo/DEMO_SCRIPT.md)"
  else
    warn "ac-database not running — skipping DB check"
  fi
fi

# ---------- 3. Web server ----------
echo
bold "Showcase web server"
if curl -sf -o /dev/null "http://localhost:$PORT/demo/showcase/index.html" 2>/dev/null; then
  ok "already serving on port $PORT (reusing)"
else
  if lsof -nP -iTCP:$PORT -sTCP:LISTEN >/dev/null 2>&1; then
    warn "port $PORT is busy with something else — kill it or change PORT in this script"
    exit 1
  fi
  ( cd "$REPO_ROOT" && nohup python3 -m http.server $PORT </dev/null >/tmp/morphdeck-demo-http.log 2>&1 & )
  sleep 1
  if curl -sf -o /dev/null "http://localhost:$PORT/demo/showcase/index.html"; then
    ok "serving repo root on port $PORT (log: /tmp/morphdeck-demo-http.log)"
  else
    warn "web server failed to start — see /tmp/morphdeck-demo-http.log"
    exit 1
  fi
fi

echo
bold "▶ Open the showcase:"
echo
echo "    http://localhost:$PORT/demo/showcase/"
echo
if [ "$SERVER_OK" = "1" ]; then
  echo "Worldserver is live. For the console grant demo: docker attach ac-worldserver"
  echo "(detach with Ctrl-p Ctrl-q). Full script: demo/DEMO_SCRIPT.md"
else
  echo "Worldserver not confirmed — showcase-only mode still works. Recovery: demo/DEMO_SCRIPT.md"
fi
