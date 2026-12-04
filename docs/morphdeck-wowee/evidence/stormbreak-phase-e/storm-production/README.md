# Stormbreak Phase E — C19: AC-11 storm production pass

**Date:** 2026-07-16 · **Branch:** `apomac/stormbreak-arena` (baseline `bd1dce4`, this slice's
commit on top) · **Client:** `../wowee-mac/WoWee` @ `8dd0dbe7` — **untouched this slice**
(server-authoritative work; the client HUD already keys on `FIGHT`/`SHRINK` `radius` fields,
which are frozen).

## What C19 proves (AC-11)

1. **Opening grace period** — documented production constant (`GraceMs = 30000`): no storm
   damage and no shrink from FIGHT until the first phase.
2. **Four documented shrink phases** — production timing/radius/damage constants replacing the
   placeholder single 15 s shrink 30→20 with flat 200 damage. Radii are designed around the
   C17/C18 landmark survey so every ring-landmark footprint stays **strictly** inside phase 1
   (the C18 hand-off defect: footprints at exactly r 20 registered outside under `dist² > r²`).
3. **Server-owned AI storm damage + `ESCAPE_STORM` priority** — rivals take real percent-of-max
   storm damage from the same `StormTick` authority that burns the player, and an outside rival
   abandons everything (casts, dodge, heal run, stuck recovery) to run back inside. The
   priority ranking is a pure, unit-pinned seam (`Storm::ChooseAiPriority`), like C18's
   disengage/stuck seams.
4. **Final sudden-break escalation** — after phase 4's hold the safe zone fails: everyone burns
   at 24 % of max health, +8 %/tick, capped at 100 %. Observed live to out-pace the rivals'
   ~⅓-max/2 s out-of-combat regen and kill all five, ending the match.
5. **No accelerated-test override** — the unit tests and the runtime read the same
   `stormbreak_storm.h` constants; there is deliberately no test-speed knob to drift from
   production defaults.

## The production timeline (single source of truth: `stormbreak_storm.h`)

| t from FIGHT | Event | Radius | Damage/2 s tick (of max health) |
|---|---|---|---|
| 0 | FIGHT — grace | 30 | none, anywhere |
| 30 s | phase 1 | 24 | 2 % outside |
| 75 s | phase 2 | 16 | 4 % outside |
| 115 s | phase 3 | 10 | 8 % outside |
| 150 s | phase 4 | 5 | 16 % outside |
| 180 s | SUDDEN BREAK | ring holds at 5 | 24 % **everyone**, +8 %/tick, cap 100 % |

## Code (this commit)

- `modules/mod-morphdeck/src/stormbreak/stormbreak_storm.h` — **new**, header-only, pure
  (pattern of `stormbreak_ability.h`): timeline, radii, damage table, escalation, landmark
  design radii, `OutsideSafety`, `StormBites`, `TickDamage`, `ChooseAiPriority`, `EscapeTarget`.
- `modules/mod-morphdeck/src/stormbreak/stormbreak_phase_a.cpp` — `BoundaryTick` →
  `StormTick` (player + all rivals, one authority); `ShrinkOnce` → `StormPhaseAdvance`
  (4 scheduled phases + break); RivalAI `escaping` state with point-3 escape runs ranked by
  the pure priority seam.
- `modules/mod-morphdeck/src/stormbreak/stormbreak_protocol.h` — additive v=1 records:
  `BREAK`, `AISTORM`, `AIESCAPE` (an old parser ignores unknown phases; `SHRINK`/`FIGHT` keep
  their frozen `radius` field and additively gain `phase_n`/`dmg_pct` and `grace_ms`).
- `modules/mod-morphdeck/tests/StormbreakStormTest.cpp` — **new**, U20–U24 (5 tests):
  timeline contract, landmark-footprints-inside-a-phase (the C18 hand-off pin), damage table +
  break escalation + lethality, exhaustive `ESCAPE_STORM` priority truth table, escape-target
  geometry (inset 0.45·r stays inside even across the next shrink).

## Commands

```bash
# deterministic gate (wow-game build dir; 64 pre-C19 + 5 new = 69)
./build/src/test/unit_tests --gtest_filter='Stormbreak*'      # 69/69 PASSED
python3 apps/codestyle/codestyle-cpp.py                       # clean

# worldserver rebuild + recreate (repo root)
docker compose build ac-worldserver && docker compose up -d --force-recreate ac-worldserver

# live full-timeline run (client repo build/bin; 220 s covers FIGHT → BREAK → resolution)
./world_entry_probe 127.0.0.1 3724 WOWEEPROBE STORM123 Morphhero --observe-ms 220000 \
  --chat-seq "2000=.revive;3200=.cheat god on;4200=.modify hp 8000;5500=.stormbreak enter"
```

