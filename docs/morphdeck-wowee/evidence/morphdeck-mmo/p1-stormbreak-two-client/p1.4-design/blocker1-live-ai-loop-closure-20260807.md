# BLOCKER #1 (2B-2 acceptance) — live rival-AI closure

**Date:** 2026-08-07 · **Repo:** `/Users/apocys/.openclaw/workspace/tmp/wow-game`, branch `apomac/stormbreak-arena`
**Closes:** BLOCKER #1 of `sentinel-acceptance-verdict-2b2-20260806.md` (map-owned summons emptied
`GetSummonerGUID`; every rival AI seam went inert while unit tests stayed green; fixed at `657af4e`
via the `OwningHumanOf` directory seam).

## Why this file exists

Sentinel's verdict was explicit that the 41/41 `StormbreakRoster` pass is **not** proof that rivals
act in a live match: pure tests exercise the ownership *lookup*, not the `RivalAI` hook wiring in a
running `Creature`/`AI()` context. The requested acceptance artifact was:

> "at least one rival-initiated ability cast log line and one rival-attributed KILL/ELIM line"

Both are now present in committed live captures. They were produced incidentally by the P1.2
action-bar runs — which is worth stating plainly: these logs were recorded to prove a *different*
thing (physical key → authoritative ability), and the rival-AI lines are simply what a healthy
match emits alongside. That makes them unrehearsed with respect to this blocker.

## Evidence

Source logs, read from the committed blobs (not the working tree):

- `p1.2-actionbar/p1.2-physical-key2-emberbloom-20260807.log` (commit `7a6d5b2`)
- `p1.2-actionbar/p1.2-actionbar-negative-replay-outofmatch-20260807.log` (commit `4e07e3e`)

**1. Rival-initiated ability cast** — a rival casting Ember Bloom under its own AI:

```
SBREC|v=1|phase=EMBER|owner=bot|slot=1|rank=1|burst=18|targets=1|radius=30
```

The `owner=bot|slot=N` form is emitted only from the rival branch of `SendEmberRecord`; the player
form carries no `owner=` field. `targets=1` means the burst resolved against a real unit, so the AI
selected, closed on, and struck a target — not merely ticked.

**2. Rival-attributed KILL** — five per match, e.g.:

```
SBREC|v=1|phase=KILL|owner=bot|slot=4|kind=normal|level=1|xp=10|sg=4|remaining=11|token=44
SBREC|v=1|phase=KILL|owner=bot|slot=1|kind=normal|level=1|xp=10|sg=5|remaining=10|token=37
```

Distinct `slot=` values (1, 2, 3, 4) across both runs prove *multiple independent* rivals are
running their loop, not a single lucky creature.

**3. Corroborating AI-loop phases** observed live in the same matches:
`AGGRO`, `AIDISENGAGE`, `AIDODGE`, `AIESCAPE`, `AISTORM`, `ROOT`/`ROOTEND`, `BURN`, `MOTE`, `ELIM`,
`SHRINK`. The `AI*` family is emitted exclusively from rival AI decision points, so their presence
is direct evidence the hooks fire in a running map context.

## One requested signal is NOT here, by design

Sentinel's checklist also said "Warden pulse observed". **There is no Warden pulse to observe**, and
this is not a gap in the evidence — it is a misread of the design in the checklist. The arena-side
Warden is the P1.1 explicit-Leave gatekeeper, summoned at `stormbreak_phase_a.cpp:1312-1326` with the
comment: *"Faction 35/friendly with no AI hooks in scope here"*. It is a gossip surface, deliberately
inert so the leave option survives the whole match. Its liveness is proven structurally instead: it
is despawned through the same single despawn authority as every other session summon
(`stormbreak_phase_a.cpp:1441-1447`), and the P1.5 residue sweep showed zero leaked creatures.

Recording this rather than silently dropping the third item, or worse, manufacturing a "pulse".

## Status

BLOCKER #1's defect class — "unit tests green while the live AI loop is inert" — is **closed by live
evidence**. The exact symptom of the original regression (rivals inert, no rival casts, no
rival-attributed kills) would be impossible to reconcile with the lines above.
