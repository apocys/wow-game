# C18 — Phase E quality remainder: five-rival casting, AI recover/stuck, AC-08 census+traversal, live outside-danger, AC-12 audio

Five deliverables in the brief's priority order, every one closed with live-socket runtime
evidence on the C17 arena (real terrain, navmesh, visible boundary). Two real defects were
found by running and fixed the same cycle (see "Defects found by running").

## 1. Five-rival casting in one live arena match — DONE, exceeded

**Root cause of the C17 limit (only rivals 2–3 cast):** the PvE pack carried level-80
placeholder stats (~8k HP per mob, detection_range 30). Faction 1968 makes the pack
proximity-aggro rival bots, the whole arena is within detection 30 of the r-18 ring, and a
level-80 rival needs ~30–60 s of swings per ~8k-HP mob — so all five rivals sat
permanently marauder-locked (zero `KILL|owner=bot` in every C17 window).

**Fix (match-flow tuning, and the AC-09 numbers the contract already demanded):** the pack
now carries the documented target profiles — Marauder (Gustling profile) **38 HP / ~8 dmg**,
Warden (Craggleam profile) **110 HP / ~15 dmg**, detection_range 10 — in
`2026_07_15_00_stormbreak_phase_c_pve.sql` (exact modifier arithmetic in the file header:
at class 1 / level 5 / exp 2, BaseHealth is 1, so HealthModifier IS the HP). An intercept
now ends in one swing and the rivals converge.

**Live result** (`phase5-c18-live-chat-received-a2.log`, real client, real socket, no feed):
**all five rival slots cast BOTH seeded abilities in one match** —
ROOT slots 1/2/3/4/5 (5/6/4/4/5 casts) and EMBER slots 1/2/3/4/5 (4/5/2/2/2), 39 casts
total — plus the first-ever live `KILL|owner=bot` stream (15 bot kills in run A, including
`kind=elite` by slots 1 and 4). Frames: `phase5-c18-live-fivecast-{a,b,c}.png`
(inspected: bot BURN/KILL records in-frame, warden/marauder nameplates at profile HP).

## 2. AC-10 AI sub-capabilities — mobility / disengage-to-heal / stuck recovery

New pure decision seams in `stormbreak_protocol.h` (unit-pinned U18/U19, 64/64):
`ShouldDisengage` (below 35% of real max health), `IsStuckChase` (<1 yd progress per 3 s
scan while the victim is beyond 5 yd), both scanned at a bounded 3 s cadence
(`AiRecoveryScanIntervalMs`) — never every tick. Runtime wiring in `RivalAI`:

- **Disengage/recover:** a rival below threshold leaves its fight and MovePoints to the
  nearest living Mending Mote; the existing `ConsumeMotes` path heals it
  (`MOTE|target=bot`), arrival resumes the chase. Runs in AND out of combat (RECOVER).
  Additive observation record `AIDISENGAGE|slot|hp|maxhp`.
- **Mobility:** the 10 s combat sidestep now emits `AIDODGE|slot` once per bot per match
  (bounded), and is suppressed while a disengage run is in flight.
- **Stuck recovery:** wedged chases re-issue `MoveChase` and record `AISTUCK|slot`.
- Dev trigger `.stormbreak wound <slot> <hpPct>` (RBAC dev, HandleGrant/HandleXp pattern)
  makes the disengage deterministically reproducible — no in-match source can move a
  37,800-HP rival below 35%.

**Live proof** (run A2, wound mid-scrum): `wound 2 20` → `AIDISENGAGE|slot=2|hp=7600`
→ `MOTE|target=bot|heal=40` → second disengage → ring drained 2→1→0. Frame
`phase5-c18-live-disengage.png` (inspected): AIDISENGAGE + MOTE records in-frame, the
wounded rival's nameplate at 20%. `AIDODGE` ×10 across run A's two matches (all 5 slots).
Headless confirmations: `phase5-c18-server-probe{,-recover,-disengage}.log`.

**Honest:** `AISTUCK` never fired at runtime — no wedged chase reproduced on the open
arena floor (the predicate is unit-pinned; the recovery path is a safety net). Two
scaffolding artifacts observed and documented: out-of-combat creature regen (~⅓ max/2 s)
erases a wound within one scan unless the rival is in combat, and rivals drop combat
~30–40 s into a match against a god-mode player (no threat generated) — both properties
of the GM harness, not of real contests.

## 3. AC-08 remainder — population census + traversal measurement + dead-ends

- **Census:** new additive `POPULATION` record at every match start, counted from the
  tracked summon GUID lists (a failed summon would be visible):
  `rivals=5|normals=12|elites=2|caches=5|motes=3|wisps=3` — observed in both live matches
  of every run and both probes. ≥12 normals / 2 elites / 5 caches instantiate: proven.
