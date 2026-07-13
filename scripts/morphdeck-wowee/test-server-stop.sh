#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/../.."

printf 'Stopping RAM-heavy worldserver...\n'
timeout 20s docker stop ac-worldserver >/dev/null || true

if pgrep -x worldserver >/dev/null; then
  printf 'worldserver process still exists after docker stop:\n' >&2
  ps -C worldserver -o pid,%mem,rss,etime,cmd >&2
  exit 1
fi

timeout 8s docker inspect -f '{{.Name}} status={{.State.Status}} running={{.State.Running}}' \
  ac-worldserver ac-authserver ac-database
free -h

printf 'Worldserver is stopped. Authserver/database remain available for the next bounded test window.\n'
