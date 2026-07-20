# MorphDeck WoWee Clean Asset/Data Factory — Sentinel Reviews

## SR-2026-07-10-001 — P0/P1 adversarial gate review

- **Date/time UTC:** 2026-07-10 15:29
- **Reviewer:** WT/GPT-5.6 Sentinel
- **Scope:** Mission plan, P0/P1 gates, legality, catalog feasibility, completion evidence, and continuity under context loss/model downgrade.
- **Verdict:** **REVISE — P0 cannot be promoted and P1 cannot begin as a formal GO gate until the mandatory revisions below are recorded.**

This is not a rejection of the mission. The mission has the right high-level sequence (feasibility before custom build) and correctly refuses README-only evidence. The current wording, however, permits a model to claim feasibility after an ambiguous build or a merely generated file, without proving the clean-data boundary, catalog ingestion, reproducibility, or a recoverable handoff.

### Exact sections reviewed

1. `PROGRESS.md` — **Goal**, **Operating Rules 1–8**, **Current Status**, **P0 — Acceptance Criteria/Tasks**, and **P1 — Goal/Acceptance Criteria**.
2. `DECISIONS.md` — **D-2026-07-10-001**, **D-2026-07-10-002**, and **D-2026-07-10-003**, including each Battle test and Audit log.
3. `RISK_REGISTER.md` — **R1–R8**.
4. `ACCEPTANCE.md` — **Global Definition of Done**, **Evidence Standards**, and **Go/No-Go Labels**.

### Findings

| Finding | Attack / hidden failure mode | Required gate or change |
|---|---|---|
| P0 is a file-existence gate, not a continuity gate | A weak or downgraded model can see four markdown files and proceed while their phase-doc mapping, current commit, authoritative commands, repo state, and known blocker are contradictory or absent. `D-002` says every task update must land in `PROGRESS.md`, but there is no enforced handoff/readback artifact. | Add a P0 **continuity packet**: current commit SHA; `git status --short`; canonical repo root; phase-to-file map; exact next command; environment assumptions; blocker/owner; and a one-paragraph “do not infer” list. Require a fresh-agent readback against this packet before P0 promotion. |
| Mission state can be falsely represented as operational | `PROGRESS.md` says the mission house is blocked but P0 has a checked “Mission house created in SpawnKit, or blocker logged” criterion. That combines success and failure paths, allowing a green checkbox to mask a persistent control-plane outage. | Split it into (a) “SpawnKit state verified and evidence linked” and (b) “repo-only fallback activated, owner and retry trigger recorded.” Neither is a substitute for the other. Keep the mission API blocker visible in Current Status. |
| P1 does not define the test target or pin the source | “Repo cloned or source audited” and “build attempted” permit an unpinned branch, a stale fork, a partial clone, an incompatible host, or a failed build to be narrated as feasibility. | Record canonical remote URL, resolved commit SHA/tag, retrieval date, submodule/LFS state, host OS/toolchain versions, exact build/run commands, full exit codes, and log paths. A clone/source audit alone is **not** a P1 pass. |
| “AzerothCore connection path identified” is weaker than an end-to-end connection | A README, config field, or networking code reference can satisfy the words while authentication/protocol/version compatibility fails. The client could connect only to data copied from Blizzard assets. | Require a local connection attempt to a specifically identified AzerothCore revision/configuration, with server/client logs and observed result. Classify it independently: authenticated world entry, login-only, socket reachability, or not attempted. Only authenticated world entry supports a compatibility GO. |
| Clean-data viability is not an explicit P1 decision | R2 recognizes Blizzard-data dependency, but P1 does not demand provenance inspection of every runtime input. A route can be called “viable” even when the practical renderer requires proprietary client archives. | Require an input/provenance matrix for a minimal launch: each archive/model/texture/map/catalog/database input, source, license/rights basis, hash, whether it is required at runtime, and whether it is redistributable. Any unverified proprietary dependency forces **NO-GO for clean/open/product use**, while a separately labeled local research route may continue only if authorized. |
| Asset legality is scoped too late and too narrowly | R7’s future manifest is good but it omits derivative/branding/database rights, tool/plugin licenses, notices, source availability, and a quarantine rule. “Clean/original” is an intent, not evidence. | Add a release/use gate before P3: manifest must include source URL/creator, license text/version, commercial/redistribution/derivative status, attribution/notice requirements, modification history, SHA-256, reviewer/date, and quarantine status. Do not ingest files whose rights are unknown. No Blizzard names/logos/data or deceptively similar content in distributable artifacts without documented authorization. |
| Catalog proof is underspecified | `P5` accepts a generator that “emits WoWee-compatible catalog candidate.” A syntactically plausible YAML/JSON file may be unused, silently ignored, mapped to another ID, or load only because hidden legacy data fills the gap. | Tighten the P1 reconnaissance and P5 acceptance: identify parser/schema/source path; create one uniquely named minimal fixture; show validation or parser log; show it loaded in runtime/editor; prove a deliberate invalid-field mutation is rejected or reported; and show no fallback input supplied the result. |
| Build success is not functional feasibility | A successful executable may open a menu, crash later, use stubs, or not exercise the catalog/model path. | Require a minimal scenario with a deterministic expected observation and evidence: launch, load catalog fixture, render/inspect fixture or explicit documented limitation, and collect process/server logs. Separate build status from runtime status. |
| Acceptance is vulnerable to self-certification | `ACCEPTANCE.md` requires evidence but does not require a result-to-criterion map, negative evidence, evidence preservation, reviewer independence, or explicit failure labels. A screenshot or statement can be used to tick several incompatible items. | Add an evidence ledger per phase: criterion ID, command, UTC timestamp, exit code, artifact path, SHA-256, observed result, environment, reviewer verdict. Each criterion must be Pass / Fail / Blocked—not silently unchecked. Preserve logs outside ignored/temp paths. Sentinel must verify artifacts, not merely accept claims. |
| GO-WITH-RISKS has no containment rule | The label currently has no expiration, owner, due gate, or prohibited claims. It can become a permanent waiver. | Every GO-WITH-RISKS must list risk IDs, explicit scope, owner, mitigation test, expiry/review phase, and a statement of what may **not** be claimed or shipped. An unresolved clean-data/legal risk prohibits “clean,” “open,” or distributable claims. |
| Context-loss defense lacks a recovery test | The stated protection in Operating Rule 8/R6 is file-based truth, but no acceptance test proves a fresh/downgraded agent can resume without chat history. | Add a handoff drill to P0 and each phase promotion: a new agent receives only `docs/morphdeck-wowee/`; it identifies current phase/status, next safe command, required evidence, open risks, and stop conditions. Mismatch is a phase-blocking documentation defect. |
| Fallback decision is absent | D-003 names Godot/custom as a fallback but provides no trigger, owner, or preservation plan. This creates sunk-cost pressure around WoWee. | Define P1 NO-GO triggers and the fallback decision record: preserve source audit/logs; stop custom WoWee integration; select/research a clean-client alternative under a new timebox; do not relabel an unproven WoWee route as viable. |

