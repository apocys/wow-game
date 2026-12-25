# MorphDeck × AzerothCore — Production-Readiness Roadmap

Date: 2026-12-06. Scope: repo `apocys/wow-game`, module `modules/mod-morphdeck/`.

Specs (read in this order):

| File | Covers |
|---|---|
| `SPEC-00-conventions-and-ids.md` | Cross-cutting rules: ID registry, SQL file rules, DB access pattern, strings, lint, test layout. **Binding for every milestone.** |
| `SPEC-M0-defects-hardening.md` | Milestone 0 |
| `SPEC-M1-first-thorn-loop.md` | Milestone 1 |
| `SPEC-M2-wind-curl-deck-ui.md` | Milestone 2 |
| `SPEC-M3-ops-deployment.md` | Milestone 3 |

## 1. What "production ready" means here

> A self-hostable AzerothCore 3.3.5a realm, started from this repo with `docker compose`, on which a real player
> using an **unmodified stock 3.3.5a (12340) client** can play the first MorphDeck vertical slice end to end —
> bond Purrli, get and use Wind Curl with a real energy cost, take First Thorn from Warden Bramblewick, kill
> Thornback, loot Bramble Plate, turn in for Leaf Charm, and inspect their deck — and on which an operator can
> deploy, upgrade, back up and restore without losing character data or exposing secrets.

Concretely, all of these must hold:

1. **Playable on a stock client.** No content references a display, spell, map or DBC row that the stock client
   lacks. No client patch, addon or WoWee build is required.
2. **Complete loop.** Every step of the slice is reachable by a level-1 character of either faction, with no GM
   command.
3. **Safe.** No player-reachable command grants progression. No secret is hardcoded. DB and SOAP ports are not
   published by the production compose profile.
4. **Correct under repetition and concurrency.** Double kills, group kills, pet kills, relogs, and server restarts
   never duplicate, lose or corrupt a card, fragment or energy value. Deleting a character removes its rows.
5. **Non-blocking.** No synchronous DB query runs on a hot path (login, kill, item use, gossip).
6. **Repeatable.** A fresh `docker compose up` on an empty volume yields the full content with no manual SQL.
   An existing volume with live data upgrades in place with no manual SQL.
7. **Operable.** Documented deploy, upgrade, backup, restore and rollback; module log category; a smoke script.
8. **Guarded.** Module lint, unit tests and a build job run in CI on this repo (upstream workflows are all gated to
   `azerothcore/azerothcore-wotlk` and never run here).

## 2. Defects this push must close

Numbered for reference from the specs. D1–D5 came from the review; D6–D12 were found while writing these specs.

| # | Defect | Closed in |
|---|---|---|
| D1 | Two Purrli definitions: module `900001` (stock cat displays) vs generator `910001` (custom display `910001`, unrenderable on a stock client), same coordinates. | M0 |
| D2 | Quest `900002` / Warden `900000` live on map `9000`, which only exists in the WoWee client; quest uses Purrli as a 3× kill proxy and diverges from canon. | M0 (remove), M1 (replace) |
| D3 | Raw synchronous `CharacterDatabase.Query` with string formatting on login and kill paths; check-then-insert grant race. | M0 |
| D4 | Base is a flat upstream import with no upstream history. | M3 (documented procedure; graft is HUMAN) |
| D5 | Ad-hoc SQL in `data/sql/demozone/` and `dist/sql/` applied by hand. | M0 |
| D6 | **Privilege escalation.** `.morphdeck grant purrli [name]` is gated by `RBAC_PERM_COMMAND_SERVER_INFO` (725), which is linked to role 199 *Player Commands*. Any player can grant Purrli to themselves or to any other character by name. | M0 |
| D7 | Hunter/warlock pet kills never bond: only `OnPlayerCreatureKill` is hooked, not `OnPlayerCreatureKilledByPet`. Group members other than the killer get nothing. | M0 |
| D8 | `dist/sql/world/2026_07_11_00_morphdeck_purrli.sql` inserts `creature_template.scale`, a column dropped by `data/sql/updates/db_world/2026_03_22_03.sql`. It fails on the current schema. `demo/DEMO_SCRIPT.md` tells operators to run it. | M0 |
| D9 | Placeholder spell 6495 (Sentry Totem, a real shaman spell) is permanently taught to every bonded character. | M2 (M0 stops teaching it) |
| D10 | Character deletion leaves orphan rows in the three `character_morphdeck_*` tables. | M0 |
| D11 | No CI runs on this repo at all; the upstream linters do not scan `modules/`. `/modules/*` is gitignored, so new module files are silently untracked unless force-added. | M0 (lint, gitignore), M3 (CI) |
| D12 | Hardcoded DB password `password` in `demo/run-demo.sh`, `demo/DEMO_SCRIPT.md`, and as the compose default; DB port 3306 and SOAP 7878 published by default. | M3 |

