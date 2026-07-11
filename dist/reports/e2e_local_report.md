# MorphDeck WoWee P7 E2E local report

UTC: 2026-07-11T20:08:40Z
Repo: /home/apocyz_runner/wow-game
HEAD: 5bebcc27de1db14997879ae916e5b496bee2533e

## One-command build
- PASS: `scripts/morphdeck-wowee/build_all.sh` built assets/catalog/SQL and verification report.

## Docker import/start validation
```
Docker version 29.1.3, build 29.1.3-0ubuntu3~24.04.2
Docker Compose version 2.40.3+ds1-0ubuntu1~24.04.1
```
- BLOCKED: no running AzerothCore `ac-database` container found. Starting/building the full AzerothCore stack would require heavy image builds and client-data/worldserver prerequisites beyond this clean artifact gate.

## Worldserver readiness
- BLOCKED: no running `ac-worldserver` container; readiness cannot be claimed.

## WoWee launch/prep
- PREP PASS: clean catalog candidate exists at `dist/wowee/catalogs/purrli.wcrt.json`.
- BLOCKED: no trusted/vendored WoWee runtime binary in this repo and P1 forbids playability/connectivity claims. P5/P7 preserve `no_playability_claim: true`.

## Verification artifacts
- `dist/reports/morphdeck_wowee_verify.json`
- `docs/morphdeck-wowee/evidence/P7/e2e-local.log`