### Revised P0 promotion criteria — **required**

P0 is **not promotable** until all of the following are present and evidence-linked:

1. Existing source-of-truth files and phase documents are present, internally cross-linked, and their phase numbering/names are unambiguous.
2. `PROGRESS.md` records canonical repository path, current branch, commit SHA, and `git status --short` captured at the review time.
3. The SpawnKit outage is split into explicit service-state evidence and explicit repo-only fallback activation, with owner plus retry trigger.
4. A continuity packet records exact next P1 command, source URL to audit, required environment capture, expected evidence locations, known blockers, and stop conditions.
5. The global evidence-ledger template and evidence retention location are created/documented before any P1 command is treated as proof.
6. A fresh-agent handoff/readback using only the docs succeeds and is appended as P0 evidence.
7. Sentinel verifies the above artifacts and records **P0: APPROVED**. Until then, status remains `P0 in_progress` and P1 may only perform non-promotional preparation.

### Revised P1 go/no-go criteria — **required**

P1 must issue exactly one of `GO`, `GO-WITH-RISKS`, or `NO-GO` for **each** of these claims independently: buildability, local AzerothCore connectivity, custom catalog ingestion, and clean-data/distribution viability. A broad single “WoWee viable” label is prohibited.

1. **Reproducible source/build evidence:** canonical remote, immutable commit/tag, submodules/LFS condition, host/toolchain inventory, exact commands, exit codes, complete logs, and artifact hashes.
2. **Runtime evidence:** exact runtime entrypoint/configuration plus a local launch attempt. Record the observed state—not an interpretation—including crash/no window/menu/login/world entry.
3. **AzerothCore evidence:** identify both client and server revisions/config; run a local connection attempt; retain client/server logs; classify outcome as authenticated world entry, login-only, socket-only, or failure.
4. **Catalog evidence:** identify schema/parser/path; use a unique minimal fixture; prove parse/load with logs or runtime/editor observation; test a deliberate invalid fixture to show validation/error behavior; prove no hidden fallback source provided the visible object.
5. **Clean-data provenance evidence:** produce the minimal-runtime input matrix described above. A proprietary/unverified required input is a hard block on clean/open/distributable viability, not merely a risk note.
6. **Legal boundary:** audit the WoWee project license and every P1 dependency/tool invoked; capture license/version/source. No assets/data are copied from Blizzard sources or other unlicensed sources into this repository or distribution candidate.
7. **Timebox and stop conditions:** record P1 budget before execution. Hard NO-GO triggers include unreproducible build, inability to identify a catalog load path after source audit, inability to make any documented local connection attempt, or mandatory runtime proprietary inputs for the clean-data claim. A failed component may still allow a narrowly scoped research continuation, but its failed claim remains NO-GO.
8. **Decision and audit:** append a decision record with claim-by-claim verdict, evidence-ledger links, risk IDs, mitigations, fallback action, and Sentinel verification. README statements never fulfill these criteria.

