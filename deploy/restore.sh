#!/usr/bin/env bash
# Restore a deploy/backup.sh dump into the running ac-database container. DESTRUCTIVE.
#
# Usage: CONFIRM_RESTORE=yes deploy/restore.sh [--rollback] <acore-....sql.gz>
#
# Restores every database the dump contains. Only two database sets are accepted (anything else is refused before
# anything is touched):
#   acore_auth acore_characters              a daily backup (deploy/backup.sh)
#   acore_auth acore_characters acore_world  a --with-world backup (deploy/backup.sh --with-world pre-upgrade)
# Tables are dropped and recreated from the dump; tables that exist in the database but not in the dump are left
# in place.
#
# --rollback (RUNBOOK §4): the dump MUST contain exactly acore_auth, acore_characters and acore_world. A release
# rollback that restored characters/auth but kept the newer release's world content would leave the old worldserver
# reading newer quests, loot, command levels, ... So a dump without acore_world is refused, before the pre-restore
# backup and before any import.
#
# Preconditions (checked, all before anything is written): the dump is a complete gzip'd mysqldump ending in
# "Dump completed" with a supported database set, ac-worldserver and ac-authserver are stopped, ac-database is
# running, CONFIRM_RESTORE=yes. A `pre-restore` backup of the same databases is taken automatically first.
#
# MORPHDECK_REPO_ROOT=<checkout> lets a copy of deploy/ outside the checkout (rollback kit) find deploy/.env and
# BACKUP_DIR of the real checkout.
set -euo pipefail

# shellcheck source=deploy/lib.sh
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib.sh"

usage() {
  echo "Usage: CONFIRM_RESTORE=yes $0 [--rollback] <backup.sql.gz>" >&2
  exit 1
}

rollback=0
file=""
while [[ $# -gt 0 ]]; do
  case "$1" in
    --rollback) rollback=1; shift ;;
    -h|--help) sed -n '2,24p' "$0"; exit 0 ;;
    -*) die "unknown option: $1" ;;
    *)
      [[ -z "$file" ]] || usage
      file="$1"
      shift
      ;;
  esac
done
[[ -n "$file" ]] || usage
[[ -f "$file" && -r "$file" ]] || die "backup file not found or not readable: $file"
gzip -t "$file" 2>/dev/null || die "not a valid gzip file: $file"

# --- Validate the dump's database set (nothing has been touched yet) ------------------------------------------------
# mysqldump --databases writes one "-- Current Database: `name`" comment and one "USE `name`;" statement per database.
# Both are collected: the USE statements are what actually decides where the import writes.
# shellcheck disable=SC2016  # the backticks are literal characters of the dump, not a command substitution.
dump_dbs="$(gzip -dc "$file" | sed -n 's/^-- Current Database: `\([A-Za-z0-9_]*\)`$/\1/p' \
  | LC_ALL=C sort -u | tr '\n' ' ')"
dump_dbs="${dump_dbs% }"
# shellcheck disable=SC2016
use_dbs="$(gzip -dc "$file" | sed -n 's/^USE `\([^`]*\)`;$/\1/p' | LC_ALL=C sort -u | tr '\n' ' ')"
use_dbs="${use_dbs% }"
[[ -n "$dump_dbs" ]] || die "no '-- Current Database:' lines in $file; not a deploy/backup.sh dump"
[[ "$use_dbs" == "$dump_dbs" ]] \
  || die "database comments ($dump_dbs) and USE statements (${use_dbs:-none}) of $file disagree; refusing"
gzip -dc "$file" | tail -n 1 | grep -q "Dump completed" \
  || die "$file does not end with 'Dump completed' (truncated or not a deploy/backup.sh dump); refusing"

SET_DAILY="acore_auth acore_characters"
SET_FULL="acore_auth acore_characters acore_world"
if (( rollback == 1 )); then
  if [[ "$dump_dbs" != "$SET_FULL" ]]; then
    echo "REFUSED (--rollback): $file contains [$dump_dbs]; a rollback needs exactly [$SET_FULL]." >&2
    echo "  Use the 'pre-upgrade' backup taken with 'deploy/backup.sh --with-world' (RUNBOOK §3 step 7)." >&2
    echo "  A daily backup has no acore_world and would leave the newer release's world content in place." >&2
    echo "  Nothing was changed." >&2
    exit 1
  fi
elif [[ "$dump_dbs" != "$SET_DAILY" && "$dump_dbs" != "$SET_FULL" ]]; then
  echo "REFUSED: $file contains [$dump_dbs]; supported sets are [$SET_DAILY] (daily backup)" \
    "or [$SET_FULL] (--with-world backup). Nothing was changed." >&2
  exit 1
fi
with_world=0
[[ "$dump_dbs" == "$SET_FULL" ]] && with_world=1

if (( with_world == 1 )); then
  world_line="acore_world: restored from the dump (world content returns to the dumped release)"
else
  world_line="acore_world: untouched (dump has no acore_world; it keeps its current content)"
fi

cat <<EOF
Restore plan
  source file : $file
  mode        : $( (( rollback == 1 )) && echo "rollback (auth + characters + world verified)" || echo "restore")
  databases   : $dump_dbs
  overwrites  : every table of those databases contained in the dump
                (characters, inventories, quests, MorphDeck cards/fragments/energy, accounts, realmlist, ...)
  $world_line
  first       : an automatic 'pre-restore' backup of the same databases
EOF

refuse=0
running="$(docker ps --format '{{.Names}}')"
for c in ac-worldserver ac-authserver; do
  if grep -qx "$c" <<<"$running"; then
    echo "REFUSED: $c is running. Stop it first:" >&2
    echo "  docker compose --env-file deploy/.env -f docker-compose.yml -f deploy/docker-compose.prod.yml" \
      "stop ac-worldserver ac-authserver" >&2
    refuse=1
  fi
done
if [[ "${CONFIRM_RESTORE:-}" != "yes" ]]; then
  echo "REFUSED: set CONFIRM_RESTORE=yes to confirm that the data above will be overwritten." >&2
  refuse=1
fi
(( refuse == 0 )) || exit 1

require_container "$DB_CONTAINER"

info "Taking pre-restore backup..."
if (( with_world == 1 )); then
  "$DEPLOY_DIR/backup.sh" --with-world pre-restore
else
  "$DEPLOY_DIR/backup.sh" pre-restore
fi

info "Restoring $file ..."
gzip -dc "$file" | db_exec mysql -uroot

info "Row counts after restore:"
db_exec mysql -uroot -t -e "
SELECT 'acore_characters.characters' AS \`table\`, COUNT(*) AS \`rows\` FROM acore_characters.characters
UNION ALL SELECT 'character_morphdeck_state', COUNT(*) FROM acore_characters.character_morphdeck_state
UNION ALL SELECT 'character_morphdeck_cards', COUNT(*) FROM acore_characters.character_morphdeck_cards
UNION ALL SELECT 'character_morphdeck_fragments', COUNT(*) FROM acore_characters.character_morphdeck_fragments
UNION ALL SELECT 'acore_world.updates', COUNT(*) FROM acore_world.updates;
" </dev/null

info "Restore complete. Start the servers CLOSED to players (maintenance overlay), smoke-test, then reopen:"
info "  docker compose --env-file deploy/.env -f docker-compose.yml -f deploy/docker-compose.prod.yml \\"
info "    -f deploy/docker-compose.maintenance.yml up -d"
info "  (RUNBOOK §3 step 8-9 / §4 step 5; from the rollback kit use \$KIT/docker-compose.*.yml)"
