#!/usr/bin/env bash
# Dump the realm databases from the running ac-database container to a gzip file.
#
# Usage: deploy/backup.sh [--with-world] [label]
#   No label     -> acore-<UTC yyyymmddThhmmssZ>.sql.gz         (rotated: newest BACKUP_KEEP are kept)
#   label        -> acore-<UTC yyyymmddThhmmssZ>-<label>.sql.gz (never rotated; e.g. pre-upgrade, pre-restore)
#   --with-world -> also dump acore_world. Required for the pre-upgrade backup (RUNBOOK §3/§4): a rollback must put
#                   acore_world back to the release it returns to, and ac-db-import never removes newer rows.
#
# Always dumped: acore_characters and acore_auth. acore_world only with --with-world (daily backups skip it: it is
# rebuilt from the repository's SQL by ac-db-import, so a daily copy adds size but no data).
# Settings (deploy/.env or environment): BACKUP_DIR (default ./var/backups), BACKUP_KEEP (default 14).
#
# Concurrency: one backup at a time per BACKUP_DIR (flock, or a mkdir lock where flock is missing). The dump is
# written to a mktemp file in BACKUP_DIR and published with a hard link, which fails instead of overwriting an
# existing file of the same name.
set -euo pipefail

# shellcheck source=deploy/lib.sh
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib.sh"

with_world=0
label=""
while [[ $# -gt 0 ]]; do
  case "$1" in
    --with-world) with_world=1; shift ;;
    -h|--help) sed -n '2,16p' "$0"; exit 0 ;;
    -*) die "unknown option: $1" ;;
    *)
      [[ -z "$label" ]] || die "only one label is allowed (got '$label' and '$1')"
      label="$1"
      shift
      ;;
  esac
done
if [[ -n "$label" && ! "$label" =~ ^[A-Za-z0-9_-]+$ ]]; then
  die "label may only contain letters, digits, '-' and '_' (got '$label')"
fi

databases=(acore_characters acore_auth)
(( with_world == 0 )) || databases+=(acore_world)

load_deploy_env
require_container "$DB_CONTAINER"

umask 077
mkdir -p "$BACKUP_DIR"

tmp=""
lock_dir=""
cleanup() {
  [[ -z "$tmp" ]] || rm -f -- "$tmp"
  [[ -z "$lock_dir" ]] || rm -rf -- "$lock_dir"
}
trap cleanup EXIT

# --- Lock (held until exit) ---------------------------------------------------------------------------------------
lock_wait=900
if command -v flock >/dev/null 2>&1; then
  exec 9>"$BACKUP_DIR/.backup.lock"
  flock -w "$lock_wait" 9 || die "another backup in $BACKUP_DIR still holds the lock after ${lock_wait}s"
else
  candidate="$BACKUP_DIR/.backup.lock.d"
  waited=0
  until mkdir "$candidate" 2>/dev/null; do
    holder="$(cat "$candidate/pid" 2>/dev/null || true)"
    if [[ "$holder" =~ ^[0-9]+$ ]] && ! kill -0 "$holder" 2>/dev/null; then
      echo "removing stale backup lock of pid $holder" >&2
      rm -rf -- "$candidate"
      continue
    fi
    (( waited < lock_wait )) || die "another backup (pid ${holder:-unknown}) holds $candidate after ${lock_wait}s"
    sleep 1
    waited=$((waited + 1))
  done
  lock_dir="$candidate"
  echo "$$" >"$lock_dir/pid"
fi

# --- Dump -----------------------------------------------------------------------------------------------------------
# The name is chosen after the lock is held, so a backup that waited gets its own timestamp.
stamp="$(date -u +%Y%m%dT%H%M%SZ)"
name="acore-${stamp}${label:+-$label}.sql.gz"
dest="$BACKUP_DIR/$name"
[[ ! -e "$dest" ]] || die "$dest already exists"

tmp="$(mktemp "$BACKUP_DIR/.acore-partial.XXXXXX")"

if ! db_exec mysqldump -uroot --single-transaction --quick --routines \
  --databases "${databases[@]}" </dev/null | gzip > "$tmp"; then
  die "mysqldump failed; no backup written"
fi

size="$(wc -c < "$tmp" | tr -d ' ')"
if (( size <= 1024 )); then
  die "dump is only $size bytes; no backup written"
fi

if ! gzip -dc "$tmp" | tail -n 1 | grep -q "Dump completed"; then
  die "dump does not end with 'Dump completed'; no backup written"
fi

chmod 600 "$tmp"
# Publish without clobbering: `ln` fails if $dest exists (atomic on one filesystem), unlike a plain mv.
if ! ln -- "$tmp" "$dest"; then
  [[ -e "$dest" ]] && die "$dest appeared while dumping; refusing to overwrite it (dump discarded)"
  die "could not publish $dest (does BACKUP_DIR's filesystem support hard links?); dump discarded"
fi
rm -f -- "$tmp"
tmp=""

# --- Retention (still under the lock): only unlabelled files take part. ---------------------------------------------
# Names sort chronologically, newest first after `sort -r`.
shopt -s nullglob
unlabelled=()
for f in "$BACKUP_DIR"/acore-*.sql.gz; do
  if [[ "$(basename "$f")" =~ ^acore-[0-9]{8}T[0-9]{6}Z\.sql\.gz$ ]]; then
    unlabelled+=("$f")
  fi
done
shopt -u nullglob

if (( ${#unlabelled[@]} > BACKUP_KEEP )); then
  printf '%s\n' "${unlabelled[@]}" | sort -r | tail -n +"$((BACKUP_KEEP + 1))" | while IFS= read -r old; do
    rm -f -- "$old"
    info "rotated out: $old"
  done
fi

info "backup: $dest ($(du -h "$dest" | cut -f1 | tr -d ' '), $size bytes; databases: ${databases[*]})"