### Phase-specific review decisions

- **P0: REVISE.** Basic tracking is present, and the repository fallback is sensible, but the current criteria do not reliably preserve context or distinguish an outage from a completed operational integration.
- **P1: REVISE BEFORE GO.** The feasibility spike is correctly sequenced, but it presently allows feasibility conclusions without proving source reproducibility, operational connection, catalog consumption, or clean-data provenance.
- **P2–P7 note:** Their current one-line acceptance items are directionally useful but inherit the evidence-ledger, legal-quarantine, fresh-handoff, and claim-scope requirements above. In particular, P3 must not accept an unlicensed sample asset; P5 must require runtime consumption rather than candidate generation; P6 must prove idempotence against a disposable, pinned AzerothCore schema; P7 must distinguish “launch/prep blocked” from successful end-to-end proof.

### Sentinel completion rule

No checked criterion, phase promotion, or final claim is valid unless the evidence ledger contains a reproducible command/result or a preserved inspectable artifact for that exact criterion. If evidence is unavailable, transient, contradicted, or only asserted in a README/chat, label the criterion **Blocked/Fail** and do not infer a pass.

### Required next action

Update `PROGRESS.md`/`ACCEPTANCE.md` with the revised P0/P1 gates and evidence-ledger/handoff requirements, then return the concrete P0 evidence packet for Sentinel verification. Do not advance the phase status based on this review alone.

---

## SR-2026-07-10-001 — P0 verification follow-up

- **Date/time UTC:** 2026-07-10 15:34
- **Reviewer:** WT/GPT-5.6 Sentinel
- **Evidence inspected:** `PROGRESS.md`, `ACCEPTANCE.md`, `EVIDENCE_LEDGER.md`, `RISK_REGISTER.md`, phase documents, `evidence/P0/CONTINUITY_PACKET.md`, `evidence/P0/2026-07-10-p0-evidence.md`, and `evidence/P0/2026-07-10-handoff-readback.md`.
- **Verdict: P0: REVISE.**

### Exact remaining P0 items

1. **Make the phase-document map unambiguous and cross-linked.** `PROGRESS.md` defines P1 as “WoWee feasibility spike,” P2 as “Tooling audit,” etc., while the individual files are named `PHASE_1_ASSET_PIPELINE.md`, `PHASE_2_ANIMATION_PIPELINE.md`, `PHASE_3_CATALOG_BRIDGE.md`, `PHASE_4_ACORE_GENERATOR.md`, and `PHASE_5_E2E_LOCAL_TEST.md`. The phase documents merely say “See `PROGRESS.md`” and do not state their canonical phase mapping. Record the canonical mapping and link each phase document to its matching `PROGRESS.md` phase so no agent can mistake the shifted names for the authoritative P1–P7 sequence.
2. **Replace the stale/contradictory canonical-state capture with one reviewer-time snapshot.** `PROGRESS.md` calls `fd77b14…` the current committed HEAD “before this remediation commit”; P0 evidence records `43c8427…`; and the handoff explicitly notes that its documented SHA was stale after later commits. Capture a single current `HEAD` SHA and current `git status --short` at the verification time, directly in `PROGRESS.md`, and update the linked P0 evidence/continuity packet to the same snapshot. Do not label a pre-remediation SHA as current state.
3. **Record an exact P1 execution command in the continuity packet.** The packet names the WoWee URL and requirements, but its “Exact next safe action” is only the Sentinel/readback workflow. After P0 approval it must specify the exact first P1 source-audit/retrieval command (with the canonical URL) and the expected evidence-log path, rather than leaving the command to inference.