## 3. Milestones

Order is fixed: M0 → M1 → M2. M3 depends only on M0 and may be done any time after it.
"Agent" = the implementing agent in this session. "HUMAN" = needs a person.

### M0 — Fix defects and harden the module (Agent)

Outcome: the existing Purrli feature is unchanged for players but is safe, non-blocking, single-sourced and tested.

Acceptance (each is checkable; method in `SPEC-M0` §9):

- [ ] M0-1 One Purrli: the generator, YAML and `dist/sql` emit/refer to entry `900001` with stock displays, or are
      removed from the server path; no file in the repo outside `docs/` history defines creature `910001`.
- [ ] M0-2 `data/sql/demozone/` is deleted; a module world SQL file removes creature template `900000`, spawn
      `9000010`, quest `900002` and creature/model `910001` if present. Re-running it is a no-op.
- [ ] M0-3 No `CharacterDatabase.Query(` call remains in `morphdeck_player.cpp` or any hook path; all module SQL
      lives in `morphdeck_db.cpp`; every formatted parameter is an integer type.
- [ ] M0-4 Grant is idempotent at the DB level (`INSERT IGNORE`), not check-then-insert.
- [ ] M0-5 `grant` requires GM (`RBAC_PERM_COMMAND_ADDITEM`), `reset` requires admin (`RBAC_PERM_COMMAND_RESET`),
      `status` stays player-level. A level-0 account gets "no such command/permission" for `grant` and `reset`.
- [ ] M0-6 Pet kills and tapped group members in range bond Purrli.
- [ ] M0-7 Deleting a character deletes its MorphDeck rows in the same transaction.
- [ ] M0-8 `.morphdeck reset [name]` exists and works online and offline.
- [ ] M0-9 Characters DB migration applies cleanly on (a) an empty DB and (b) a DB with existing v1 rows; existing
      cards/fragments survive.
- [ ] M0-10 All player-facing text comes from `module_string` with a compiled-in English fallback; a missing row
      never crashes.
- [ ] M0-11 `modules/mod-morphdeck/tools/lint.sh` passes; unit tests under `modules/mod-morphdeck/tests/` pass.
- [ ] M0-12 `.gitignore` un-ignores `modules/mod-morphdeck/`.
- [ ] M0-13 No existing, already-applied module SQL file is modified (see SPEC-00 §3.1 for why this is critical).

### M1 — First Thorn loop (Agent)

Outcome: Warden Bramblewick, Thornback, Bramble Plate, Leaf Charm and quest "First Thorn" exist in Northshire
(Alliance) and Valley of Trials (Horde), entirely data-driven.

Acceptance:

- [ ] M1-1 Warden Bramblewick (`900003`) offers and completes quest `900301`.
- [ ] M1-2 Thornback (`900002`) drops Bramble Plate (`900201`) at 100 % only while the quest is active.
- [ ] M1-3 Turn-in consumes the plate and rewards Leaf Charm (`900202`), an equippable trinket with real stats.
- [ ] M1-4 The Purrli kill does **not** count toward any quest objective.
- [ ] M1-5 A Horde character can do all of the above in Valley of Trials.
- [ ] M1-6 All referenced display IDs exist in `data/sql/base/db_world/creature_model_info.sql` /
      stock `item_template` rows (checked by `tools/check_ids.py`).
- [ ] M1-7 The world SQL is idempotent (apply twice → identical row counts) and passes module lint.

### M2 — Real Wind Curl, energy, and deck UI (Agent)

Outcome: Wind Curl is a usable item with an energy cost and regeneration; the deck is inspectable in-game without
commands; the placeholder spell is gone.

Acceptance:

- [ ] M2-1 Bonding Purrli gives item `900203` *Wind Curl*; using it applies the stock speed effect and spends
      35 energy; below 35 energy the use fails cleanly with a message and no cooldown.
