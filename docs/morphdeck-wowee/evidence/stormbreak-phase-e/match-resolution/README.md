# Phase E — C20 match resolution (AC-04 placement/eliminations, AC-05 shared rival vitals)

C20 closes the match-resolution slice: a pure exactly-once placement/elimination model
(`stormbreak_resolution.h`), two additive wire records (`ELIM`, `RESULT`), rival-death
killer capture in `RivalAI::JustDied`, and the rival template retuned onto the shared
100-HP model. Every claim below is live-proven over a real socket against the Docker
worldserver built from this tree, or explicitly listed as a limitation.

## What is proven, and by which log

| Claim | Log | The decisive lines |
|---|---|---|
| **AC-05: rivals spawn on the shared 100-HP model** (not placeholder scale) | `phase5-c20-live-player-combat-victory-raw.log`, `phase5-c20-live-autonomous-combat-victory-raw.log` | Five `PURRLI FOUND … hp=100` CREATE-block reads (UNIT_FIELD_HEALTH off the wire), one per rival — against `Progression::BaseMaxHp = 100` |
| **AC-04: player-attributed, combat-driven eliminations and victory** | `phase5-c20-live-player-combat-victory-raw.log` | `ELIM\|slot=1..5\|placement=6..2\|by=0` (all five attributed to the player), `VICTORY`, `RESULT\|placement=1\|elims=5\|kills=0\|sg=0\|time_ms=9005` |
| **Autonomous no-input termination** (server alone settles a match) | `phase5-c20-live-noinput-autonomous-termination-raw.log` | Last client input is `.stormbreak enter` at 5.5 s; the match then self-resolves: five `ELIM … by=none` (PvE-pack combat), `VICTORY`, `RESULT … time_ms=26019` — zero combat/movement input |
| **Player combat-defeat placement and result** | `phase5-c20-live-player-combat-defeat-raw.log` | Rival slot 1 kills the player with its validated casts (`ROOT dmg=10` + `EMBER burst=18` vs 12 HP): `ELIM\|slot=0\|placement=6\|remaining=5\|by=none`, `DEFEAT`, `RESULT\|placement=6\|elims=0\|kills=0\|time_ms=4002` |
| **Storm/no-input control** (r118, preserved unaltered) | `phase5-c20-live-storm-noinput-control-raw.log` | Placeholder-scale (10,200 HP) rivals burned down by the storm alone over 190 s: `AISTORM` chain → five `ELIM … by=none` → `VICTORY` → `RESULT … time_ms=190153`. **This run is NOT combat-driven** — it is the honest storm-only control; C19 storm semantics (percent-of-max ticks) are unchanged in code and unit tests |
| Exactly-once placement countdown | every run above | placements strictly count down 6→2 (or player takes the count at death), `remaining` decrements once per contestant, crown assigns placement 1 once |
| Deterministic gate | `phase5-c20-ctest.log` | `Stormbreak*` **75/75** incl. the six new `StormbreakResolution` tests |
| Worldserver built from this tree | `phase5-c20-worldserver-build.log`, `phase5-c20-worldserver-rebuild2.log` | Docker image rebuilds, exit 0 |

## The defect r118 shipped and this run fixed: the ≤1 base-health fallback

r118's SQL comment derived "HealthModifier IS the health" from `basehp2 = 1` at class 1 /
level 5. That is wrong on this tree: `ObjectMgr::LoadCreatureClassLevelStats` treats
`BaseHealth <= 1` as *no data* and falls back to the highest lower-expansion value, so the
effective base is `basehp0 = 102`. Live proof: with `HealthModifier = 100` the rivals
spawned at **10,200 HP** (r118 control run and one C20 rerun), exactly 102 × 100. The fix
is `HealthModifier = 0.980392` → `ceil(102 × 0.980392) = 100`, live-proven by the five
`hp=100` CREATE reads.