- **Traversal measurement** (run B, live): anchor fix `(-266.667, -266.667)` → 5.0 s
  autorun → `(-274.639, -257.186)` = **12.39 yd in 5.00 s = 2.48 yd/s** ground speed on
  the arena floor. In traversal terms: landmark ring r 20 ≈ 8 s from the anchor, storm
  radii 30→20, Drift cache r 27 ≈ 11 s.
- **Radii/dead-end sweep** (run B, one live session): `.go xyz` + `.gps` at all five
  landmarks and the anchor — every teleport landed on real ground with
  `Have height data (Map: 1 VMap: 1 MMap: 1)`: Zephyr (r20) Z≈99.7, Rootspire mound
  Z=104.94 (+5.2 bump confirmed), Dewfall bowl Z=96.68 (−2.5 confirmed), Ember Z≈99.98,
  Drift cache fix X:-240.988 Y:-258.323 (r=27.0 exactly as designed). No dead-end, no
  void, no unreachable landmark; rivals path the same floor (mmaps, item 1).

## 4. Live-socket outside-danger frame — DONE (the C17 gap)

Run B: after SHRINK the player crossed to the Outer Drift cache (r 27 > shrunk r 20;
position reached by `.go` — camera yaw is not scriptable, C17 note — then real autorun
movement outside). The server's `BoundaryTick` burned 15 times
(`The storm burns!` ×15, 200 env damage each, survived via `.modify hp 8000`).
`phase5-c18-live-outside-{a,b,c,walk}.png` — inspected: **red
`OUTSIDE THE STORM - RETURN!` on the native HUD, driven by live `SMSG` traffic**, burn
toasts, the vortex boundary ring visibly INWARD of the player, the `.gps` outside fix in
the same frame. All four C15 HUD storm states now have live-socket coverage
(holding/closing: C16–C17; outside-danger: C18; dormant: C16 control).

## 5. AC-12 audio / VFX / accessibility — reuse-first

- **Audio cues (new, client `8dd0dbe7`):** `StormbreakHUD::playCues` maps fed-line state
  transitions onto existing stock UI sounds — match-start, storm-closing alert,
  outside-danger alarm (repeats per burn tick), level-up, reward-pickup, mote heal,
  rank-up, victory/defeat/forfeit. No new assets, no new dependency. Live-proven:
  `phase5-c18-live-run-b-client.log` logs `StormbreakHUD cue: match-start` ×1,
  `outside-danger` ×15 (1:1 with the burn ticks), `storm-closing` ×2, `rank-up` ×2.
- **Attack/hit cues** already come from the client's existing combat-sound path
  (`combat_handler.cpp` → `CombatSoundManager::playWeaponSwing/playImpact/...`), driven
  by the real melee packets the arena generates.
- **Playable with audio disabled:** every cue is redundant with visible HUD text/colour
  (playCues never carries unique information); master volume/mute exists in settings.
- **Colour+text redundancy (verify, not rebuild):** re-inspected in `stormbreak_hud.cpp`
  — banner always paints a string with its colour, HP bar ramps green→orange→red AND
  shows `HP n/m`, tiles carry glyph + tint + numeric countdown; confirmed in this cycle's
  live frames.
- **Honest gaps:** no ambience track is mapped for map 44 (zone id 0 — `updateZoneAudio`
  has nothing to key on); ability casts have no spell VFX (module abilities are direct
  `DealDamage`, not spells — a visual kit needs either real spell casts or a client
  effect system). Both remain open under AC-12.

## Defects found by running (each fixed and re-verified this cycle)

1. **HUD painted the PvE pack count as "Rivals"** — the first live match with a flowing
   `KILL|owner=bot` stream showed `Rivals 13`. On the wire, `KILL.remaining` counts the
   pack (server `state.pveMobs.size()`) and `CACHE.remaining` the cache ring; the C15
   scripted feeds had misread the field as contestants-left, and no prior run could
   expose it (bots had never killed anything live). Fixed in the client: only KILL feeds
   the display, labelled wire-truthfully `Pack N`, CACHE can no longer clobber it;
   contract test updated (fails unpatched), ctest 32/32. `phase5-c18-live-outside-b.png`
   shows `Pack 11` live.
2. **Mote ring drained by scratched rivals** — with the pack actually fighting (item 1),
   any bot 1 HP below its 37,800 max claimed a 40-point mote heal; all three motes were
   gone in the opening seconds (probe: remaining 2→1→0 before anyone needed one), which
   silently defeated the disengage loop. Fixed: a rival only claims a mote when
   `ShouldDisengage` holds (the player's gate is unchanged — on the 100-HP match scale
   any wound counts).

## Commands (exact)