- [ ] M2-2 Energy regenerates over time including while offline, never exceeds the max, and survives relog and
      server restart.
- [ ] M2-3 Spell 6495 is no longer taught; it is removed at login from non-shaman characters that own the Purrli
      card.
- [ ] M2-4 Warden gossip shows the 12-slot deck (owned vs unknown), fragments and energy, and re-issues a lost
      Wind Curl item.
- [ ] M2-5 `.morphdeck deck` prints the same listing; `.morphdeck status` shows live energy.
- [ ] M2-6 Unit tests cover energy math (regen, cap, clock going backwards, spend).

### M3 — Operations and CI (Agent, with HUMAN inputs)

Outcome: an operator can run this for real.

Acceptance:

- [ ] M3-1 `deploy/docker-compose.prod.yml` + `deploy/.env.example`: stack refuses to start without
      `DOCKER_DB_ROOT_PASSWORD`; DB and SOAP ports are not published.
- [ ] M3-2 `demo/run-demo.sh` and docs contain no literal password.
- [ ] M3-3 `deploy/backup.sh` / `deploy/restore.sh` produce and restore a compressed dump of `acore_characters`
      and `acore_auth` without putting the password on a host command line.
- [ ] M3-4 `docs/prod-readiness/RUNBOOK.md` documents first deploy, upgrade, rollback, backup/restore, log
      locations, GM account creation.
- [ ] M3-5 `deploy/smoke.sh` exits 0 against a healthy stack and non-zero when any content row is missing.
- [ ] M3-6 `.github/workflows/morphdeck.yml` runs lint + ID check on every PR and build + unit tests on module
      changes.
- [ ] M3-7 `UPSTREAM.md` records the upstream provenance and the update procedure.

### M4 — Launch gate (HUMAN)

Not implementable by an agent. Listed so nobody mistakes M0–M3 for "launched".

- [ ] H1 **Playtest with a real 3.3.5a client**, one Alliance and one Horde level-1 character, following
      `docs/prod-readiness/PLAYTEST.md` (written in M2). Specifically confirm: spawn positions are on the ground
      and not inside geometry; Warden/Thornback displays look right; the Wind Curl tooltip and failure message
      read correctly; the speed effect and the 30 s cooldown behave; item icons render. The applicable non-visual rows
      (all but D6, which needs pre-M2 characters) already passed over the real protocol with the WoWee headless
      driver (`PLAYTEST-WOWEE-2026-12-06.md`).
- [ ] H1b Rehearse the upgrade and the rollback end to end on a staging stack (RUNBOOK §3, §4). **Open.**
      Completed so far, 2026-12-24, release `7b10554`: a scripted run on the owner's Mac (Docker Desktop) took
      the procedure as written, with `deploy/clientprobe.py` from the kit, and every check of its script
      passed; a review confirmed these results. Staging was restored from a backup holding a known character;
      that character was listed after the upgrade and after the rollback, and a character created on the new
      release was gone after the rollback. Also shown, each with exit status and text: the probe refused while
      closed (`ConnectionRefusedError`, exit 1), the migration counts (1 file on upgrade, 0 on rollback), both
      smoke tests, the refusal of a daily backup with a sampled state unchanged, a login after each reopen,
      and the probe account and rollback tag blocks. Compared with baselines taken before the upgrade: the row
      count of `acore_world.updates` (plus one after the upgrade, back to the baseline after the rollback),
      the checksum of `creature_template` and the character list after the rollback. The absence of the new
      release's update row was compared with a literal 0, not with a baseline.
      The same review found four serious defects in the procedure, fixed in the text on 2026-12-25 and checked
      with stub commands only (bash and zsh):
      1. the reopen is gated: it runs only if the smoke test exited 0, the timestamp query returned one valid
         line and the line was appended to `REOPEN_TIMES`, also on a retry;
      2. "closed" is `FAILED: auth-connect: ConnectionRefusedError` with exit 1, together with `docker port`
         exiting 0 with no output (`world-connect` means the authserver answered: not closed);
      3. staging layers `deploy/docker-compose.staging.yml` in every command, so a staging stack, which may
         hold restored production accounts, publishes its ports on 127.0.0.1 only;
      4. after every restore, only the probe account of the `pre-upgrade` backup can still be valid;
         `PROBE_ACCOUNTS` is reconciled with the database and each restore is marked in `REOPEN_TIMES`.
      **Remaining:** one strict run of the revised procedure, scoped to these four fixes (RUNBOOK §11 lists
      what it must show). Not covered by the 2026-12-24 run: a Linux host, a check from another machine,
      online players, the recovery after a failed reopen, whole-database comparisons, the real game client
      (H1). Medium findings of the review are recorded as known limits and not fixed (owner's decision,
      RUNBOOK §11). Details, deviations and limits: RUNBOOK §11. Repeat whenever the deploy tooling changes.
