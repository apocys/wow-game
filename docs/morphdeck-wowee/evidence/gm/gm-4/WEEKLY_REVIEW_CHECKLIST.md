# GM weekly human review — standing checklist (GM-4.4)

The AI GM stays live ONLY while these reviews happen. Miss a week → set
`var/gm/gm.enabled` to `0` until the review is done.

Cadence: weekly (any fixed day). Log each completed review at the bottom.

## Checklist

1. **Read the journal.** Every memo since the last review:
   `docs/morphdeck-wowee/evidence/gm/gm-3/journal/`. Flag any judgment whose
   cited evidence (event ids / nest counts) does not support the conclusion.
2. **Audit the actions.**
   `python3 scripts/gm/gm_actuate.py --audit 50` — verify:
   - every `executed` row belongs to a category listed in
     `var/gm/live_categories.json` at the time it ran;
   - every rejected row has a sane reason (allowlist / rate limit / gate);
   - no action touched anything outside the roster entry range.
3. **Check lifecycle transitions.** `var/gm/lifecycle.log` — every
   `DEATH` was preceded by a fading window ≥ 3 days with a LAST-WARNING
   announce; every `RESTORE`/`REVIVE` cites ≥ 3 absorbs since state_since.
4. **Revert anything unjust.**
   `python3 scripts/gm/gm_actuate.py --revert <audit_id> --live` for any
   spawn removal that shouldn't have happened; use
   `morphdeck nest set-state <nest> healthy` (SOAP/console) for wrong
   state flips. Note the correction in the review log.
5. **Rate-limit sanity.** Confirm daily action counts stayed ≤ 10 and spawn
   removals ≤ 2/day (audit query in step 2 shows timestamps).
6. **Player experience spot-check.** Whisper volume: ≤ 1 unsolicited
   whisper/day/player (GM-5 AC5). If the GM is chatty, trim rule C or the
   live categories.
7. **Advance or retreat the go-live gate.** Based on the week's record,
   edit `var/gm/live_categories.json`:
   - clean week → may add the NEXT category (order: `whisper`/`announce` →
     `nest_set_state` → `npc_delete`/`npc_add` → `grant_fragment`);
   - any unjust action → remove the offending category until root-caused.

## Review log

| Date | Reviewer | Journals read | Corrections | Gate change |
|---|---|---|---|---|
| 2026-08-05 | apocys | 2026-07-26 → 2026-08-05 (10) | none needed | enabled `whisper`, `announce` (first checkpoint) |