All other required P0 revisions were evidenced: the SpawnKit service-state evidence and repo-only fallback are separately recorded with an owner/retry trigger; the evidence-ledger template and retained `evidence/` locations exist; and the docs-only handoff/readback plus P0-E5 ledger row exist. P0 remains `in_progress`; P1 may not be promoted.

---

## SR-2026-07-10-001 — P0 approval verification retry

- **Date/time UTC:** 2026-07-10 15:37
- **Reviewer:** WT/GPT-5.6 Sentinel
- **Evidence inspected:** `PHASE_MAP.md`, `PROGRESS.md`, all legacy `PHASE_0_*` through `PHASE_5_*` support files, `evidence/P0/CONTINUITY_PACKET.md`, `evidence/P0/2026-07-10-reviewer-time-snapshot.md`, and `evidence/P0/2026-07-10-p0-evidence.md`.
- **Verdict: P0: REVISE.**

### Verification results

1. **PASS — unambiguous phase-document mapping.** `PHASE_MAP.md` explicitly maps canonical P0–P7 to the support files, labels the `PHASE_0_*` through `PHASE_5_*` names as legacy/non-canonical, and every support phase file now states its canonical `PROGRESS.md` P-phase and links back to the map.
2. **REVISE — one consistent reviewer-time canonical-state snapshot is still not present across the required P0 records.** `PROGRESS.md`, `evidence/P0/CONTINUITY_PACKET.md`, and `evidence/P0/2026-07-10-reviewer-time-snapshot.md` agree on HEAD `12ee77612be2db8ff6639c052ba52287fe390898` and a docs-scoped status snapshot. However, `evidence/P0/2026-07-10-p0-evidence.md` still records the incompatible earlier commit `43c8427d2c255d640185076bf3c34d8dc9206f79` and a different `git_status_short` output. Update that linked P0 evidence capture (or clearly supersede it from within that record) so the canonical reviewer-time HEAD and the same explicitly scoped `git status --short` output are identical in `PROGRESS.md`, the P0 evidence record, and the continuity packet. Do not retain the older snapshot as an apparently current canonical-state capture.
3. **PASS — exact first P1 retrieval/source-audit command and expected evidence path.** The continuity packet specifies the complete `git ls-remote https://github.com/Kelsidavis/WoWee.git HEAD refs/heads/* refs/tags/*` command, records output with `tee`, and gives the expected log path `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ls-remote.log`.

P0 remains `in_progress`; P1 may not be promoted until item 2 is corrected and reverified.

---

## SR-2026-07-10-002 — P0 final narrow approval verification

- **Date/time UTC:** 2026-07-10 15:38
- **Reviewer:** WT/GPT-5.6 Sentinel
- **Evidence inspected:** `evidence/P0/2026-07-10-p0-evidence.md`, `evidence/P0/2026-07-10-reviewer-time-snapshot.md`, `PROGRESS.md`, `EVIDENCE_LEDGER.md`, and `evidence/P0/CONTINUITY_PACKET.md`.
- **Verdict: P0: REVISE.**

### Exact remaining issue

`evidence/P0/2026-07-10-p0-evidence.md` is now explicitly and correctly scoped as historical service-state evidence, and all three required records identify `evidence/P0/2026-07-10-reviewer-time-snapshot.md` as the canonical reviewer-time snapshot. However, the canonical status evidence is internally contradictory: `2026-07-10-reviewer-time-snapshot.md` records the docs-scoped `status_short` as only `M docs/morphdeck-wowee/SENTINEL_REVIEWS.md`, while `PROGRESS.md` reproduces a different multi-file docs-scoped working-tree status and calls it intentionally consistent with that snapshot. Make the canonical status representation identical (or have `PROGRESS.md` defer without reproducing a conflicting status) before P0 approval.

---

## SR-2026-07-10-003 — P0 approval verification final retry

