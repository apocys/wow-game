#!/usr/bin/env bash
# MorphDeck one-command demo launcher (local dev machine only).
#
# Usage: demo/run-demo.sh [--start]
#
# - Reports the AzerothCore Docker stack (ac-database / ac-authserver / ac-worldserver). Read-only by default: if a
#   service is down it prints the command to start it and continues in showcase-only mode.
#   --start runs `docker compose up -d` with the dev (base) compose file, and refuses on a production host
#   (deploy/.env exists, or an existing ac-* container was created with deploy/docker-compose.prod.yml), because
#   the base file publishes MySQL/SOAP and uses dev defaults. It also refuses if that check cannot be made (listing
#   or inspecting the ac-* containers fails): an unreadable label is never taken to mean "dev".
# - Waits for "World Initialized" (if the worldserver runs) and prints the Purrli DB rows.
# - Serves the showcase on http://127.0.0.1:8088/demo/showcase/ from an allowlisted staging directory
#   (var/demo-www, rebuilt on every run, gitignored by /var/*). Only demo/showcase/ and the four /dist/... files the
#   page loads are copied there; the repository itself (deploy/.env, var/backups, ...) is never served. The server
#   binds to 127.0.0.1 only.
# Idempotent: safe to re-run; reuses a running demo web server.
set -u

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PORT=8088
HOST=127.0.0.1
STAGE="$REPO_ROOT/var/demo-www"
HTTP_LOG="$REPO_ROOT/var/demo-http.log"
MARKER="morphdeck-demo-www.txt"
# Exact public files the showcase references by absolute /dist/... URL (demo/showcase/index.html). Keep in sync.
DIST_ALLOWLIST=(
  dist/assets/purrli_clean_sample.glb
  dist/previews/purrli_clean_sample.svg
  dist/previews/purrli_clean_sample_animation.svg
  dist/wowee/catalogs/purrli.wcrt.json
)
SERVICES=(ac-database ac-authserver ac-worldserver)

START=0
for arg in "$@"; do
  case "$arg" in
    --start) START=1 ;;
    -h|--help) sed -n '2,18p' "$0"; exit 0 ;;
    *) echo "unknown argument: $arg (see --help)" >&2; exit 2 ;;
  esac
done

cd "$REPO_ROOT" || exit 1

bold() { printf '\033[1m%s\033[0m\n' "$*"; }
ok()   { printf '  \033[32m✓\033[0m %s\n' "$*"; }
warn() { printf '  \033[33m!\033[0m %s\n' "$*"; }

bold "MorphDeck demo launcher"
echo "Repo: $REPO_ROOT"
echo

# ---------- 1. Docker stack (read-only unless --start) ----------
# Prints the ac-* containers (any state) whose compose config_files label names the production overlay.
# Fails closed: returns non-zero (and prints the reason on stderr) if the container list or ANY inspection cannot
# be read, so a Docker error can never make a production host look like a dev machine.
prod_containers() {
  local names c files
  if ! names="$(docker ps -a --filter name=ac- --format '{{.Names}}')"; then
    echo "cannot list containers (docker ps -a failed)" >&2
    return 1
  fi
  for c in $names; do
    if ! files="$(docker inspect -f '{{index .Config.Labels "com.docker.compose.project.config_files"}}' "$c")"; then
      echo "cannot inspect container $c (docker inspect failed)" >&2
      return 1
    fi
    case "$files" in
      *docker-compose.prod.yml*) echo "$c" ;;
    esac
  done
}

SERVER_OK=0
if ! command -v docker >/dev/null 2>&1 || ! docker info >/dev/null 2>&1; then
  warn "Docker not available — continuing in showcase-only mode."
  [ "$START" = "0" ] || warn "--start ignored: Docker is not available."
