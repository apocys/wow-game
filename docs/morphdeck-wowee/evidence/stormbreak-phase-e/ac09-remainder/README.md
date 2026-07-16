# Stormbreak Phase E — C21: AC-09 remainder (warden telegraph/pulse, player retaliation, seeded reward tables)

Closes the AC-09 remainder named by the C20 hand-off: the Craggleam (Storm Warden)
melee telegraph + 12-damage/6 s bounded pulse, player-side retaliation targeting,
and deterministic seeded reward tables — unit-pinned AND live-proven on a real
client socket, with the payouts recomputed offline from the wire records alone.

## What shipped

1. **`stormbreak_warden.h`** — pure, dependency-free warden cadence model
   (`Warden::Advance`): telegraph at t=4 s, pulse at t=6 s, exactly
   `PulseDamage = 12` (flat, never scaled) to every contestant within
   `PulseRange = 5` yd, at most one cue per tick (a stalled server can never
   burst pulses), cycle resets on evade/reset. Runtime: `MaybeWardenPulse` in
   `stormbreak_phase_a.cpp` — `WardenEntry` only, in-combat only; the windup is a
   client-visible `TextEmote` plus an additive `WARDEN|cue=telegraph|id` record,
   and the pulse emits `WARDEN|cue=pulse|id|dmg|hits[|player_hp]` (the
   `player_hp` field is present exactly when the player was struck).
2. **`stormbreak_reward.h`** — pure seeded reward tables (`RewardTable::Roll`):
   a payout is a total function of `(match reward_seed, reward token)` via a
   splitmix64 mix — no world RNG — so a re-delivered event can only ever re-roll
   the identical reward, and the six-slot ledger's exact-once claim keeps it
   paid once. XP is fixed per kind; Stormglass rolls a bounded band whose
   weighted mean is exactly the former documented constant (normal 10/5,
   elite 30/25, cache 15/20). The `FIGHT` record additively states
   `reward_seed`, and `KILL`/`CACHE` records additively state `token`, so every
   payout is recomputable offline from the wire stream alone.
3. **Player-side retaliation targeting** — `DamageTaken` on a victimless PvE
   mob strikes back at the attributed contestant (player or rival) via
   `AttackStart`; a mob already fighting keeps its threat-owned victim, and a
   non-contestant source (storm, environment) never triggers it. Every PvE-pack
   engagement now names its target contestant on the wire:
   `AGGRO|kind={normal,elite}|target=<slot>` (slot 0 = the player).
4. **Probe extensions** (client repo `tools/world_entry_probe/main.cpp`, same
   pattern as the C20 extensions): `--gm-damage N` (the C20-derived true pools —
   normal 3,876 / elite 11,220 — make the old fixed `.damage 200` too slow) and
   `--target-idle` (select only a candidate whose `UNIT_FIELD_TARGET` is empty,
   after a 1.5 s settle — the retaliation seam by design only fires for
   victimless mobs, so hunting an already-brawling mob can never observe it).

## Unit evidence

`phase5-c21-ctest.log` — 86/86, including:

- `StormbreakWarden` (5): pulse contract (12 dmg / 6000 ms / range includes the
  edge), telegraph-then-pulse cadence, stalled-tick boundedness, cycle reset.
- `StormbreakReward` (6): tables keep the documented means exactly; rolls are
  deterministic per (seed, token) and bounded to table entries; seeds spread and
  differentiate; **golden rolls pinned** (platform-independent mix); a rolled
  reward claims exactly once through the ledger (retry/concurrency idempotency).

## Live evidence (real client socket, worldserver rebuilt from this tree — `phase5-c21-worldserver-build.log`, container recreated before the captures)

### `phase5-c21-live-retaliation-player-raw.log` — player retaliation, normal mob

```
./world_entry_probe 127.0.0.1 3724 WOWEEPROBE STORM123 Morphhero --watch-entry 900103 \
  --kill --kill-count 1 --gm-goto --target-idle --gm-damage 1000 --kill-timeout-ms 60000 \
  --observe-ms 90000 \
  --chat-seq "2000=.revive;2600=.gm off;3200=.modify hp 8000;4500=.stormbreak enter;26000=.stormbreak leave;27000=.gm on"
```

- `TARGET SELECTED guid=0x…92 … (idle-verified)` → one GM damage →
  **`AGGRO|kind=normal|target=0`** — the victimless mob names the PLAYER (slot 0)
  as its engagement target — followed by **4 native melee attacks** — 3 landed
  swings `ATTACKERSTATEUPDATE attacker=0x…92 target=0x1 dmg=8` and 1 miss
  (`dmg=0`) — until its death.
- The death pays the seeded roll live: `KILL|kind=normal|xp=10|sg=4|remaining=13|token=146`.
- The eleven spawn-tick `AGGRO|kind=normal|target=1..5` records in the same
  stream show the same seam attributing rival-bot targets — "creatures can
  target any active contestant" both ways in one capture.

