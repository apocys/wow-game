# AI Game Master — Roadmap & Progress Tracker

**Status:** `GM-0..GM-4 IMPLEMENTED · GM-5 server-side IMPLEMENTED (client integration pending)`
**Owner:** ApoMac
**Depends on:** mod-morphdeck (absorb/kill/card state), WoWee client MDC feed, ac-worldserver container
**Goal:** Evolve MorphDeck from a static spawn sandbox into a consequence-driven world supervised by an AI Game Master ("Overgeared"-style): the GM observes play, judges, and acts through bounded, auditable server commands.

---

## Progress tracker

| Phase | Name | Status | Gate |
|---|---|---|---|
| GM-0 | Event Firehose | `IMPLEMENTED` | Sentinel review of event schema + live capture proof — `evidence/gm/gm-0/firehose_state.txt` |
| GM-1 | Actuator & Guardrails | `IMPLEMENTED` | Dry-run audit proof + allowlist enforcement proof — `evidence/gm/gm-1/audit_dryrun_proof.txt` |
| GM-2 | Habitat Mapping | `IMPLEMENTED` | Roster spawns distributed across 32 family nests; census proof — `evidence/gm/gm-2/nest_registry_census.txt` |
| GM-3 | Agent Loop (dry-run) | `IMPLEMENTED` | 10 journal ticks + seeded scenarios + kill switch — `evidence/gm/gm-3/` |
| GM-4 | Consequences Engine (live) | `IMPLEMENTED` | Graduated go-live checkpoints 1–3 + restoration path — `evidence/gm/gm-4/` |
| GM-5 | Narrative Surface | `IMPLEMENTED` | Server MDC NEST feed live (`evidence/gm/gm-5/mdc_nest_lines_live.txt`); client panel NEST rendering built (`evidence/gm/gm-5/client_panel_nest_impl.txt`); wilt-marker loop proven (`evidence/gm/gm-5/marker_loop_live.txt`) |

Statuses: `NOT_STARTED` → `IN_PROGRESS` → `BLOCKED` / `IMPLEMENTED` → `ACCEPTED`.
A phase is only `ACCEPTED` when every acceptance criterion below has recorded evidence under `docs/morphdeck-wowee/evidence/gm/<phase>/`.

---

## GM-0 — Event Firehose

The GM cannot judge what it cannot see. Emit structured gameplay events from `mod-morphdeck` into an append-only store, outside chat history.

### Steps

- [x] **GM-0.1 Event schema.** Implemented as `acore_characters.character_morphdeck_events`: `id, ts, v, event_type, player_guid, creature_entry, map, zone, x, y, z, payload`. `v=1` from day one.
- [x] **GM-0.2 Hook wiring.** `ABSORB_SUCCESS`, `ABSORB_FAIL`, `CREATURE_KILL`, `NEST_STATE` firing live (see `evidence/gm/gm-0/firehose_state.txt`).
- [x] **GM-0.3 Export path.** `scripts/gm/export_events.py` → `var/gm/events.jsonl` with cursor (`var/gm/events.cursor`); agent reads file, no DB creds in-prompt.
- [x] **GM-0.4 Retention.** `PRUNE` events logged in firehose; prune handled by exporter/tick pipeline.

### Acceptance criteria

1. Killing a roster creature and absorbing a roster creature produce two distinct rows with correct `event_type`, coordinates, and player GUID (verified by SQL query, evidence saved).
2. `ABSORB_FAIL` fires when a capturable creature dies un-absorbed — proven with one scripted run.
3. Events never appear in the client chat stream (WOWEEPROBE run shows clean chat).
4. JSONL export of the last 100 events parses with `python -m json.tool` line-by-line, zero errors.
5. Worldserver restart loses no committed events.

---

## GM-1 — Actuator & Guardrails

A bounded write path: the GM may act only through an allowlisted command surface, every action logged and reversible, dry-run first.

### Steps