```bash
# deterministic gates (wow-game): unit 64/64, codestyle, diff --check   -> phase5-c18-ctest.log
./build/src/test/unit_tests --gtest_filter='Stormbreak*'
python3 apps/codestyle/codestyle-cpp.py
# worldserver rebuild + live DB re-apply (idempotent delete-before-insert)
docker compose build ac-worldserver && docker compose up -d --force-recreate ac-worldserver
docker exec -i ac-database mysql -uroot -ppassword acore_world \
  < data/sql/updates/pending_db_world/2026_07_15_00_stormbreak_phase_c_pve.sql

# headless probes (client repo build/bin)
./world_entry_probe 127.0.0.1 3724 WOWEEPROBE STORM123 Morphhero --observe-ms 135000 \
  --chat-seq "2000=.revive;3000=.cheat god on;4500=.stormbreak enter;95000=.stormbreak wound 1 20;125000=.stormbreak leave"

# live run A2 (five-rival + disengage)
WOWEE_CHAT_LOG=1 WOWEE_CHAT_LOG_PATH=<...>-a2.log ./wowee \
  --auto-login 127.0.0.1 3724 WOWEEPROBE STORM123 --auto-character Morphhero \
  --auto-chat-seq "500=.revive;1500=.cheat god on;2500=.modify hp 8000;4000=.stormbreak enter;45000=.stormbreak replay;62000=.stormbreak wound 2 20;90000=.stormbreak leave" \
  --auto-shot "66500=...-disengage.png;70000=...-disengage-b.png" --auto-exit-ms 95000

# live run B (outside-danger + traversal sweep + audio-cue log), WOWEE_LOG_LEVEL=info,
# .go/.gps sweep over all five landmarks + Drift cache + anchor, two autorun windows —
# full flag string in phase5-c18-live-run-b.log header / this cycle's shell history.
```

## Artifacts

| Artifact | Shows |
|---|---|
| `phase5-c18-live-chat-received{,-a2,-b}.log` | server-stamped live chat: five-slot ROOT+EMBER casts, POPULATION, KILL owner=bot, AIDODGE/AIDISENGAGE/MOTE, 15 burn ticks, .gps sweep |
| `phase5-c18-live-fivecast-{a,b,c}.png` | live frames: converged rivals, bot records in chat, profile-HP nameplates, HUD up |
| `phase5-c18-live-disengage{,-b}.png` | AIDISENGAGE + MOTE in-frame, wounded rival nameplate at 20% |
| `phase5-c18-live-outside-{a,b,c,walk}.png` | red outside-danger HUD from live traffic, boundary ring inward, `Pack 11`, .gps r=27 fix |
| `phase5-c18-live-pack-hud.png` | fixed `Pack N` label mid-match (post-fix client binary) |
| `phase5-c18-server-probe{,-recover,-disengage}.log` | headless confirmations incl. the mote-drain discovery and the fixed disengage cycle |
| `phase5-c18-live-run-{a,a2,b}.log`, `-run-{a,a2,b}-client.log` | client logs: auto-move START/STOP, screenshot writes, `StormbreakHUD cue:` lines (run B) |
| `phase5-c18-ctest.log` / `phase5-c18-client-ctest.log` | wow-game 64/64 + codestyle + diff-check clean; client ctest 32/32 |
| `phase5-c18-worldserver-build.log` | three `docker compose build ac-worldserver` passes, exit 0 |
| `phase5-c18-verify-outputs.log` | demo/Purrli artifact regression green (exit 0) |

## Honest limitations

- `AISTUCK` is unit-pinned and wired but was never observed firing live (no reproducible
  wedge on the open floor).
- Rivals drop combat against a god-mode player after ~30–40 s (no threat) and
  out-of-combat regen (~⅓ max / 2 s) undoes `.stormbreak wound` within a scan — both GM
  scaffolding artifacts; the disengage proof therefore wounds mid-scrum.
- The outside-danger position was reached by `.go` (camera yaw is not scriptable); real
  autorun movement outside the ring is additionally captured (`-outside-walk.png`).
- Landmarks at exactly r 20 sit ON the shrunk boundary and register as outside
  (`dist² > r²`), so the sweep kept burning at Zephyr/Rootspire — cosmetic here, but the
  final phase-radii pass (AC-11) should keep landmark footprints strictly inside a phase.
- Rival real HP (37,800) is still the level-80 placeholder scale, far from the AC-05
  shared model (100) — rival elimination/HP parity remains open (not in C18's scope).
- Map-44 ambience and ability spell-VFX remain open (see item 5).
- `codestyle-sql.py` still not runnable here (needs `git fetch origin master`; remote
  unreachable from this sandbox). The SQL delta keeps delete-before-insert, 4-space
  indent, InnoDB-only tables (no engine change), trailing newline.
- AC-06 persistence isolation for player creature-kills was not exercised (the player
  never attacked in these runs; the character's `285/400 XP` bar is identical across all
  C18 frames). Whether a player PvE kill would leak normal character XP remains untested,
  as before.
- The faction-1968 half of the PvE SQL predates C18 (Gate C7 work, previously
  uncommitted); C18 commits it together with the profile retune so the repository
  finally matches the live DB and the recorded evidence.

## SHAs

- wow-game: this commit on `apomac/stormbreak-arena` (parent `d15a48b`).
- WoWee client: `8dd0dbe78a30db180b80138c0871d1dbc1b876cf` (parent `b6dbfe50`, not pushed — no remote).