**Recorded discrepancy (out of this slice's scope):** the same fallback applies to the C18
PvE-pack profiles — their true live pools are 102× the modifiers (Marauder `HM=38` →
3,876 HP, Warden `HM=110` → 11,220 HP), not the documented 38/110. Live consequence
observed in every C20 run: rivals cannot one-swing intercepting mobs, so the pack
mob-locks and eventually kills 100-HP rivals in ~20–30 s of real melee. C18's "38 HP /
110 HP live-verified" claim is therefore wrong and should be re-derived in a future
slice (retuning the pack changes match flow, AC-08/AC-09 balance).

## GM scaffolding used (all over the live socket; none touch the resolution code path)

- `.revive`, `.cheat god on`, `.modify hp N`, `.levelup` — the C16-documented probe
  survival scaffolding.
- `.go xyz` hops (probe `--gm-goto`): every near-teleport calls `Player::TeleportTo` →
  `CombatStop()` (Player.cpp:1482), so the stationary headless probe cannot sustain
  native melee cadence between hops. Player-attributed kills are therefore dealt with
  `.damage 200` on the probe's real `CMSG_SET_SELECTION` target — that resolves to
  `Unit::DealDamage(player, rival)`, the standard server damage path, so kill credit and
  the `JustDied` killer capture are byte-identical to any player blow. The committed
  capture contains only the five explicit 200-damage GM blows; it does not prove a
  separate native melee hit.
- The defeat run positions the player on a rival spawn (`.go xyz`) and lowers HP to 12
  (`.modify hp 12`); the kill itself is the rival's own validated ROOT+EMBER cast chain.

## Attribution semantics (live-verified both ways)

`RivalAI::JustDied` resolves the killer with the same `Attribution::ResolveOwnerSlot`
the PvE ledger uses: the player credits slot 0 (`by=0`, five times live), a PvE-pack /
environment kill credits nobody (`by=none`, ten+ times live), and a storm burn is dealt
bot-to-self so the resolution model refuses the self-credit (control run, five times).
Player deaths are unattributed by design — players have no `JustDied` seam here.

## Commands

```bash
# deterministic gate (wow-game repo root)
./build/src/test/unit_tests --gtest_filter='Stormbreak*'   # 75/75
python3 apps/codestyle/codestyle-cpp.py                     # clean
# (codestyle-sql.py still not runnable here — needs an unreachable `git fetch origin master`)

# DB retune + worldserver rebuild (autoupdater is disabled in this stack — apply manually)
docker exec -i ac-database mysql -uroot -p... acore_world \
  < data/sql/updates/pending_db_world/2026_07_14_00_stormbreak_phase_a.sql
docker compose build ac-worldserver && docker compose up -d --force-recreate ac-worldserver

# live runs (client repo build/bin; world_entry_probe extended this cycle — see below)
./world_entry_probe 127.0.0.1 3724 WOWEEPROBE STORM123 Morphhero --watch-entry 900100 \
  --kill --kill-count 5 --gm-goto --kill-timeout-ms 120000 --observe-ms 150000 \
  --chat-seq "2000=.revive;3000=.cheat god on;4200=.modify hp 8000;5500=.stormbreak enter"
./world_entry_probe ... --observe-ms 150000 \
  --chat-seq "2000=.revive;3000=.cheat god on;4200=.modify hp 8000;5500=.stormbreak enter"
./world_entry_probe ... --observe-ms 120000 \
  --chat-seq "2000=.revive;5500=.stormbreak enter;6800=.go xyz -280.773 -247.250 101.1;8200=.modify hp 12"
```

Probe extensions this cycle (client repo `tools/world_entry_probe/main.cpp`):
`--kill-count N` (retarget across kills, per-candidate health tracking, 12 s post-final
linger for resolution records), `--gm-goto` (`.go xyz` onto each selected target plus the
`MSG_MOVE_TELEPORT_ACK` handshake, and `.damage` at swing cadence), teleport-ack handling.

## Limitations (exact)

1. **Rival level-up growth is not live-proven.** The `+12/level` live-creature growth
   (`SetMaxHealth` to the model ceiling on a bot-owned KILL claim) never fired live:
   rivals cannot kill the (actually 3,876 HP) intercepting mobs inside a ~25 s match, so
   no bot KILL claim resolved this cycle. The seam is code-reviewed and the pure model
   (`Progression::LevelUp`, `CappedHeal`) is unit-pinned; the wiring stays unproven live.
2. **No production-scale storm timeline exists.** At real vitals the PvE pack settles the
   field in 22–34 s, inside the 30 s grace, so `AISTORM`/`BREAK` can no longer occur in a
   natural match. Storm code is untouched (percent-of-max is scale-free by design);
   coverage remains C19's live evidence plus the preserved r118 control run.
3. **`RESULT` `kills`/`sg` are 0 in every C20 run** — the player killed no PvE mobs and
   collected no Stormglass in these scenarios; those fields' non-zero paths were
   live-proven in C18 (KILL/CACHE/MOTE streams) and are unchanged.
4. **Player-attributed blows are GM-dealt** (`.damage` through `Unit::DealDamage`) for
   the cadence reason above; a rendering client with real movement would land native
   melee. The attribution machinery exercised is identical.
5. **`elims` in RESULT counts only the player's slot-0 credits** by design; rival-earned
   eliminations are tracked in the model but no rival survived to have them reported.