- **Date/time UTC:** 2026-07-10 15:40
- **Reviewer:** WT/GPT-5.6 Sentinel
- **Evidence inspected:** `PROGRESS.md`, `evidence/P0/CONTINUITY_PACKET.md`, `evidence/P0/2026-07-10-reviewer-time-snapshot.md`, and `evidence/P0/2026-07-10-p0-evidence.md`.
- **Verdict: P0: APPROVED.**

### Verification results

1. **PASS — `PROGRESS.md` identifies `evidence/P0/2026-07-10-reviewer-time-snapshot.md` as the canonical reviewer-time snapshot and expressly defers SHA/status contents to that file; it no longer duplicates a conflicting status block.**
2. **PASS — `evidence/P0/CONTINUITY_PACKET.md` points to the same canonical snapshot, states that `PROGRESS.md` intentionally does not duplicate SHA/status, and contains no contradictory SHA/status capture.**
3. **PASS — `evidence/P0/2026-07-10-p0-evidence.md` clearly labels itself historical SpawnKit service-state evidence only, explicitly excludes itself from current/canonical repo-state verification, and directs reviewers to the canonical reviewer-time snapshot.**

The narrow canonical-state contradiction identified in SR-2026-07-10-002 is resolved. P0 promotion is approved; P1 remains subject to its separately documented claim-level gates and evidence requirements.

## SR-2026-07-11-004 — P1 Sentinel Attempt Failure Log

- Date/time UTC: 2026-07-11 14:30
- Scope: P1 WoWee feasibility spike Sentinel review attempts.
- Status: REVIEW BLOCKED — subagent execution failed before producing output.
- Evidence:
  - First P1 Sentinel lane launched after commit `5624949`; failed before output.
  - Retry lane `agent:main:subagent:e6be90df-5303-46c6-9cb9-72d78b3f613a` failed before output.
- Decision:
  - Do not claim Sentinel approval.
  - Proceed with direct fallback review clearly marked as non-Sentinel, then rerun Sentinel when subagent/session execution is stable.
- Promotion impact:
  - P1 remains `in_progress`; Sentinel review remains `pending`.

## SR-2026-07-11-005 — P1 adversarial claim-level review

- **Date/time UTC:** 2026-07-11 19:56
- **Reviewer:** Sentinel-style adversarial review by current subagent, separated from evidence production after direct inspection of artifacts.
- **Scope:** P1 WoWee feasibility spike claim-level evidence: buildability, local AzerothCore connectivity, custom catalog ingestion, clean-data/distribution viability.
- **Evidence inspected:**
  - `evidence/P1/2026-07-11-wowee-editor-submodules-build-probe.log`
  - `evidence/P1/2026-07-11-wowee-editor-wcrt-cli-proof.log`
  - `evidence/P1/2026-07-11-azerothcore-connectivity-discriminating-check.log`
  - `evidence/P1/2026-07-11-p1-claim-level-verdicts.md`
  - Earlier P1 source, release, containment, CLI/data-path, and targeted-probe artifacts listed in `EVIDENCE_LEDGER.md`.
- **Verdict: P1: APPROVED AS A FEASIBILITY SPIKE, WITH CLAIM-LEVEL NO-GO BOUNDARIES.**

### Adversarial findings

1. **Buildability — GO-WITH-RISKS is supported, not full GO.**
   - Positive evidence: the source build reached `[100%] Built target wowee_editor` in the Ubuntu/submodule build log, and the resulting binary was executed for non-GUI WCRT CLI operations.
   - Attack resisted: the earlier failed path typo and SDL2/OpenSSL/submodule blockers are not hidden; they remain evidence that host-native/simple buildability is risky.

2. **Custom catalog ingestion — GO-WITH-RISKS is supported for WCRT CLI/parser roundtrip.**
   - Positive evidence: clean `purrli.wcrt.json` imported to `.wcrt`, validated `ok: true`, exported to roundtrip JSON, and a deliberately invalid fixture failed validation with exit `1` and field-level errors.
   - Attack resisted: this does **not** prove live renderer/world consumption. The claim is scoped to WCRT CLI/catalog ingestion only.

3. **Local AzerothCore connectivity — NO-GO is required.**
   - Positive source evidence exists for AuthHandler, SRP/auth, realm list, and WorldSocket surfaces.
   - Discriminating check found no local auth/world listeners on `3724`/`8085` and no obvious running AzerothCore/auth/world Docker container. No login/realm/world attempt was possible in the observed environment.
   - Attack resisted: code-path presence is not accepted as compatibility proof.