else
  running() { docker ps --format '{{.Names}}' | grep -qx "$1"; }
  NEED_UP=0
  for c in "${SERVICES[@]}"; do
    if running "$c"; then ok "$c is up"; else warn "$c is not running"; NEED_UP=1; fi
  done

  if [ "$NEED_UP" = "1" ]; then
    if [ "$START" = "0" ]; then
      warn "Not starting anything (read-only by default). To start the DEV stack on this machine:"
      echo "      demo/run-demo.sh --start      # runs: docker compose up -d ${SERVICES[*]}"
      warn "Continuing in showcase-only mode."
    else
      if [ -e "$REPO_ROOT/deploy/.env" ]; then
        warn "REFUSED --start: deploy/.env exists, so this looks like a production host."
        warn "Use the production commands in docs/prod-readiness/RUNBOOK.md instead."
        exit 1
      fi
      if ! PROD="$(prod_containers)"; then
        warn "REFUSED --start: could not check the existing ac-* containers for the production overlay."
        warn "Fix Docker access and re-run; nothing was started."
        exit 1
      fi
      PROD="$(printf '%s' "$PROD" | tr '\n' ' ')"
      if [ -n "$PROD" ]; then
        warn "REFUSED --start: these containers were created with deploy/docker-compose.prod.yml: $PROD"
        warn "Starting the base compose file would recreate them with dev settings. See RUNBOOK.md."
        exit 1
      fi
      bold "Starting dev Docker stack (docker compose up -d ${SERVICES[*]})…"
      docker compose up -d "${SERVICES[@]}" || warn "compose up failed — showcase-only mode"
    fi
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
    # The password stays inside the container: mysql reads it from the container's own MYSQL_ROOT_PASSWORD.
    # shellcheck disable=SC2016
    docker exec ac-database sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" mysql -uroot acore_characters -e "SELECT guid, card_id, creature_entry, absorbed_at FROM character_morphdeck_cards;"' 2>/dev/null \
      | sed 's/^/  /' || warn "query failed (table may not exist yet — run the grant: see demo/DEMO_SCRIPT.md)"
  else
    warn "ac-database not running — skipping DB check"
  fi
fi

# ---------- 3. Staging directory (allowlist only) ----------
echo
bold "Showcase staging directory"
case "$STAGE" in
  "$REPO_ROOT"/var/demo-www) ;;
  *) warn "refusing to rebuild unexpected staging path: $STAGE"; exit 1 ;;
esac
mkdir -p "$REPO_ROOT/var"
rm -rf -- "$STAGE"
mkdir -p "$STAGE/demo" || { warn "cannot create $STAGE"; exit 1; }
cp -R "$REPO_ROOT/demo/showcase" "$STAGE/demo/showcase" || { warn "cannot copy demo/showcase"; exit 1; }
for f in "${DIST_ALLOWLIST[@]}"; do
  if [ -f "$REPO_ROOT/$f" ]; then
    mkdir -p "$STAGE/$(dirname "$f")"
    cp "$REPO_ROOT/$f" "$STAGE/$f"
  else
    warn "missing $f — the showcase will show a placeholder for it"
  fi
done
# Warn if the page references a /dist/ file that is not allowlisted (it would 404).
grep -oE "/dist/[A-Za-z0-9._/-]+" "$REPO_ROOT/demo/showcase/index.html" | sort -u | while IFS= read -r ref; do
  [ -f "$STAGE$ref" ] || warn "index.html references $ref, which is not in DIST_ALLOWLIST (404)"
done
echo "morphdeck demo staging; rebuilt by demo/run-demo.sh" > "$STAGE/$MARKER"
ok "rebuilt $STAGE ($(find "$STAGE" -type f | wc -l | tr -d ' ') files)"

# ---------- 4. Web server ----------
echo
bold "Showcase web server"
URL="http://$HOST:$PORT"
if curl -sf -o /dev/null "$URL/$MARKER" 2>/dev/null; then
  ok "demo web server already serving $STAGE on $HOST:$PORT (reusing)"
else
  if curl -sf -o /dev/null "$URL/demo/showcase/index.html" 2>/dev/null \
    || lsof -nP -iTCP:"$PORT" -sTCP:LISTEN >/dev/null 2>&1; then
    warn "port $PORT is busy with another server (an older run-demo.sh that served the whole repo?)."
    lsof -nP -iTCP:"$PORT" -sTCP:LISTEN 2>/dev/null | sed 's/^/      /'
    warn "Stop it (kill <PID> above), then re-run demo/run-demo.sh."
    exit 1
  fi
  ( nohup python3 -m http.server "$PORT" --bind "$HOST" --directory "$STAGE" </dev/null >"$HTTP_LOG" 2>&1 & )
  sleep 1
  if curl -sf -o /dev/null "$URL/$MARKER" && curl -sf -o /dev/null "$URL/demo/showcase/index.html"; then
    ok "serving $STAGE on $HOST:$PORT only (log: $HTTP_LOG)"
  else
    warn "web server failed to start — see $HTTP_LOG"
    exit 1
  fi
fi

echo
bold "▶ Open the showcase:"
echo
echo "    $URL/demo/showcase/"
echo
if [ "$SERVER_OK" = "1" ]; then
  echo "Worldserver is live. For the console grant demo: docker attach ac-worldserver"
  echo "(detach with Ctrl-p Ctrl-q). Full script: demo/DEMO_SCRIPT.md"
else
  echo "Worldserver not confirmed — showcase-only mode still works. Recovery: demo/DEMO_SCRIPT.md"
fi