- [ ] H2 Choose and set real secrets (`deploy/.env`), realm name and public address (`realmlist` row). Approach
      decided 2026-12-06 (RUNBOOK §11); open until set on the host.
- [ ] H3 Provide hosting, DNS, firewall (3724 and 8085 only), TLS-less protocol caveat acknowledged. Host decided
      2026-12-24: the owner's Mac (RUNBOOK §11). Open until the router forwards both ports and a client on the
      home network and a client outside it have both connected.
- [x] H4 Decide whether to graft upstream git history (SPEC-M3 §8). Requires history-changing git commands.
      Decided 2026-12-06: not now (RUNBOOK §11).
- [x] H5 Legal/ToS decision on running a 3.3.5a realm. Out of the agent's remit entirely. Decided by the owner
      2026-12-06: private, invite-only realm (RUNBOOK §11).
- [x] H6 Decide the disposition of the external WoWee client checkout (push or archive; not needed for this
      slice). Decided 2026-12-06: deferred, not a launch blocker (RUNBOOK §11).

## 4. Explicitly out of scope

| Item | Why |
|---|---|
| Custom client models, displays, DBC/MPQ patches | Breaks criterion 1 (stock client). The generated `.glb` assets stay as art reference only. |
| The WoWee client lane (`tools/wowee`, `scripts/morphdeck-wowee`, map 9000 demozone) | Separate client; nothing in it is reachable from a stock client. Left in the repo untouched except where it produced server SQL (D1, D2, D8). |
| The other 11 first-biome creatures (Faylix … Hummiby) and their abilities | Each needs a designed ability with a stock-spell mapping and a playtest. Shipping 11 untested abilities is the opposite of production ready. The deck UI lists all 12 slots with 11 shown as undiscovered, so the collection is legible and the registry is ready to extend. |
| Glimmerhare / Moon Hop, roster trophy shrine, Mote XP/level, companion follow | Outside the first loop. The unused `mote_level`, `mote_xp`, `active_form`, `deck_capacity` columns are left in place and untouched. |
| A custom Wind Curl *spell* in the spellbook | A new spell ID cannot be shown by a stock client. Wind Curl is delivered as an item whose use effect is a stock spell (SPEC-M2 §2). |
| A client addon for a card grid | Optional polish; gossip UI satisfies "inspect without DB access". |
| `morphdeck_creature_defs` world table | With one bondable creature a DB-driven registry is speculative. The registry is a `constexpr` table in C++ (SPEC-M0 §4.2); move it to the DB when a third creature lands. |
| Core changes under `src/` | The module must stay a module so upstream updates remain a tree replace. This is why module SQL does not use the core prepared-statement enums (SPEC-00 §4). |
| Custom RBAC permission IDs | Would need `acore_auth` rows shared across realms. Existing permissions with the right role linkage are reused. |
| Multi-realm, clustering, metrics stack, anti-cheat | Single small realm. |
| Grafting upstream history | Needs state-changing git; HUMAN (H4). |

## 5. Risks carried forward

| Risk | Mitigation |
|---|---|
| Stock spell IDs are client DBC data and cannot be verified from this repo (`spell_dbc.sql` only holds server-side spells). | Every such ID is cross-checked against a stock `item_template` row that uses it, flagged `VERIFY-CLIENT` in the specs, and confirmed in H1. Each is a single constant or SQL value to swap. |
| Spawn Z coordinates are derived from neighbouring stock spawns, not measured. | Random-movement creatures re-snap to ground; the stationary Warden is placed within a few yards of a stock NPC on flat ground. H1 confirms; SPEC-M1 §8 gives the fix procedure. |
| Editing an applied module SQL file makes the updater re-apply it (hash change) and can regress live data. | Hard rule SPEC-00 §3.1 + lint check that the four existing files are byte-identical to `HEAD`. |
| World thread vs map threads (`MapUpdate.Threads` > 1). | Per-player state lives on the `Player` object (`CustomData`), never in a shared container. |