## Artifacts

| File | What it shows |
|---|---|
| `phase5-c19-ctest.log` | `Stormbreak*` unit tests **69/69** incl. the five new `StormbreakStorm` tests (U20–U24) |
| `phase5-c19-worldserver-build.log` | Docker worldserver rebuild from the C19 tree, exit 0, container recreated |
| `phase5-c19-live-storm-run-a.log` | **The full production timeline, one live match** (see verification below) |
| `phase5-c19-live-storm-reconnect-resume.log` | Reconnect mid-match (`already inside`): the storm chain survives a relog — phase-4 `SHRINK` + `AISTORM` records keep flowing to the resumed session |

## Live timeline verification (`phase5-c19-live-storm-run-a.log`)

All offsets measured from `FIGHT` at `21:38:19.015`; every transition lands within 70 ms of
the documented schedule (2 s event-queue granularity):

| Documented | Observed | Record |
|---|---|---|
| 0 s | 21:38:19.015 | `FIGHT\|radius=30\|grace_ms=30000` |
| grace | 21:38:19 → 21:38:49 | **zero** `AISTORM`/burn records before the first SHRINK |
| 30 s | 21:38:49.030 (+30.015) | `SHRINK\|radius=24\|phase_n=1\|dmg_pct=2` |
| 75 s | 21:39:34.082 (+75.067) | `SHRINK\|radius=16\|phase_n=2\|dmg_pct=4` |
| 115 s | 21:40:14.031 (+115.016) | `SHRINK\|radius=10\|phase_n=3\|dmg_pct=8` |
| 150 s | 21:40:49.060 (+150.045) | `SHRINK\|radius=5\|phase_n=4\|dmg_pct=16` |
| 180 s | 21:41:19.025 (+180.010) | `BREAK\|dmg_pct=24\|step_pct=8` |

**AI storm damage** (percent-of-max on the rivals' placeholder 37,800 pool): phase 1 burns are
`dmg=756` (2 %), phase 2 `1512` (4 %), phase 3 `3024` (8 %), phase 4 `6048` (16 %) — exactly
the documented table, with live `hp=` after each server-dealt hit.

**`ESCAPE_STORM` observed at every phase radius** — 12 `AIESCAPE` records across the match:
slots 5+1 at radius 24 (again after drifting back out), slots 3+2 at 16, slots 5+1+4 at 10,
slots 3+2 at 5. The cycle is visible in-stream: a rival burns (`AISTORM`) → `AIESCAPE` → its
burns **stop** → a later shrink catches it outside again → it escapes again.

**Sudden break forces resolution** — the strongest single observation in the log: at break
time the rivals were out of combat (god-mode player generates no threat) and at full health,
regenerating ~12,600/2 s (the C18-measured ~⅓ max/2 s). The escalating burn
`9072 → 12096 → 15120 → 18144 → 21168 → 24192` (24/32/40/48/56/64 %) out-paced that regen —
every observed `hp=` equals `37800 − dmg`, i.e. each rival topped back to full between ticks
and the storm STILL killed all five on tick 6 (`hp=0` ×5 at 21:41:29) → `VICTORY\|radius=5`
→ automatic return to map 0. A flat 24 % tick (9,072 < 12,600 regen) would have stalemated
forever; the escalation is what ends the match, and the log shows it doing exactly that.

## Honest limitations

- **Player-side burn lines are absent from this probe log** — `world_entry_probe` does not
  decode `SMSG_AREA_TRIGGER_MESSAGE` (C18's `The storm burns!` evidence came from the real
  client's chat log). The player path is the same `StormTick` line that C18 proved live over
  15 ticks; what changed for the player (percent damage, `StormBites` gating) is unit-pinned
  (U22, `TickDamage`). Additionally the player sat at the arena centre in god mode for this
  capture, so no player burn occurred to observe.
- **Rival vitals are still the 37,800 placeholder scale** — percent-of-max was chosen exactly
  so the storm bites identically across both live health scales; AC-04/AC-10 vitals
  unification onto the shared 100-HP ruleset is the declared next slice.
- **`VICTORY` here is storm-driven, not combat-driven** — the rivals died to the break, not to
  the player; full match resolution (eliminations, autonomous termination) is the AC-04/AC-10
  slice.
- The boundary ring re-renders at each new radius live (server `RenderBoundary` per phase, as
  in C17), but no fresh framebuffer was captured this slice — headless probe only. The C17/C18
  captures show the ring at two radii; nothing in the render path changed.
- The reconnect log is a short observation window that happened to attach during an earlier
  match's phase 4; it proves the chain survives a relog but does not replay the whole timeline.