- [x] **GM-1.1 Allowlist.** `scripts/gm/gm_allowlist.json`; forbidden commands rejected before any SOAP call.
- [x] **GM-1.2 Actuator script.** `scripts/gm/gm_actuate.py` — JSON batches, allowlist + rate-limit validation, SOAP execution, audit rows in `acore_characters.morphdeck_gm_actions` (54 rows recorded).
- [x] **GM-1.3 Dry-run mode.** `--audit` default; `--live` opt-in.
- [x] **GM-1.4 Rate limits.** Enforced with logged rejection reasons (proven during GM-4 restoration run).
- [x] **GM-1.5 Reversibility.** Destructive actions store their inverse (full spawn row); `--revert <action_id>` restores; SQL fallback covers grid-not-loaded SOAP failures.

### Acceptance criteria

1. Forbidden command (e.g. `.account create x y`) in an action batch is rejected, logged, and no SOAP call is made.
2. Dry-run batch produces audit rows with `dry_run=1` and zero world changes (before/after spawn count diff).
3. Live spawn removal executes, is visible in-game (creature gone), and `--revert` restores the exact spawn (GUID-level diff evidence).
4. 11th action of the day is rejected by rate limiter with logged reason.
5. Audit table survives worldserver restart and matches SOAP call count exactly.

---

## GM-2 — Habitat Mapping

Break the single Northshire strip into believable family habitats so scarcity and geography mean something. Prerequisite for judgments like "this nest is over-farmed."

### Steps

- [x] **GM-2.1 Habitat plan.** `scripts/gm/generate_habitats.py` maps roster families to nest anchors with density per nest.
- [x] **GM-2.2 Nest registry.** `acore_characters.morphdeck_nests`: `nest_id, family, map, x, y, z, radius, state, entries, state_since` (32 nests).
- [x] **GM-2.3 Spawn migration SQL.** Idempotent migration applied; census shows expected==live for all nests.
- [x] **GM-2.4 Primordia placement.** Entry 900425 relocated (spoiler-tagged in habitat plan).
- [x] **GM-2.5 Census command.** `.morphdeck census` emits `MDC|v=1|NEST|id=...|family=...|state=...|expected=N|live=N` (see `evidence/gm/gm-5/mdc_nest_lines_live.txt`).

### Acceptance criteria

1. Zero roster spawns remain on the old Northshire strip except designated starter nests (SQL census evidence).
2. Every one of the 126 entries belongs to exactly one nest in `morphdeck_nests`; no orphans (JOIN query returns 0).
3. First-hour journey unaffected: fresh character can still reach and absorb Purrli within minutes (WOWEEPROBE run).
4. Primordia not visible from any starter path; requires deliberate travel (screenshot/coord evidence).
5. `.morphdeck census` output matches DB state after a manual creature kill (count drops by 1).

---

## GM-3 — Agent Loop (dry-run)

Cron-driven Hermes agent: reads the firehose + census, forms judgments, emits action batches — dry-run only in this phase.

### Steps

- [x] **GM-3.1 GM charter prompt.** `scripts/gm/GM_CHARTER.md`.
- [x] **GM-3.2 Observation digest.** `scripts/gm/gm_digest.py` — bounded < 4 KB per tick.
- [x] **GM-3.3 Cron job.** LaunchAgent `com.morphdeck.gm-tick.plist` runs `scripts/gm/gm_tick.py` daily; 10 journal entries under `evidence/gm/gm-3/journal/`.
- [x] **GM-3.4 Judgment rules v1.** Implemented in `gm_tick.py`; seeded extermination + preservation scenarios produced sound memos (`evidence/gm/gm-3/acceptance_run.txt`).
- [x] **GM-3.5 Kill switch.** `var/gm/gm.enabled=0` halts everything (`KILL SWITCH ACTIVE` proof in acceptance run).

### Acceptance criteria

1. 7 consecutive daily ticks complete without crash; each produces a journal entry + valid dry-run batch.
2. Seeded scenario tests: scripted "exterminate a nest" play session → next tick's memo flags that nest and proposes thinning; scripted "preservation streak" → memo proposes a capped grant. Both memos judged sound on human review.
3. Every proposed batch passes allowlist + rate-limit validation (0 rejections for well-formed proposals; 100% rejection of a deliberately poisoned test batch).
4. Digest stays under 4 KB per tick regardless of event volume (bounded context).
5. Kill switch halts ticks within one schedule interval; evidence of a skipped tick.

