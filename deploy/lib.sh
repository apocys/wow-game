#!/usr/bin/env bash
# Shared helpers for deploy/*.sh. Source this file; do not execute it.
#
# Secrets: the DB root password is never read by these scripts. Every MySQL client runs inside the ac-database
# container and takes the password from that container's own MYSQL_ROOT_PASSWORD via MYSQL_PWD, so it never
# appears on a host command line, in `ps`, or in shell history.

if [[ "${BASH_SOURCE[0]}" == "$0" ]]; then
  echo "deploy/lib.sh is a library; source it from another script." >&2
  exit 1
fi

DEPLOY_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# MORPHDECK_REPO_ROOT lets a copy of these scripts that lives outside the checkout (the rollback kit, RUNBOOK §4)
# act on the real checkout. deploy/.env and BACKUP_DIR are always resolved against REPO_ROOT, not DEPLOY_DIR.
if [[ -n "${MORPHDECK_REPO_ROOT:-}" ]]; then
  REPO_ROOT="$(cd "$MORPHDECK_REPO_ROOT" && pwd)" || {
    echo "ERROR: MORPHDECK_REPO_ROOT is not a directory: $MORPHDECK_REPO_ROOT" >&2
    exit 1
  }
else
  REPO_ROOT="$(cd "$DEPLOY_DIR/.." && pwd)"
fi
DEPLOY_ENV_FILE="$REPO_ROOT/deploy/.env"
DB_CONTAINER="ac-database"

die() {
  echo "ERROR: $*" >&2
  exit 1
}

info() {
  echo "$*"
}

# deploy_env_get KEY: print the value of KEY from deploy/.env (empty if the file or the key is absent). The file is
# parsed, not sourced, so the password it contains is never loaded into this shell. Only call it for non-secret keys.
deploy_env_get() {
  local want="$1" key value
  [[ -f "$DEPLOY_ENV_FILE" ]] || return 0
  while IFS='=' read -r key value; do
    if [[ "$key" == "$want" ]]; then
      value="${value%$'\r'}"
      value="${value#\"}"
      value="${value%\"}"
      value="${value#\'}"
      value="${value%\'}"
      printf '%s\n' "$value"
      return 0
    fi
  done < <(grep -E "^${want}=" "$DEPLOY_ENV_FILE" || true)
}

# Read only BACKUP_DIR and BACKUP_KEEP from deploy/.env (if present). Values already set in the environment win.
load_deploy_env() {
  [[ -n "${BACKUP_DIR:-}" ]] || BACKUP_DIR="$(deploy_env_get BACKUP_DIR)"
  [[ -n "${BACKUP_KEEP:-}" ]] || BACKUP_KEEP="$(deploy_env_get BACKUP_KEEP)"

  BACKUP_DIR="${BACKUP_DIR:-./var/backups}"
  BACKUP_KEEP="${BACKUP_KEEP:-14}"

  # Relative paths are relative to the repository root, whatever the caller's cwd.
  if [[ "$BACKUP_DIR" != /* ]]; then
    BACKUP_DIR="$REPO_ROOT/${BACKUP_DIR#./}"
  fi
  if ! [[ "$BACKUP_KEEP" =~ ^[1-9][0-9]*$ ]]; then
    die "BACKUP_KEEP must be a positive integer (got '$BACKUP_KEEP')"
  fi
}

container_running() {
  [[ "$(docker inspect -f '{{.State.Running}}' "$1" 2>/dev/null || true)" == "true" ]]
}

require_container() {
  command -v docker >/dev/null 2>&1 || die "docker is not installed or not on PATH"
  container_running "$1" || die "container $1 is not running"
}

# Run a command inside ac-database with MYSQL_PWD taken from the container's own environment.
# Usage: db_exec mysql -uroot -N -B -e "SELECT 1"
#        some_producer | db_exec mysql -uroot
db_exec() {
  # shellcheck disable=SC2016  # $MYSQL_ROOT_PASSWORD and $@ must expand inside the container, not here.
  docker exec -i "$DB_CONTAINER" sh -c 'MYSQL_PWD="$MYSQL_ROOT_PASSWORD" exec "$@"' sh "$@"
}
