#!/usr/bin/env bash
# qa-login.sh — reset a QA account's password via SOAP, then launch the WoWee client.
#
# Why: the SRP verifier in acore_auth.account has gone stale 6 times and every time
# the client reports "Account not found". Resetting first is one SOAP call and
# makes the launch deterministic. Also frees the terrain worker's RAM trap.
#
# Usage:
#   scripts/qa-login.sh [ACCOUNT] [PASSWORD] [CHARACTER] [-- extra wowee args]
#   scripts/qa-login.sh                       # WOWEEQA2 / Qa2pass123 / Apocys, interactive
#   scripts/qa-login.sh WOWEEPROBE Probe1234 Morphhero -- --auto-shot '12000=/tmp/a.png' --auto-exit-ms 15000
set -euo pipefail

ACCOUNT="${1:-WOWEEQA2}"; PASSWORD="${2:-Qa2pass123}"; CHARACTER="${3:-Apocys}"
shift $(( $# > 3 ? 3 : $# )) || true
[ "${1:-}" = "--" ] && shift
RELEASE_DIR="${WOWEE_RELEASE_DIR:-$(ls -td "$HOME"/Documents/WoWee-private-releases/wowee-macos-arm64-*/ 2>/dev/null | head -1)}"
SOAP_URL="${WOWEE_SOAP_URL:-http://127.0.0.1:7878/}"
SOAP_AUTH="${WOWEE_SOAP_AUTH:-GMAGENT:Gmagent123}"

step() { printf '\033[1;34m==>\033[0m %s\n' "$*"; }
fail() { printf '\033[1;31mFAIL\033[0m %s\n' "$*" >&2; exit 1; }

step "Server stack"
for p in 3724 8085; do nc -z 127.0.0.1 $p 2>/dev/null || fail "port $p closed — start the ac-* containers first (docker compose up -d in ~/Projects/wow-game)"; done

step "Reset password for $ACCOUNT via SOAP"
BODY="<?xml version=\"1.0\"?><SOAP-ENV:Envelope xmlns:SOAP-ENV=\"http://schemas.xmlsoap.org/soap/envelope/\" xmlns:ns1=\"urn:AC\"><SOAP-ENV:Body><ns1:executeCommand><command>account set password $ACCOUNT $PASSWORD $PASSWORD</command></ns1:executeCommand></SOAP-ENV:Body></SOAP-ENV:Envelope>"
RESP=$(curl -s -m 15 -u "$SOAP_AUTH" -H 'Content-Type: text/xml' --data "$BODY" "$SOAP_URL" || true)
echo "$RESP" | grep -q 'password.*changed\|result' || fail "SOAP reset failed: ${RESP:0:200}"

step "RAM headroom (terrain worker pauses under 15% free)"
python3 - <<'EOF'
import subprocess
o=subprocess.check_output(['vm_stat']).decode()
d={k.strip():int(v.strip('. ')) for k,v in (l.split(':') for l in o.splitlines()[1:] if ':' in l)}
avail=(d['Pages free']+d['Pages inactive'])*16384
total=int(subprocess.check_output(['sysctl','-n','hw.memsize']))
pct=100*avail/total
print(f"    {avail/2**30:.1f} GB available ({pct:.0f}%)")
if pct<15: print("    WARNING: below 15% — quit Ollama / VMs or the world may not load")
EOF

step "Kill previous client"
pkill -x wowee 2>/dev/null || true; sleep 1

step "Launch from $RELEASE_DIR"
[ -x "$RELEASE_DIR/bin/wowee" ] || fail "no client at $RELEASE_DIR/bin/wowee"
cd "$RELEASE_DIR"
exec ./bin/wowee --auto-login 127.0.0.1 3724 "$ACCOUNT" "$PASSWORD" --auto-character "$CHARACTER" "$@"
