# MorphDeck WoWee — Presentation Package

## Executive summary

MorphDeck now has an evidence-gated, repeatable clean-content factory from one in-repo creature definition to generated asset, animation metadata, WoWee catalog candidate, schema-aware AzerothCore SQL, verification queries, and a live AzerothCore database/runtime proof.

The demonstrated sample is **Purrli** (`entry 910001`): live DB evidence shows display `5555`, scale `0.7`, probability `1`, and one spawn row. AzerothCore worldserver also reached its ready state; fresh socket evidence captured auth/world listeners (`3724`/`8085`), while the prior live status artifact records the SOAP `7878` port mapping. It was then intentionally stopped on 2026-07-13 for RAM protection at operator request; that is not a product failure.

The boundary is equally important: this package does **not** prove a distributable clean WoWee client or an end-user login/play session. WoWee remains a catalog research/tooling route with client connectivity and full-client distribution at **NO-GO / unverified**.

## P0–P8 in one slide

| Phase | Result | Strongest evidence |
|---|---|---|
| P0 | Mission controls, evidence rules, continuity packet | `evidence/P0/2026-07-10-reviewer-time-snapshot.md` |
| P1 | WoWee build/catalog path qualified; connectivity and full clean distribution rejected | `evidence/P1/2026-07-11-p1-claim-level-verdicts.md` |
| P2 | Existing-tool audit selected a contained pipeline | `evidence/P2-2026-07-11-tooling-audit-metadata.log` |
| P3 | Deterministic clean Purrli GLB + validation + preview | `evidence/P3/gltf-validation.json` |
| P4 | Deterministic creature animation action set + preview | `evidence/P4/verify-after-p4.json` |
| P5 | Generated WoWee WCRT catalog candidate, without playability claim | `evidence/P5/catalog-build.log` |
| P6 | Idempotent, schema-aware AzerothCore SQL + verification SQL | `evidence/P6/sql-static-verification.log` |
| P7 | One-command artifact factory and E2E report | `evidence/P7/e2e-local.log` |
| P8 | Live DB rows and ready worldserver; presentation-ready proof | `evidence/P8/2026-07-12-live-db-verify.log` and `evidence/P8/2026-07-13-watchdog-runtime.log` |

## Exact bounded demo runbook

For the complete remote Windows/macOS procedure, SSH tunnel, account creation, acceptance matrix, and mandatory shutdown, use [`LAPTOP_TEST_GUIDE.md`](LAPTOP_TEST_GUIDE.md).

All Docker operations must be bounded. Never run plain `docker ...` or `docker compose ...` in this environment.

### 1. Build and inspect the clean artifact package

```bash
cd /home/apocyz_runner/wow-game
timeout 20s scripts/morphdeck-wowee/build_all.sh
python3 scripts/morphdeck-wowee/verify_outputs.py

ls -lh \
  dist/assets/purrli_clean_sample.glb \
  dist/previews/purrli_clean_sample.svg \
  dist/previews/purrli_clean_sample_animation.svg \
  dist/wowee/catalogs/purrli.wcrt.json \
  dist/sql/world/2026_07_11_00_morphdeck_purrli.sql \
  dist/sql/world/verify_morphdeck_purrli.sql
```

Presentation path: show the two SVG previews, then the WCRT JSON and generated SQL side-by-side to establish that one clean content source drives both outputs.

### 2. Server start/readiness — only with operator approval and adequate RAM

The current approved state is **stopped for RAM protection**. Do not start or restart `ac-worldserver` unless the operator explicitly clears it.

When cleared, the bounded commands are:

```bash
timeout 20s docker compose up -d ac-database ac-db-import ac-authserver ac-worldserver
timeout 10s docker inspect -f '{{.Name}} {{.State.Status}} {{.State.Running}} {{.State.StartedAt}}' ac-authserver ac-worldserver
timeout 10s docker logs --tail 200 ac-worldserver 2>&1 | grep -E 'World Initialized|worldserver-daemon.*ready'
ss -ltn '( sport = :3724 or sport = :7878 or sport = :8085 )'
```

Expected readiness evidence:

```text
WORLD: World Initialized In 0 Minutes 11 Seconds
AzerothCore ... (worldserver-daemon) ready...
LISTEN ... :3724
LISTEN ... :7878
LISTEN ... :8085
```

If any Docker command times out, stop using Docker CLI. Inspect `ps`, `/proc/<worldserver-pid>/cwd`, and `ss`, preserve the timeout as a tooling blocker, and do not infer container state.

### 3. Live DB content check

With the database running and only when runtime checks are approved:

```bash
timeout 10s docker exec -i ac-database \
  mysql -uroot -ppassword acore_world \
  < dist/sql/world/verify_morphdeck_purrli.sql
```

Use the configured root password if it differs from the local default. Expected rows:

```text
910001  Purrli  MorphDeck Clean Sample
910001  5555    0.7  1
purrli_spawn_rows
1
```

The actual verified output is retained in `evidence/P8/2026-07-12-live-db-verify.log`.

### 4. Client connection requirements

A client play demo requires all of the following, which are not included or proven by this repository:

1. A legally usable, trusted WoW-compatible client runtime and data set.
2. Client realmlist/auth configuration targeting the local auth listener on port `3724`.
3. Realm configuration advertising an address reachable by that client.
4. A test account and successful auth-to-world handoff to port `8085`.
5. Client-side model/catalog support that can resolve MorphDeck display/catalog content.

Until those gates are evidenced, do not describe WoWee as playable, AzerothCore-compatible in a live session, or safely distributable as a clean full client.

## Honest limitations and unverified claims

- **No client login/play capture:** server readiness is proven; client-to-server playability is not.
- **No distributable clean client:** the repository generates clean/original content artifacts, not a complete lawful client/data distribution.
- **WoWee WCRT is a catalog candidate:** import/validation tooling was exercised, but this does not prove the catalog renders in a live connected game.
- **Display `5555` is DB content proof, not visual in-client proof:** Purrli's DB association is verified; client rendering is not.
- **Current runtime is stopped:** the operator requested the worldserver stop for RAM protection after evidence capture. No restart should occur without approval.
- **Docker CLI reliability:** a previous unbounded `docker ps` hung. Every future Docker command must use `timeout 20s` or less.

## Fallback demo when no client is available

1. Open `dist/previews/purrli_clean_sample.svg` and `dist/previews/purrli_clean_sample_animation.svg`.
2. Show `content/creatures/purrli.yaml` as the single authored source.
3. Run the bounded build and verification commands from step 1.
4. Show the generated WCRT catalog and AzerothCore SQL.
5. Present the retained live DB rows from `evidence/P8/2026-07-12-live-db-verify.log`.
6. Present the retained ready-state/process/socket proof from `evidence/P8/2026-07-13-watchdog-runtime.log`.
7. Close with `evidence/P8/2026-07-13-worldserver-post-stop.log`, explaining that runtime was intentionally stopped to protect RAM after proof was captured.

This fallback demonstrates the complete authored-content-to-live-server-data chain without overstating client playability.
