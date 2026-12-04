# C24 — AC-14 runtime QA closure: manual lifecycle, server-log correlation, six-contestant performance

One coherent evidence slice (2026-07-17, 04:04–04:20 CEST) closing AC-14's three open boxes.
Everything below ran against the same worldserver image built from this tree (`phase6-c24-worldserver-build.log`,
exit 0; baked binary carries the C24 strings) with the real WoWee client (`wowee`, Vulkan, Apple M4 Pro)
over live sockets. No `--stormbreak-feed`, no `--parity-capture` anywhere in this slice.

## What C24 added (smallest additive, observation-only)

Server (`modules/mod-morphdeck/src/stormbreak/stormbreak_phase_a.cpp`):

- **`LogMatch` correlation seam** — one `LOG_INFO("morphdeck.stormbreak", "match=<hostGUID>:<generation> …")`
  line per lifecycle transition: `ENTER` (return snapshot), `FIGHT` (reward seed + all six participant
  GUIDs by slot/name), `ELIM` (victim slot + GUID + placement + killer), `RESULT` (outcome/placement/
  elims/kills/sg/time), `REPLAY` (old → new generation), `CLEANUP` (despawned-vs-tracked tally per
  summon class, `session_erased`, `restore`), `FORFEIT` (generation 0 = no live match). No gameplay
  read/write, no wire change — the `SBREC v=1` stream is byte-identical.
- **`AiPerfWindow` + `.stormbreak perf` (dev)** — `RivalAI::UpdateAI` wraps its unchanged body with two
  `steady_clock` reads; the command prints `ai_updates/ai_avg_us/ai_max_us` since last read (then resets)
  next to `sWorldUpdateTime` mean/last so one line correlates AI cost with world tick cost.

Client (WoWee repo, commit `9ffd254d`): **`--perf-hud`** capture flag — enables the existing F1 `PerformanceHUD` at world
entry (FPS/frame-time rendered into every screenshot) and logs its numbers every 10 s
(`Auto-capture perf: … fps_now/fps_avg/fps_min/fps_max/frame_ms`). Read-only getters added to
`PerformanceHUD`; honest scope note in-code: the app clamps a frame delta at 100 ms, so a worse hitch
reads as exactly 10 FPS.

Runtime scaffolding (not repo files): `Logger.morphdeck=4,Console Server` appended to the gitignored
`env/dist/etc/worldserver.conf` so the correlation lines surface at Info.

## The runs

| Run | Match gen | What it proved (all live-socket, real client unless noted) |
|---|---|---|
| A | 2 | Entry from the demo world; FIGHT + POPULATION; player fights un-godded (`4597/8000` mid-scrum in `a1`); MOTE heals on the player; warden telegraph; ELIM ×5 incl. the **player** (slot 0, placement 2) → **DEFEAT** → RESULT (`time_ms=15012`) → auto-return to Northshire (`a5`, `a9`); `.morphdeck grant purrli` answers "already owned" (demo world intact); `.server info` idle + post-match; 23 client FPS windows |
| B | 3→4 | Duplicate `.stormbreak enter` → "already inside"; `.stormbreak ability` during countdown → "fight has not started"; **`.stormbreak replay`** → fresh generation + fresh `reward_seed` (…299 → …300); **Gale Arc live** ("hit for 24! Rival knocked back"); mid-match `.stormbreak perf`; ELIM ×5 → **VICTORY** → RESULT `placement=1` (`time_ms=27038`), settled exactly once |
| C | 5 | Match held ~110 s via dev-heal scaffolding (`.stormbreak wound N 100` rotation): **SHRINK 1 (+30.0 s, r24) and SHRINK 2 (+75.0 s, r16)** on the production schedule from the real client (`c1`, `c3` — "The storm shrinks!" in-frame); rival max HP visibly grown (`wounded rival 2 to 124/124`, Brin 112/112 in-frame) — the C20 "+12/level rival growth never fired" residue is now live; failed cache reach → "no cache in reach" (honest rejection); in-match `.stormbreak perf` + `.server info`; `.stormbreak leave` return |
| D1/D2 | 6 | Hard client exit mid-match (socket drop) → relog 12 s later lands **back inside the running match**: the record stream resumes live (ELIMs, KILL owner=bot, WARDEN telegraph→pulse, AIDODGE, `.stormbreak status` mid-match) through VICTORY + RESULT — same-session reconnect continuity |
| E | 7 | Headless probe (C21 template): idle-target selection → GM kill blow → **player-attributed creature reward** `KILL\|kind=normal\|xp=10\|sg=4\|token=410` (no `owner=bot`) after "KILLING BLOW dealt by player session"; retaliation AGGRO stream alongside |
| F | 7 (resumed) | **Resumed E/probe's still-live gen 7 match** — no fresh FIGHT record in `chat-received-f.log`, and gen 7's CLEANUP tallies `caches=3/3` (two of five already opened, by F). **First live cache opens**: walk (auto-move) to the ring → `CACHE\|xp=15\|sg=20\|remaining=4\|token=422` which **levels the player live** (`LEVELUP\|level=2\|hp=112\|maxhp=112`); second open (token 419) after a `.go xyz` hop; closes C21's "cache path unit-proven only" gap (`f2`) |
| G | 8 | Player parked at the Drift cache (r27): at SHRINK 1 the storm bites — **five live "The storm burns!" player ticks** + **AISTORM rival burns at exactly 2 %** (`dmg=2\|hp=98` on the 100-HP model) — the C19 "player-side percent burn not re-observed" gap closed from the real client (`g2`: burn text, red RETURN state, boundary ring in-frame) |
| H1/H2 | 9 / 0 (forfeit) | H1 = gen 9: hard exit mid-match → logout `CLEANUP` (restore=0) in the server log → **worldserver restart** (two `ready` banners) → H2 relog: **`FORFEIT\|reason=reconnect`** logged as generation **0** (= no live match) + eject to Northshire homebind (`h2`: FORFEIT HUD state, record in chat, Purrli in-frame) → `.stormbreak status` "outside" — no residual state across restart |

