#!/usr/bin/env bash
set -euo pipefail
REPO="/home/apocyz_runner/wow-game"
STATUS_DIR="$REPO/docs/morphdeck-wowee/status"
STATE_FILE="$STATUS_DIR/last_status_utc.txt"
LOG_FILE="$STATUS_DIR/watchdog.log"
mkdir -p "$STATUS_DIR"
now_epoch=$(date -u +%s)
now_iso=$(date -u +%Y-%m-%dT%H:%M:%SZ)
last_epoch=0
if [[ -f "$STATE_FILE" ]]; then
  last_iso=$(cat "$STATE_FILE" || true)
  last_epoch=$(date -u -d "$last_iso" +%s 2>/dev/null || echo 0)
fi
age=$((now_epoch-last_epoch))
if (( age < 1800 )); then
  echo "$now_iso skip age=${age}s" >> "$LOG_FILE"
  exit 0
fi
cd "$REPO"
phase=$(grep -m1 '^- Phase:' docs/morphdeck-wowee/PROGRESS.md | sed 's/^- Phase: //')
commit=$(git rev-parse --short HEAD)
evidence=$(find docs/morphdeck-wowee/evidence/P1 -maxdepth 1 -type f -printf '%TY-%Tm-%Td %TH:%TM %p\n' | sort | tail -1 | cut -d' ' -f3-)
msg="MorphDeck watchdog status
Phase: ${phase:-unknown}
Latest commit: ${commit}
Latest evidence: ${evidence:-none}
Current work item: P1 Sentinel review / claim-level gate verification
Blocker: none verified
User input required: no"
# Prefer OpenClaw message CLI if available; otherwise leave explicit outbox artifact for operator pickup.
if command -v openclaw >/dev/null 2>&1; then
  if openclaw message send --channel telegram --target 383031733 --message "$msg" >> "$LOG_FILE" 2>&1; then
    echo "$now_iso" > "$STATE_FILE"
    echo "$now_iso sent via openclaw commit=$commit" >> "$LOG_FILE"
    exit 0
  fi
fi
printf '%s\n\n%s\n' "$now_iso" "$msg" > "$STATUS_DIR/pending_status.md"
echo "$now_iso pending artifact written commit=$commit" >> "$LOG_FILE"
echo "$now_iso" > "$STATE_FILE"