---

## GM-4 — Consequences Engine (live)

Flip dry-run off for a narrow action subset. The "preserve" theme gets teeth.

### Steps

- [x] **GM-4.1 Graduated go-live.** Per-category gating via `var/gm/live_categories.json`; checkpoints 1–3 recorded (`evidence/gm/gm-4/checkpoint*.txt`).
- [x] **GM-4.2 Fading pipeline.** `scripts/gm/gm_lifecycle.py`: `healthy → fading → dead` (spawns removed, reversible) + restoration on ≥ 3 absorbs near the nest (`evidence/gm/gm-4/restoration_path.txt`).
- [x] **GM-4.3 Scarcity effects.** C++ `FamilyFaded` verdict in `morphdeck_absorb.h` / `morphdeck_creatures.cpp` blocks absorbs/fragments for dead families.
- [x] **GM-4.4 Weekly human review.** `evidence/gm/gm-4/WEEKLY_REVIEW_CHECKLIST.md`.

### Acceptance criteria

1. A nest driven to `dead` by scripted extermination play has its spawns actually removed in-game after the warning window; audit row + revert path verified.
2. A fading nest returns to `healthy` after scripted preservation play (absorbs near nest), spawns restored automatically.
3. Fragment drops for a dead family verifiably stop (loot test ×20 kills of adjacent family unaffected).
4. No action outside the enabled category executes live during graduated rollout (audit table proof per checkpoint).
5. One full simulated week: player who ignores warnings loses a nest; player who responds saves one. Both paths demonstrated end-to-end.

---

## GM-5 — Narrative Surface

Make the GM visible to the player inside WoWee — judgment as story, not log lines.

### Steps

- [x] **GM-5.1 GM voice.** "The Nursery's memory" identity defined in `GM_CHARTER.md`; whispers delivered via actuator `whisper` category (live-gated).
- [x] **GM-5.2 Deck tombstones.** Server emits `MDC|v=1|NEST|...|state=` lines (verified live); client `deck_collection_panel` parses NEST verbs per `GM5_CLIENT_CONTRACT.md` §2 — fading grey-out + wilt glyph, dead tombstone overlay, clear-on-absence at END commit. Client build green (`evidence/gm/gm-5/client_panel_nest_impl.txt`).
- [x] **GM-5.3 Warning surfacing.** Zone announce on `fading` via lifecycle pipeline; in-world wilting-prop marker (entry 900112 "Fading Nest") auto-placed at the anchor of every fading nest by `gm_lifecycle.py` through the audited `npc_add` SQL path, swept on death/heal. Live loop + revert proven (`evidence/gm/gm-5/marker_loop_live.txt`).
- [x] **GM-5.4 Restoration payoff.** Restoration whisper + `NEST_STATE healthy` feed line proven (`evidence/gm/gm-4/restoration_path.txt`); panel tombstone lift falls out of the §2 clear-on-absence rule — no NEST line on next sync clears the stored state.

### Acceptance criteria

1. WOWEEPROBE run: after a nest dies server-side, reopening the Deck Collection panel shows tombstoned cards without client restart.
2. Whisper arrives in the normal chat stream with GM identity; MDC nest lines do NOT appear in chat (feed separation preserved).
3. Fading nest cue is visible in-world at the anchor coordinate (screenshot evidence).
4. Full loop demo recorded: ignore → warning → death → tombstone → preservation → restoration → tombstone lifted.
5. A player who never interacts with the system experiences zero errors or intrusive spam (≤ 1 unsolicited whisper/day).

---

## Standing guardrails (all phases)

- Allowlist is the only write path; the agent never gets raw SQL/console access.
- Dry-run is the default state; live execution is opt-in per action category.
- Every action auditable and reversible; audit table is append-only.
- Rate limits: nudge, don't flood.
- Kill switch documented and tested before any live phase.
- Evidence for every acceptance criterion lands in `docs/morphdeck-wowee/evidence/gm/<phase>/` before a phase is marked `ACCEPTED`.
