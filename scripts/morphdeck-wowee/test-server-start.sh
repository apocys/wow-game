#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/../.."

if [[ "${MORPHDECK_ALLOW_WORLD_START:-}" != "YES" ]]; then
  cat >&2 <<'EOF'
Refusing to start ac-worldserver without explicit approval.
Run only for an active test window:
  MORPHDECK_ALLOW_WORLD_START=YES scripts/morphdeck-wowee/test-server-start.sh
EOF
  exit 2
fi

available_kib=$(awk '/MemAvailable:/ {print $2}' /proc/meminfo)
minimum_kib=$((4 * 1024 * 1024))
if (( available_kib < minimum_kib )); then
  printf 'Refusing start: MemAvailable=%s KiB, minimum=%s KiB (4 GiB).\n' "$available_kib" "$minimum_kib" >&2
  exit 3
fi

printf 'Starting bounded MorphDeck test runtime...\n'
timeout 20s docker compose up -d ac-database ac-db-import ac-authserver ac-worldserver

ready=0
for attempt in $(seq 1 18); do
  if timeout 8s docker logs --tail 160 ac-worldserver 2>&1 | grep -Eq 'worldserver-daemon.*ready|World Initialized'; then
    ready=1
    break
  fi
  sleep 5
done

if (( ready == 0 )); then
  printf 'Worldserver did not become ready within 90 seconds. Stopping it to protect RAM.\n' >&2
  timeout 20s docker stop ac-worldserver >/dev/null || true
  exit 4
fi

timeout 8s docker inspect -f '{{.Name}} status={{.State.Status}} running={{.State.Running}} started={{.State.StartedAt}}' \
  ac-database ac-authserver ac-worldserver

if ! ss -ltn | grep -q ':3724 '; then
  printf 'Auth port 3724 is not listening. Stopping worldserver.\n' >&2
  timeout 20s docker stop ac-worldserver >/dev/null || true
  exit 5
fi
if ! ss -ltn | grep -q ':8085 '; then
  printf 'World port 8085 is not listening. Stopping worldserver.\n' >&2
  timeout 20s docker stop ac-worldserver >/dev/null || true
  exit 6
fi

printf '\nRuntime ready. Keep access private through the SSH tunnel documented in LAPTOP_TEST_GUIDE.md.\n'
printf 'Create the test account from the server console if needed:\n'
printf '  timeout 10s docker inspect -f "{{.State.Running}}" ac-worldserver\n'
printf '  docker attach ac-worldserver\n'
printf '  AC> account create <USERNAME> <PASSWORD>\n'
printf '  AC> account set gmlevel <USERNAME> 3 -1   # only if GM access is needed\n'
printf 'Username max: 17 characters. Password max: 16 characters.\n'
printf 'Detach safely with Ctrl-P then Ctrl-Q. Do NOT press Ctrl-C.\n\n'
printf 'After testing, stop the RAM-heavy process:\n'
printf '  scripts/morphdeck-wowee/test-server-stop.sh\n'
