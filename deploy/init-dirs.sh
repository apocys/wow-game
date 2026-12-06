#!/usr/bin/env bash
# Create the host directories the stack writes to, with the right owners, BEFORE the first `up` (RUNBOOK §2).
#
# Usage: deploy/init-dirs.sh            (run with sudo when the current user is not the container user)
#
# Why: on rootful Docker on Linux, a missing bind-mount source is created by the Docker daemon as root:root. The
# AzerothCore images run as DOCKER_USER_ID:DOCKER_GROUP_ID (build args, default 1000:1000; apps/docker/Dockerfile
# runtime stage), and apps/docker/entrypoint.sh copies the default configs into the etc mount under `set -e`, so
# ac-db-import (the first container to start) exits non-zero on a root-owned directory and nothing else starts.
#
# What it does (idempotent):
#   etc  (DOCKER_VOL_ETC, default ./env/dist/etc) and its modules/ subdir  -> owner = container UID:GID
#   logs (DOCKER_VOL_LOGS, default ./env/dist/logs)                         -> owner = container UID:GID
#   BACKUP_DIR (default ./var/backups) -> owner = the operator (SUDO_UID:SUDO_GID under sudo, else you), mode 0700.
#     Backups are written on the host by deploy/backup.sh, not by a container, so they stay with the operator.
# Values come from the environment, else deploy/.env (non-secret keys only), else the compose defaults.
# Existing directories are re-owned recursively only if their top-level owner is wrong.
#
# Not needed with Docker Desktop (macOS/Windows) or rootless Docker, which map bind-mount ownership themselves;
# running it there is harmless when no chown is required.
set -euo pipefail

# shellcheck source=deploy/lib.sh
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib.sh"

[[ $# -eq 0 ]] || { sed -n '2,20p' "$0"; exit 1; }

setting() {
  local key="$1" default="$2" value="${!1:-}"
  [[ -n "$value" ]] || value="$(deploy_env_get "$key")"
  printf '%s\n' "${value:-$default}"
}

abs_path() {
  local p="$1"
  [[ "$p" == /* ]] && { printf '%s\n' "$p"; return; }
  printf '%s\n' "$REPO_ROOT/${p#./}"
}

uid="$(setting DOCKER_USER_ID 1000)"
gid="$(setting DOCKER_GROUP_ID 1000)"
[[ "$uid" =~ ^[0-9]+$ && "$gid" =~ ^[0-9]+$ ]] || die "DOCKER_USER_ID/DOCKER_GROUP_ID must be numeric (got '$uid:$gid')"

etc_dir="$(abs_path "$(setting DOCKER_VOL_ETC ./env/dist/etc)")"
logs_dir="$(abs_path "$(setting DOCKER_VOL_LOGS ./env/dist/logs)")"
load_deploy_env   # sets BACKUP_DIR (absolute)

op_uid="${SUDO_UID:-$(id -u)}"
op_gid="${SUDO_GID:-$(id -g)}"
me="$(id -u)"

owner_of() {
  stat -c '%u:%g' "$1" 2>/dev/null || stat -f '%u:%g' "$1"
}

# ensure_dir <dir> <uid> <gid> <mode>
ensure_dir() {
  local dir="$1" want="$2:$3" mode="$4" have
  if [[ ! -d "$dir" ]]; then
    mkdir -p "$dir" || die "cannot create $dir: re-run with sudo (sudo deploy/init-dirs.sh)"
    info "created  $dir"
  fi
  have="$(owner_of "$dir")"
  if [[ "$have" != "$want" ]]; then
    if [[ "$me" == "0" ]]; then
      chown -R "$want" "$dir"
      info "chowned  $dir -> $want (recursive)"
    elif [[ "${have%%:*}" == "$2" && "$me" == "$2" ]] && chgrp -R "$3" "$dir" 2>/dev/null; then
      # Right user, wrong group (e.g. BSD/macOS: a new directory takes its parent's group). The owner may fix the
      # group without root when it is a member of it.
      info "chgrp'd  $dir -> group $3 (recursive)"
    else
      die "$dir is owned by $have, needs $want: re-run with sudo (sudo deploy/init-dirs.sh)"
    fi
  fi
  chmod "$mode" "$dir"
  info "ok       $dir ($want, $mode)"
}

# The etc mount must exist before modules/ so that both end up with the container owner.
ensure_dir "$etc_dir" "$uid" "$gid" 0755
ensure_dir "$etc_dir/modules" "$uid" "$gid" 0755
ensure_dir "$logs_dir" "$uid" "$gid" 0755
ensure_dir "$BACKUP_DIR" "$op_uid" "$op_gid" 0700

info "Host directories ready for container user $uid:$gid."