### `phase5-c21-live-warden-pulse-player-raw.log` — warden telegraph/pulse vs the player + elite kill

```
./world_entry_probe … --watch-entry 900104 --kill --kill-count 1 --gm-goto --target-idle \
  --gm-damage 2500 … --chat-seq "…;2600=.gm off;3200=.modify hp 30000;4500=.stormbreak enter;…"
```

- **`AGGRO|kind=elite|target=0`** — the idle warden retaliates against the player,
  then attacks with 4 native melee swings — 3 landed, 1 miss (`dmg=0`)
  (`attacker=0x…106 target=0x1`).
- Both wardens' cycles run interleaved, telegraph strictly before pulse:
  `WARDEN|cue=telegraph|id=261` / `id=262`, then
  `WARDEN|cue=pulse|id=261|dmg=12|hits=0` (its wisp brawl drifted out of the
  5 yd reach) and **`WARDEN|cue=pulse|id=262|dmg=12|hits=1|player_hp=26694`** —
  the retaliating warden's pulse strikes the player in melee, flat 12.
- The player's killing blow pays the seeded elite roll live:
  `KILL|kind=elite|xp=30|sg=20|remaining=13|token=262` (sg=20 is a rolled table
  value — the pre-C21 constant was 25) plus `LEVELUP|level=2|xp=30|…|sg=20`.

### `phase5-c21-live-retaliation-normal-raw.log` — first capture (kept for the negative result)

Same-day earlier capture (pre-dating the final comment-only rebuild): warden
telegraph→pulse cadence live (`id=45`, `dmg=12|hits=1` on rivals), seeded kills
`token=33`/`token=44`, and eleven bot-target AGGRO records — but **no
`target=0`**: every mob the probe damaged already had a threat-owned victim, and
the mob it hit soaked the damage without striking back. That negative run is
what motivated `--target-idle`.

### Offline determinism cross-check (no server, arithmetic only)

Recomputing `RewardTable::Roll` from each capture's `FIGHT.reward_seed` and
`KILL.token` alone reproduces every live payout exactly:

| capture | table | seed | token | recomputed | live |
|---|---|---|---|---|---|
| retaliation-normal | Normal | 4294967297 | 33 | 10 xp / 4 sg | 10/4 ✔ |
| retaliation-normal | Normal | 4294967297 | 44 | 10 xp / 4 sg | 10/4 ✔ |
| retaliation-player | Normal | 4294967299 | 146 | 10 xp / 4 sg | 10/4 ✔ |
| warden-pulse-player | Elite | 4294967301 | 262 | 30 xp / 20 sg | 30/20 ✔ |

## Root cause worth keeping: GM mode made the player untargetable

The first C21 retaliation attempts (and every earlier cycle's absence of
mob-vs-player combat) trace to one core guard:
`Unit::_IsValidAttackTarget` rejects any player with GM mode on
("can't attack unattackable units or GMs"), so `AttackStart(player)` fails, the
mob finds no valid victim, evades, and regenerates to full. All prior "player
took damage" evidence (storm ticks, rival casts, the C20 rival-cast defeat) went
through direct `Unit::DealDamage` seams, which skip that validation — consistent,
but native melee/aggro against the probe player was impossible until the runs
sent `.gm off`. The GM-on warden attempt also showed a second effect: a mob that
cannot engage its only attacker never enters combat, so its pulse cycle (in-combat
only, by design) never advances and out-of-combat regen out-heals the GM damage.

## Limitations (exact)

1. **The pulse's player hit is proven once, not as a delta series.** The
   retaliating warden died ~10 s after engagement (deliberately fast GM damage),
   so exactly one `player_hp`-bearing pulse landed. The flat-12 arithmetic is
   pinned by `StormbreakWarden.PulseContract`; live, `dmg=12` is server-stated on
   the record and the player was concurrently being hit by wisps, so an isolated
   before/after −12 on the player's HP was not captured.
2. **Cache seeded rolls are unit-proven, not re-captured live.** The cache path
   uses the identical `RewardTable::Roll` + ledger claim (same code path as the
   live-proven kills) and its C3 live open predates the seeded tables; no fresh
   live cache open was captured this cycle.
3. **Craggleam HP/damage retune still deferred** (C20 finding): the wardens live
   at 11,220 HP (classlevelstats `BaseHealth <= 1` fallback ×102), not the
   documented 110 — telegraph/pulse are independent of the pool and were proven
   against the live values. Same for the Gustling telegraph/leash polish (open).
4. **GM scaffolding in the captures**: `.go xyz` positioning + `.damage N` as the
   player's attributed damage (native melee cadence is impossible for a
   teleport-positioned headless probe — same honesty note as C20), `.modify hp`
   for survivability against the (pre-existing, classlevelstats-inflated) wisp
   damage. Retaliation, warden combat, pulses, kills, and payouts are all native
   server paths.
