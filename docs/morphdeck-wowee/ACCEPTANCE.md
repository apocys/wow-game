# MorphDeck WoWee Clean Asset/Data Factory — ACCEPTANCE

## Global Definition of Done
A phase is not complete until:
1. Its acceptance criteria in `PROGRESS.md` are checked.
2. Evidence artifacts are linked or embedded.
3. Critical decisions are logged in `DECISIONS.md`.
4. New risks are added to `RISK_REGISTER.md`.
5. Sentinel review is completed and either approves or sends back revisions.

## Evidence Standards
Allowed evidence:
- Exact command output.
- Generated file paths.
- Git diff/commit hash.
- Build logs.
- Test logs.
- Screenshots/previews.
- Source-audit excerpts with URLs/paths.

Not accepted:
- README claims alone.
- “Should work.”
- Unverified tool compatibility.
- Manual steps without documentation.

## Go/No-Go Labels
- `GO`: evidence supports continuing.
- `GO-WITH-RISKS`: continue only with named mitigations.
- `NO-GO`: stop route and choose fallback.

## Evidence Ledger Requirement
Each phase must maintain rows in `EVIDENCE_LEDGER.md` before any pass/fail claim is made. Required fields: phase, criterion ID, status (Pass/Fail/Blocked), UTC timestamp, command/action, exit code, artifact path, artifact SHA-256, environment, observed result, reviewer verdict.

## Handoff / Continuity Requirement
P0 and every phase promotion require a docs-only handoff/readback. A fresh agent or reviewer must be able to read only `docs/morphdeck-wowee/` and identify: current phase/status, next safe command, required evidence, open risks, blockers, and stop conditions. Mismatch blocks promotion.

## GO-WITH-RISKS Containment
Every `GO-WITH-RISKS` must list risk IDs, scope, owner, mitigation test, expiry/review phase, and explicit prohibited claims. Unresolved clean-data/legal risk prohibits `clean`, `open`, or distributable/product-safe claims.

## Asset / Data Quarantine
No asset, catalog, map, model, texture, icon, sound, or generated derivative may enter a distribution candidate unless its source URL/creator, license text/version, commercial/redistribution/derivative status, attribution/notice requirements, modification history, SHA-256, reviewer/date, and quarantine status are recorded. Unknown-rights files remain quarantined.