### Erratum — generation mapping (supersedes the `cdc7a5d` commit message)

The `cdc7a5d` commit message (and the first committed version of this README/`STORMBREAK_PROGRESS.md`)
claimed "matches gen 2-10". That was wrong; the committed evidence itself refutes it:

- **Run F did not start a fresh match.** `chat-received-f.log` contains no `FIGHT`/`reward_seed`
  record — F reconnected into E/probe's **still-live gen 7** match (whose CLEANUP tallies
  `caches=3/3`, i.e. the two caches F opened).
- Therefore **G = gen 8** (`reward_seed=4294967304`) and **H1 = gen 9** (`reward_seed=4294967305`),
  per each run's chat log seed vs the correlation log's FIGHT lines (seed = `guidCounter<<32 ^ generation`).
- **H2 is not a match**: after the worldserver restart the relog logs `1:0 FORFEIT reason=reconnect`
  (generation **0** = no live match).
- **There is no gen 10** — no seed `4294967306` and no `:10` match key anywhere in the evidence.

Correct statement: **QA coverage is gens 2–9 (8 distinct QA matches)**; the correlation log spans
**gens 0–9** (gen 1 is a preliminary smoke match preceding run A, gen 0 the H2 forfeit sentinel).

Scaffolding used and why (all documented GM/dev commands over the same live socket, none touching the
record path): `.revive` (Morphhero persists at low HP), `.modify hp 8000` / `.cheat god on` (survive the
pack long enough to observe; run A deliberately ran without god and the player died — that IS the defeat
evidence), `.gm off` (C21 lesson: GM mode is creature-untargetable), `.stormbreak wound N 100` (existing
dev heal, repurposed to hold contestants alive into the storm phases — at C23 tuning an autonomous match
settles in 15–27 s, before the 30 s grace ends), `.go xyz` (deterministic cache approach after a
Rootsnare-slowed walk fell short).

## Server-log correlation (AC-14 box 2)

`phase6-c24-server-correlation.log` (52 lines, worldserver Console appender): for every match above,
`match=<GUID>:<generation>` chains ENTER → FIGHT → ELIM… → RESULT → CLEANUP. Cross-checks:

- **Identity**: the FIGHT log line's `reward_seed` equals the client-received `SBREC FIGHT` record's
  `reward_seed` in the same run's chat log (e.g. gen 2 ↔ `4294967298`; seed = `guidCounter<<32 ^ generation`).
- **Participants**: gen 2's FIGHT line names all six — player GUID (slot 0) + Brin/Cinder/Luma/Moss/Vale
  with entries 900100/900107–900110 and per-match creature GUIDs; the ELIM lines name the dying slot's GUID.
- **Cleanup outcome**: every CLEANUP line tallies despawned-vs-tracked per class (e.g. gen 2:
  `bots=5/5 wisps=3/3 pve=11/11 caches=5/5 motes=0/0 boundary=24`, `session_erased=1 restore=1`) —
  denominators are what was still tracked at teardown (dead pack mobs/claimed motes were consumed earlier).
- **Forfeit**: `1:0 FORFEIT reason=reconnect` (generation 0 = no live session) at the H2 relog.

## Six-contestant performance (AC-14 box 3)

