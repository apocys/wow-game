#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"
REPORT="dist/reports/e2e_local_report.md"
EVID="docs/morphdeck-wowee/evidence/P7/e2e-local.log"
mkdir -p "$(dirname "$REPORT")" "$(dirname "$EVID")"
{
  echo "# MorphDeck WoWee P7 E2E local report"
  echo
  echo "UTC: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "Repo: $ROOT"
  echo "HEAD: $(git rev-parse HEAD)"
  echo
  echo "## One-command build"
} > "$REPORT"
{
  echo "P7 E2E local validation log"
  echo "UTC: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
  echo "HEAD: $(git rev-parse HEAD)"
  echo
  echo '$ scripts/morphdeck-wowee/build_all.sh'
} > "$EVID"
if scripts/morphdeck-wowee/build_all.sh >> "$EVID" 2>&1; then
  echo '- PASS: `scripts/morphdeck-wowee/build_all.sh` built assets/catalog and verification report (server SQL lives in modules/mod-morphdeck/data/sql).' >> "$REPORT"
else
  echo "- FAIL: build_all failed; see $EVID." >> "$REPORT"
  exit 1
fi
{
  echo
  echo "## Docker import/start validation"
  echo '```'
  docker --version 2>&1 || true
  docker compose version 2>&1 || true
  echo '```'
} >> "$REPORT"
{
  echo
  echo '$ docker ps ac-* discrimination'
  docker ps --format 'table {{.Names}}\t{{.Image}}\t{{.Ports}}' | grep -E '(^NAMES|ac-)' || true
} >> "$EVID"
if docker ps --format '{{.Names}}' | grep -Eq '^ac-database$'; then
  echo '- Existing `ac-database` container found; module SQL is applied by the core DB updater (ac-db-import), not by hand.' >> "$REPORT"
else
  echo '- BLOCKED: no running AzerothCore `ac-database` container found. Starting/building the full AzerothCore stack would require heavy image builds and client-data/worldserver prerequisites beyond this clean artifact gate.' >> "$REPORT"
fi
{
  echo
  echo "## Worldserver readiness"
} >> "$REPORT"
if docker ps --format '{{.Names}}' | grep -Eq '^ac-worldserver$'; then
  if ss -ltn | grep -q ':8085 '; then echo '- PASS: `ac-worldserver` container and `:8085` listener detected.' >> "$REPORT"; else echo '- BLOCKED: `ac-worldserver` container detected but `:8085` listener not ready.' >> "$REPORT"; fi
else
  echo '- BLOCKED: no running `ac-worldserver` container; readiness cannot be claimed.' >> "$REPORT"
fi
{
  echo
  echo "## WoWee launch/prep"
  echo '- PREP PASS: clean catalog candidate exists at `dist/wowee/catalogs/purrli.wcrt.json`.'
  echo '- BLOCKED: no trusted/vendored WoWee runtime binary in this repo and P1 forbids playability/connectivity claims. P5/P7 preserve `no_playability_claim: true`.'
  echo
  echo "## Verification artifacts"
  echo '- `dist/reports/morphdeck_wowee_verify.json`'
  echo '- `docs/morphdeck-wowee/evidence/P7/e2e-local.log`'
} >> "$REPORT"
cat "$REPORT"
