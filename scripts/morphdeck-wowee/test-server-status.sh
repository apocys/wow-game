#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/../.."

printf '%s\n' '=== containers ==='
timeout 8s docker inspect -f '{{.Name}} status={{.State.Status}} running={{.State.Running}} started={{.State.StartedAt}}' \
  ac-database ac-authserver ac-worldserver

printf '%s\n' '=== ports ==='
ss -ltn | grep -E ':3724 |:8085 ' || true

printf '%s\n' '=== world readiness ==='
if timeout 8s docker inspect -f '{{.State.Running}}' ac-worldserver | grep -qx true; then
  timeout 8s docker logs --tail 160 ac-worldserver 2>&1 | grep -E 'World Initialized|worldserver-daemon.*ready|ERROR|FATAL' | tail -20 || true
else
  echo 'ac-worldserver is intentionally stopped.'
fi

printf '%s\n' '=== realm ==='
timeout 10s docker exec ac-database mysql -N -uroot -p"${DOCKER_DB_ROOT_PASSWORD:-password}" acore_auth \
  -e 'SELECT id,name,address,localAddress,localSubnetMask,port,gamebuild FROM realmlist;'

printf '%s\n' '=== accounts (count only) ==='
timeout 10s docker exec ac-database mysql -N -uroot -p"${DOCKER_DB_ROOT_PASSWORD:-password}" acore_auth \
  -e 'SELECT COUNT(*) FROM account;'

printf '%s\n' '=== memory ==='
free -h
