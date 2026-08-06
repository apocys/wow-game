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

Three were already present in committed live captures; the fourth (Warden pulse) is captured in blocker1-warden-pulse-live-20260807.log after an initial wrong claim that it did not exist — see section 4. They were produced incidentally by the P1.2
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

## 4. Warden pulse — RETRACTED CLAIM, now proven live

> **This section previously asserted there was no Warden pulse to observe. That was wrong.**
> It is corrected here rather than quietly edited away, because the error is instructive.

The original claim conflated two different creatures that are both called "warden" in the source:

- `Gate::NpcEntry` — the P1.1 explicit-Leave gatekeeper (`stormbreak_phase_a.cpp:1312-1326`),
  summoned "Faction 35/friendly with **no AI hooks in scope here**", deliberately inert so the leave
  surface survives the match. **This is what I read.**
- `WardenEntry` (900104) — the C21/AC-09 elite PvE warden, a genuine AI seam with a telegraphed
  pulse cycle (`MaybeWardenPulse`, `stormbreak_phase_a.cpp:1841-1905`). **This is what Sentinel
  actually asked for.**

Captured live in `blocker1-warden-pulse-live-20260807.log`:

```
SBREC|v=1|phase=WARDEN|cue=telegraph|id=46
SBREC|v=1|phase=WARDEN|cue=pulse|id=46|dmg=12|hits=1
```

Both cues, same warden id, from the pure cadence model (`TelegraphLeadMs` 2000 ahead of a
`PulseIntervalMs` 6000 cycle) at the flat never-scaled `Warden::PulseDamage` = 12. `hits=1` is the
player taking it, so the strike resolved against a real contestant.

This is the **strongest** of the four signals for BLOCKER #1, not a footnote: `MaybeWardenPulse`
resolves its owner via `OwningHumanOf(me)` at line 1855 — precisely the seam the `8480a73`
map-owned-summons regression emptied and `657af4e` repaired. Under the regression this pair would
have been silent.

### The evidence was already in my own committed logs

The wrong claim is worse than a missed detail. At the moment `e82fde2` asserted the pulse did
not exist, `p1.2-actionbar/p1.2-physical-key2-emberbloom-20260807.log` — committed by me one
commit earlier at `7a6d5b2` — already contained:

```
phase=WARDEN|cue=telegraph|id=45
phase=WARDEN|cue=pulse|id=45|dmg=12|hits=1
```

I had grepped that file for `phase=EMBER` and `phase=KILL`, found what I was looking for, and
never looked at what else it held. The refuting evidence was one `grep` away in a file I wrote.
The failure was not missing data; it was reading only for confirmation of an expected answer.

**Reproduction note** (the cue is state-dependent and cost several failed attempts): the warden
pulses only while *in combat* (`MaybeWardenPulse` sits behind `UpdateVictim`) and only strikes within
`Warden::PulseRange` = 5 yards, while elites spawn at `PveEliteRadius` = 6 yards. Entering normally,
or teleporting beside an elite, yields nothing. The reliable trigger is the **reconnect** path: enter,
disconnect mid-match, log back in — the character is still on arena map 44 and lands in an
already-hot fight, so the warden is both in combat and in range.

## Status

All **four** signals on Sentinel's checklist are now live-proven (rival cast, rival-attributed KILL,
AI-phase family, Warden pulse). BLOCKER #1's defect class — "unit tests green while the live AI loop is inert" — is **closed by live
evidence**. The exact symptom of the original regression (rivals inert, no rival casts, no
rival-attributed kills) would be impossible to reconcile with the lines above.
