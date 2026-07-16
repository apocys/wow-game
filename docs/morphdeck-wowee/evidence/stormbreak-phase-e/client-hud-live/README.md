# Stormbreak Phase E — C16 live socket-driven HUD (the C15 gap, CLOSED)

Date: 2026-07-16 · Client branch: `master` (WoWee) · Client commit: `3703817d`

C15 rendered the native Stormbreak HUD but had to record one honest gap:

> **No live end-to-end arena match was driven from this client.** The render is fed by
> scripted records (`--stormbreak-feed`)… the client↔worldserver socket carrying them is
> not exercised here.

C16 closes exactly that. The HUD below is painted from `SBREC` records that arrived over a
real `SMSG_MESSAGECHAT` on a real world socket, in a real match, after a real login. No
`--stormbreak-feed`, no `--parity-capture`.

## Headline

| C15 said | C16 result |
|---|---|
| Records replayed from a file onto the feed queue | **Records arrive over the live world socket** |
| `--parity-capture` (offline, no auth/world server) | **Real auth handshake → realm → character → world** |
| "A real login + `.stormbreak enter` match remains unproven client-side" | **Proven** — two live matches, HUD tracked both |

## Render evidence (real framebuffers from live traffic)

| File | What it proves |
|---|---|
| `phase5-c16-live-storm-holding.png` | Live match, pre-shrink: HUD banner **`Storm holding`** |
| `phase5-c16-live-storm-closing.png` | Same live match after the server shrank the storm: **`Storm closing`** + the `The storm shrinks!` area-trigger, with `SBREC\|v=1\|phase=SHRINK\|radius=20` visible in chat |
| `phase5-c16-live-control-pre-enter.png` | **Control** — same live run, same session, *before* `.stormbreak enter`: zero HUD pixels |
| `phase5-c16-live-hidechat-closing.png` | **`--hide-chat`**: no chat window at all, HUD alone carries the live match state |
| `phase5-c16-live-hidechat-holding.png` | `--hide-chat`, pre-shrink counterpart |
| `phase5-c16-live-chat-received.log` | Every record the client received, with a `server`/`local` source column |
| `phase5-c16-live-run.log` / `…-hidechat.log` | Full client logs for both runs |
| `phase5-c16-ctest.log` | ctest **32/32** |

### The records are the server's, and the HUD followed them

`phase5-c16-live-chat-received.log` tags each line with its source. Every `SBREC` is
`server` — parsed out of an inbound `SMSG_MESSAGECHAT`, not injected locally. Correlating
that log against the capture log pins the HUD state to the server's own clock:

| Run | Server sent `FIGHT` | Shot: `Storm holding` | Server sent `SHRINK` | Shot: `Storm closing` |
|---|---|---|---|---|
| chat visible | 13:08:03.086 | **13:08:11.123** | 13:08:18.095 | **13:08:21.115** |
| `--hide-chat` | 13:10:04.654 | **13:10:12.674** | 13:10:19.666 | **13:10:22.674** |

Each "holding" shot lands inside the server's FIGHT→SHRINK window and each "closing" shot
after `SHRINK` — in both independent runs. `SHRINK` arrives 15.0 s after `FIGHT` both
times, matching `StartMatch`'s `AddEventAtOffset(…, 15s)`. The banner is not a client
guess; it tracks a record that demonstrably crossed the socket.

### AC-12/AC-14 with the chat window closed — now from live traffic

`phase5-c16-live-hidechat-closing.png` shows **no chat window**, the HUD alone carrying
the Gale Arc tile (equipped, rank pip), `HP 100/100`, `Lv 1  Stormglass 0`, and
`Storm closing`. C15 proved this with a scripted feed; the same proof now stands on live
server traffic, which is the stronger claim.

### The control is inside the live run

The control is not a separate offline run: it is the **same live session**, shot at
2001 ms — after world entry, before `.stormbreak enter` at 3004 ms. The HUD's screen
region is pure Elwynn terrain. The HUD appears only once the server puts the player in a
match, and it is gone again after `.stormbreak leave`.

> **A contaminated control, caught and fixed (recorded honestly).** The first control
> attempt showed the HUD up with **`FORFEIT`**. Not a bug — the *previous* capture run had
> exited mid-match, so on reconnect the server correctly forfeited the stale session and
> sent `SBREC|v=1|phase=FORFEIT|reason=reconnect`; the HUD faithfully showed it. The
> control was wrong, not the client. Every run now ends with `.stormbreak leave`, and the
> control was re-captured after a clean teardown. Filing the first image would have
> reported a real HUD as an absent one.

## What is built (client repo, tracked, commit `3703817d`)

One additive path — no change to the HUD, the parser, or the wire contract:

| Flag | Purpose |
|---|---|
| `--auto-login <host> <port> <account> <password>` | Real auth handshake |
| `--auto-character <name>` | Enter World with that character |
| `--auto-chat-seq "1500=.stormbreak enter;…"` | Timed SAY messages (probe's `--chat-seq` syntax) |
| `--auto-shot "57000=/path.png;…"` | Timed screenshots |
| `--auto-exit-ms <ms>` | Quit after N ms |

`--hide-chat` and `--clean-capture` are reused from the parity path.

**Only the keyboard and mouse are substituted.** Each step calls exactly what the UI
calls: `AuthHandler::connect`/`authenticate` for the handshake, `RealmScreen`'s own
single-realm auto-select for the realm (unmodified — it already auto-connects), and
`GameHandler::selectCharacter` for Enter World. The HUD, the parser, `ChatHandler`'s
`SMSG_MESSAGECHAT` fork onto `stormbreakFeed_` — all untouched and all real.

`AuthScreen` is deliberately **bypassed rather than driven**: its `attemptAuth()` persists
whatever it logs in with into `~/.wowee/login.cfg`, which would overwrite the user's own
saved profile with capture credentials. Everything below it is the identical path.

**No server/module change. `SBREC v=1` is untouched.**

### One real defect the live run forced out

The schedule first ran on summed `update()` frame deltas, copying the parity path. That is
wrong here: `deltaTime` is capped at 0.1 s, so on slow frames the clock drifts behind the
wall clock — and this schedule has to meet a *server* timeline that runs on real time. It
drifted **26 s behind across a map load**, and shots aimed at the fight landed after the
storm had already shrunk. Fixed to `steady_clock` measured from world entry; the shots
above then hit their marks within ~3 ms. Only a live server could surface this — the
offline harness has no external clock to disagree with.

## Reproduce

```bash
cd .../wowee-mac/WoWee/build && cmake --build . -j8    # gate the capture on the build
cd bin
WOWEE_LOG_LEVEL=info WOWEE_CHAT_LOG=1 WOWEE_CHAT_LOG_PATH=/tmp/chat.log ./wowee \
  --auto-login 127.0.0.1 3724 WOWEEPROBE STORM123 --auto-character Morphhero \
  --auto-chat-seq "800=.revive;1500=.cheat god on;2200=.gm fly on;3000=.stormbreak enter;45000=.stormbreak replay;68000=.stormbreak leave" \
  --auto-shot "57000=/tmp/holding.png;67000=/tmp/closing.png" \
  --auto-exit-ms 76000 --clean-capture     # add --hide-chat for the chat-closed proof
```

### Why the setup commands are needed (all sent over the same live socket)

* **`.revive`** — Morphhero is stored **level 1 with 1 HP**. Without it `ResultTick` sees a
  dead player and ends the match with `DEFEAT` within a second, every time. This cost
  several runs to find and is the single reason earlier probes never reached `SHRINK`.
* **`.cheat god on`** — five level-80 rivals hit for 300–600; a level-1 player dies long
  before the 15 s shrink.
* **`.gm fly on`** — **the real client falls where the probe does not.** The map-44
  feasibility arena is a void at `(0,0,20)` with no floor. The probe never simulates
  gravity, so it hovers and survives; the real client falls, and the under-map `KillPlayer`
  **bypasses god mode**. Flight is what keeps a *rendering* client alive there. This is
  the exact reason a chat-scraping probe could not have stood in for this capture.
* **`.stormbreak replay`** — the first `.stormbreak enter` teleports to map 44 and the
  client stalls tens of seconds loading it (26 s measured), swallowing the whole first
  FIGHT→SHRINK window. `replay` starts a fresh match with map 44 already resident, so the
  client is responsive (**210–222 fps** in both keeper runs) across the entire second
  match. Both matches' records appear in the chat log; the captures are of the second.

## Honest gaps

* **Still the map-44 void feasibility arena**, not the real Phase-E arena. The scene behind
  the HUD is empty brown void, and the setup above is GM scaffolding, not gameplay. What is
  proven is the *transport and the HUD* end-to-end, not arena content.
* **The player does not fight.** The capture drives entry and observes; no player ability
  is cast, so live player-cast tiles/cooldowns are still only shown under C15's feed. The
  HUD values seen live are `HP 100/100`, `Lv 1`, `Stormglass 0` — a fresh match's state.
  The richer numbers in the C15 renders (shield, level 3, rank pips) came from a scripted
  feed and are **not** re-proven live here.
* **No new automated test.** The driver is I/O orchestration against a live server; it is
  covered by the runs above, not by a unit test. ctest is **32/32**, unchanged from C15 —
  the HUD contract tests still pin the parser/state half.
* The `--auto-login` password is passed on the command line (visible in `ps`). Fine for a
  local throwaway probe account; it is not a credential store.

## Bonus, recorded but not over-claimed: five rivals cast live

`phase5-c16-live-chat-received.log` contains `owner=bot|slot=1` … `owner=bot|slot=5` —
`CastContext.botSlot` is the rival's ledger slot, so **all five rivals** cast Rootsnare and
Ember Bloom through the shared C13 seam in one live match.

C10/C11/C13 each recorded "only 1 of 5 rivals stays in ability range (map-44 void
rival-pathing limit)". The difference here is mundane: the player hovers stationary under
`.gm fly on` at the spawn point, so all five rivals stay in reach — it does **not** solve
rival pathing, and remaining Phase-E item 2 (five-rival casting *in a real arena with
mmaps*) stays open. But the claim "the shared seam scales past one rival" now has a live
observation behind it rather than an argument.