| Dimension | Evidence | Numbers |
|---|---|---|
| World tick | `.server info` (existing instrumentation) idle vs in-match; `world_mean_ms/world_last_ms` on every `.stormbreak perf` line | Idle ~1–2 ms mean; **in-match (run C, six contestants + storm + heal spam): diff 4 ms, mean 1 ms, median 2 ms, p95/p99/max 7 ms** — no measurable match-driven tick degradation |
| AI decision cost | `.stormbreak perf` windows (C24 accumulator) | 27k–83k `RivalAI::UpdateAI` calls per window, **avg < 1 µs, max 32–85 µs** per update; `ai_updates=0` once no match runs (probe self-check) |
| Client FPS / frame time | `Auto-capture perf` 10 s series in every run log + FPS readout rendered in every frame | In-match window averages **~92–201 FPS** (median ≈ 187 in run C), instantaneous min ~42 FPS, frame time 1.3–21.1 ms (worst samples are run C's 20.3 ms and 21.1 ms); perf HUD in-frame (e.g. `a1` 3.46 ms, `c3` 10.23 ms) |
| Protocol payload | `WOWEE_CHAT_LOG` byte/record counts + `nettop` per-process totals (`phase6-c24-nettop-a.log`, `phase6-c24-db-nettop-c.log`) | Run A match window: **39 server records / 2,038 B of record text in 22 s (~93 B/s)**; whole 4.4-min session incl. auth/world/two matches: 243 KB in / 26 KB out (~0.9 KB/s inbound, whole-connection) |
| DB activity | `SHOW GLOBAL STATUS` sampler at 15 s (`phase6-c24-db-activity-a.log`, run-C combined log) | **~1.3–5 queries/s throughout — the in-match windows are indistinguishable from idle housekeeping**; the only spike (13.4/s) is the logout/login boundary (character save/load). Match state is memory-only, as designed |

## Defects/observations found by running (recorded, none blocks AC-14)

1. **Post-return position drift on rapid relog** (client-side, pre-existing): run B's victory auto-return
   (map 44 → map 0 far teleport) followed by client exit 15 s later saved Morphhero at the arena's X/Y
   *on map 0* (Alterac hills, z≈100 — safe, walkable); subsequent short sessions inherited it (see the
   gen 5–9 `ENTER return_pos` lines). The server-side snapshot/restore is correct every time (gens 1–3
   returns exact; run A's rendered Northshire return `a5`/`a9`); the drift is the scripted client's
   movement/worldport-ack staleness racing the exit, not Stormbreak state. H2's homebind eject
   incidentally repaired it. Belongs to AC-03's still-open "restores the player safely" box.
2. **Autonomous matches settle fast at C23 tuning** (15–27 s, inside the storm grace) — the pack shreds
   100-HP rivals. Product-loop consequence, not a defect per se: storm phases only matter when contestants
   survive; recorded for the Phase-F balance/design review.
3. `world_entry_probe` prints only `SBREC`/`Stormbreak:`-prefixed chat, so `.stormbreak perf` replies are
   invisible to it (the real client's chat log captures them) — cosmetic.

## Reproduce

```bash
# server (from this tree)
docker compose build ac-worldserver && docker compose up -d --force-recreate ac-worldserver
grep -q Logger.morphdeck env/dist/etc/worldserver.conf || \
  printf 'Logger.morphdeck=4,Console Server\n' >> env/dist/etc/worldserver.conf  # + restart

# run A (lifecycle spine; B/C/F/G vary --auto-chat-seq/--auto-shot as in the run table)
WOWEE_CHAT_LOG=1 WOWEE_CHAT_LOG_PATH=<evidence>/chat-a.log WOWEE_LOG_LEVEL=info \
./wowee --auto-login 127.0.0.1 3724 WOWEEPROBE STORM123 --auto-character Morphhero --perf-hud \
  --auto-chat-seq "1000=.server info;2500=.revive;3500=.modify hp 8000;4500=.gm off;6000=.stormbreak enter;…" \
  --auto-shot "…" --auto-exit-ms 260000

# correlation lines
docker logs ac-worldserver | grep "match="
```

## Artifacts

Chat-received logs `phase6-c24-live-chat-received-{a,b,c,d1,d2,f,g,h1,h2}.log` (server-stamped),
client run logs `phase6-c24-live-run-*-client.log` (FPS series, auto-capture schedule),
probe log `phase6-c24-probe-player-kill-e.log`, server log `phase6-c24-server-correlation.log`,
samplers `phase6-c24-db-activity-a.log` / `phase6-c24-nettop-a.log` / `phase6-c24-db-nettop-c.log`,
13 live framebuffers `phase6-c24-live-*.png`, gates `phase6-c24-ctest.log` (88/88 + codestyle +
diff-check), `phase6-c24-client-ctest.log` (32/32), `phase6-c24-verify-outputs.log` (exit 0),
`phase6-c24-worldserver-build.log` (exit 0).