4. **Clean-data/distribution viability — NO-GO for full clean client distribution at P1 is required.**
   - Positive evidence exists only for clean/original catalog fixture tooling.
   - Runtime/data-path evidence still shows app runtime depends on a manifest/data tree, and P1 has not proven a fully clean/original minimal runtime render/world set.
   - Attack resisted: no proprietary data was ingested, but absence of proprietary data in the probe is not proof of a complete clean client distribution path.

### Promotion impact

P1 acceptance criteria are satisfied because the feasibility spike produced evidence-backed claim verdicts and preserved a review. The mission may advance only into work that respects these boundaries:

- Allowed: P2 tooling/no-reinvent audit for clean/original assets, Blender/glTF, catalog tooling, SQL/module generation, and fallback client options.
- Prohibited: claiming WoWee is a verified playable AzerothCore client; claiming full clean/open/product-safe WoWee client distribution; building implementation phases that depend on live WoWee↔AzerothCore compatibility without a later explicit compatibility proof.

## SR-2026-07-11-006 — P2 tooling audit adversarial review

- **Date/time UTC:** 2026-07-11 20:00
- **Reviewer:** Sentinel-style adversarial review by current subagent after metadata capture.
- **Scope:** P2 tooling/no-reinvent check: Blender, GLB/FBX cleanup, glTF validation/optimization, animation tooling, WoWee catalog tooling, AzerothCore SQL/module generation.
- **Evidence inspected:** `TOOLING_AUDIT.md#p2-completion-audit--2026-07-11`; `evidence/P2-2026-07-11-tooling-audit-metadata.log`.
- **Verdict: P2: APPROVED.**

### Adversarial findings

1. **Search-before-build satisfied.** Metadata was captured for the major existing solutions instead of jumping into custom converters/generators.
2. **No untrusted binary shortcut accepted.** The decisions prefer source-visible CLI/package paths and defer vendoring where license metadata is unclear (`NOASSERTION`).
3. **P1 boundaries preserved.** WoWee is scoped to clean catalog tooling only; P2 does not relabel WoWee as a verified playable AzerothCore client.
4. **Implementation path is concrete enough for P3.** Blender CLI, glTF-Transform, and glTF Validator form a deterministic first asset pipeline; local schema-aware SQL generation remains the AzerothCore route.
5. **Remaining risk is explicit.** Asset quarantine/license evidence remains a P3 gate; plugin/AI motion tooling is deferred rather than smuggled into core.

P3 may begin with a clean/original sample asset manifest and deterministic Blender/glTF proof. Do not use product assets or bundled third-party binaries without source/license verification.

## SR-2026-07-11-007 — P3 asset pipeline adversarial review

Verdict: **P3 APPROVED WITH BLENDER ENVIRONMENT BOUNDARY**.

Evidence: `docs/morphdeck-wowee/evidence/P3/sentinel-review.md`, `docs/morphdeck-wowee/evidence/P3/gltf-validation.json`, `dist/assets/purrli_clean_sample.glb`, `dist/previews/purrli_clean_sample.svg`.

The P3 implementation satisfies the manifest/sample/validation/preview/one-command build gates using clean original generated assets. It must not be misrepresented as successful host Blender execution; Blender is absent on this host and fallback generation is the verified path.

## SR-2026-07-11-008 — P4 animation pipeline adversarial review

Verdict: **P4 APPROVED**.

Evidence: `docs/morphdeck-wowee/evidence/P4/sentinel-review.md`, `dist/animations/purrli_clean_sample.actions.json`, `dist/previews/purrli_clean_sample_animation.svg`.

The phase satisfies action naming, humanoid path evaluation, creature/Purrli path evaluation, procedural placeholder implementation, and preview generation. Claims are bounded to deterministic placeholders, not production retargeting.

## SR-2026-07-11-009 — P5 WoWee catalog bridge adversarial review

Verdict: **P5 APPROVED WITH NO-PLAYABILITY BOUNDARY**.

Evidence: `content/creatures/purrli.yaml`, `scripts/morphdeck-wowee/generate_catalog.py`, `dist/wowee/catalogs/purrli.wcrt.json`, `docs/morphdeck-wowee/evidence/P5/launch-test-attempt.log`, `docs/morphdeck-wowee/evidence/P5/sentinel-review.md`.

The catalog bridge emits a clean WoWee-compatible candidate from the shared content source and documents layout/test attempt. It preserves the P1 boundary: no playability or live client ingestion claim.

## SR-2026-07-11-010 — P6 AzerothCore SQL generator adversarial review

Verdict: **P6 APPROVED**.

Evidence: `scripts/morphdeck-wowee/generate_sql.py`, `dist/sql/world/2026_07_11_00_morphdeck_purrli.sql`, `dist/sql/world/verify_morphdeck_purrli.sql`, `docs/morphdeck-wowee/evidence/P6/sql-static-verification.log`, `docs/morphdeck-wowee/evidence/P6/sentinel-review.md`.

The SQL generator uses the same content source as the catalog bridge, emits idempotent AzerothCore SQL, includes `creature.id` vs `id1/id2/id3` schema drift handling, and emits verification queries. It does not over-claim live DB import.

## SR-2026-07-11-011 — P7 final end-to-end adversarial review

Verdict: **P7 APPROVED WITH EXPLICIT RUNTIME BLOCKERS**.

Evidence: `scripts/morphdeck-wowee/e2e_local.sh`, `dist/reports/e2e_local_report.md`, `docs/morphdeck-wowee/evidence/P7/e2e-local.log`, `docs/morphdeck-wowee/evidence/P7/sentinel-review.md`.

The one-command artifact factory builds and verifies clean assets, catalog candidate, and SQL. Docker/Compose checks ran, but no AzerothCore DB/worldserver stack is active, so DB import/start and worldserver readiness are blocked. WoWee prep is verified as catalog output only; runtime/playability remains blocked by absence of trusted local WoWee runtime and P1 claim boundaries.

## SR-2026-07-20-012 — P1.4 shared-match design gate review

- **Date:** 2026-07-20
- **Reviewer:** adversarial Sentinel-style subagent (non-human), independent read-only review
- **Scope:** `p1.4-shared-match-design.md` against MORPHDECK_MMO_PROGRESS.md Phase 1 acceptance lines and committed foundations `ceda897`/`0794650` at HEAD `be94fb3`.
- **Verdict:** **PASS — implementation-ready design gate holds; 0 blockers.**

Evidence: `docs/morphdeck-wowee/evidence/morphdeck-mmo/p1-stormbreak-two-client/p1.4-design/sentinel-design-verdict-20260720.md` (verbatim verdict; session-record reconstruction, repository-verified).

One design-vs-implementation divergence (D-1: Replay retains MatchId while design §6.1/§9 require a fresh one) must be reconciled at the stage-2B replay-site migration. Non-blocking notes NB-1/NB-4 (doc-only), NB-5 (restored-participant invariant), NB-6 (Enroll return ignored), NB-7 (§9 reward-classification checklist gap); NB-2/NB-3 confirmed addressed in committed code. This entry closes CONTINUATION_HANDOFF.md Step 3.

## SR-2026-07-21-012 — P1.4 shared-match design gate review (parallel independent verdict)

- **Date:** self-dated 2026-07-21 (committed 2026-07-20, `c5a5ccf`)
- **Reviewer:** independent Sentinel adversarial review (parallel continuation session)
- **Scope:** `p1.4-shared-match-design.md` claim-level audit against the design's stated `db80090` anchor; acceptance-coverage mapping D1–D9/§9 against Phase 1 P1.4–P1.7.
- **Verdict:** **PASS with conditions** — no blockers; implementation (§8 stage 1) may begin.

Evidence: `docs/morphdeck-wowee/evidence/morphdeck-mmo/p1-stormbreak-two-client/p1.4-design/sentinel-design-verdict.md`.

Binding conditions: **F1** queue-fitness guard + gate-table tests before stage 3 goes live; **F2** friendly-faction human→human damage proof before the §9 live matrix; **F3** P1.5 evidence notes must document the restored-participant fan-out cutoff. Reconciliation: this review and SR-2026-07-20-012 were produced independently in parallel sessions and agree the design gate holds with zero blockers; both artifacts stand, and D-1 (fresh MatchId on replay) plus F1–F3 all bind before their respective later stages. The stage 2B-core slice does not reach any conditioned surface.

## SR-2026-07-20-013 — P1.4 stage 2B-core acceptance review (c67df0e..5398a95 + fix 0c35fd1)

- **Date:** 2026-07-20
- **Reviewer:** adversarial Sentinel-style subagent (non-human); session-record reconstruction, repository-verified
- **Scope:** stage 2B-core commit range `c67df0e..5398a95` (core slice `f72a4e3`) against design §5/§8 stage 2 and MORPHDECK_MMO_PROGRESS.md.
- **Verdict:** initial **FAIL** on blocker B-1, then **PASS — stage 2B-core ACCEPTED** after fix `0c35fd1`.

**B-1 (blocker, resolved):** `f72a4e3` deleted the `- [ ] **P1.5** …` acceptance line from
MORPHDECK_MMO_PROGRESS.md (the P1.4 status bullet replaced it). Fix `0c35fd1` restored the line
byte-identically in the correct position; net doc diff `c67df0e..0c35fd1` is exactly the one
intended P1.4 status line.

**Non-blocking notes (bind before P1.5 / at 2B-2):**

- **N-1:** `Cleanup` called `MatchDirectory.Close` before its `LogMatch`, so the CLEANUP line
  always fell back to the legacy guid:generation key — a `match=M<id>` grep missed the cleanup
  outcome (design §5 "every LogMatch line"; AC-14).
- **N-2:** the ROSTER wire record compacted slots consecutively; on a partial rival-summon
  failure the wire slots diverged from the ledger slots that ELIM/KILL and the server-log
  participants line use. `RosterRecord`'s API could not express gaps.
- **N-3:** ROSTER was emitted AFTER FIGHT; design §5 states it is emitted before FIGHT —
  an undocumented divergence (reorder or record as D-2).
- **N-4 (citation hygiene):** `f72a4e3`'s commit message cites "design NB-2" for the StartMatch
  hard-fail, but the committed design verdict's NB-2 (bots[5] bounding) is unrelated and already
  addressed. The real referent is the **stage-2A code review's** note (2), which had not been
  recorded in this file. For the record, that review (of `0794650`, 2026-07-20, session-record
  reconstruction) returned stage-1-spec PASS / stage-2-quality PASS, 0 blockers, with notes:
  (1) `Enroll` return ignored at both call sites — assert/log once the directory becomes
  authoritative; (2) StartMatch's `MatchOf(guid)` guard silently skipped rival enrolls when the
  human was absent — hard-fail in 2B; (3) `Directory::GuardHolds` id compare tautological
  (deliberate reuse, accepted); (4) `Renew` on an unknown match is a silent no-op — revisit when
  reads begin. This entry makes the citation resolvable from the repository.
- **N-5:** a refused human `Enroll` at `EnterStormbreak` leaked the freshly opened match (never
  closed — `Cleanup` closes the `MatchOf` match, i.e. the stale one) and `StartMatch` proceeded
  under the stale id instead of hard-failing. Desync-only path.

Verified at review time: focused `StormbreakRoster.*:StormbreakAbility.*` 46/46, full suite
11,500 enumerated / 6,014 passed / 0 failed, codestyle clean. No live/two-client claims made.

**Resolution:** N-4 is resolved by this entry itself. N-1, N-2, N-3 and N-5 are resolved by the
stage 2B-2 first slice commit (see the P1.4 status line of 2026-07-20 in
MORPHDECK_MMO_PROGRESS.md); stage-2A note (4) is enforced by the same slice (a renew that finds
no match now hard-fails at match start instead of silently proceeding).

## SR-2026-07-20-014 — P1.4 stage 2B-2 arrival/cleanup acceptance review (`afacf15`)

- **Date:** 2026-07-20
- **Reviewer:** independent native Sentinel adversarial review (read-only)
- **Scope:** arrival-aware match-owned countdown and teardown fixes `0c5c814..afacf15`.
- **Verdict:** initial **FAIL** on two lifecycle blockers, then **PASS — 0 blockers** after `afacf15`.

Resolved blockers: (1) countdown probes now derive from `TaskContext::GetRepeatCounter()`, giving an exact bounded sequence of probes 1–30 and aborting at 30; (2) stale generation callbacks return `ArrivalAction::Drop` and exit before `Sessions.erase` or `MatchDirectory.Close`, so they cannot destroy a replay-renewed successor match. `COUNTDOWN_DROP` and `COUNTDOWN_ABORT` provide distinct diagnostic records.

Verification: fresh `unit_tests` build PASS; focused countdown/stale tests 4/4; `StormbreakRoster.*` 31/31; full unit binary 11,517 enumerated / 6,031 passed / 0 failed; `worldserver` build PASS; `git diff --check` clean. Non-blocking: the scheduler counter contract is proven by source inspection plus pure boundary tests rather than a clock-driven scheduler integration test.
