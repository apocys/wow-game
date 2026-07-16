# Stormbreak Phase E — C15 native C++ client HUD (RENDERED)

Date: 2026-07-16 · Client branch: `master` (WoWee) · Client commit: `203c6297`

C15 closes the blocker C14 root-caused. The Stormbreak HUD is now a **native C++
panel in the WoWee client** and it **renders real pixels** — the deliverable C14
had to record as architecturally blocked.

Kira approved this direction explicitly ("C++ HUD natif client"), and it is
path (a) of the two the C14 `>>> NEXT` offered.

## Headline

| C14 said | C15 result |
|---|---|
| No Lua/XML UI renderer → HUD cannot draw pixels | **Solved** — HUD is a native panel beside `chat_panel`/`action_bar_panel` |
| "Headless host, no WindowServer, Vulkan can't open a surface" | **This was wrong** — see *The headless claim was incorrect* below |
| Render BLOCKED | **Real Vulkan framebuffer captured** (4 states) |

## Render evidence (real framebuffers, not mockups)

| File | What it proves |
|---|---|
| `phase5-c15-hud-match-render.png` | Full 1512×865 client frame, live match state. Zoom: `…-zoom.png` |
| `phase5-c15-hud-outside-storm-render.png` | Outside-danger state + a different loadout (Dew/Root). Zoom: `…-zoom.png` |
| `phase5-c15-hud-version-mismatch-render.png` | The mandated safe state. Zoom: `…-zoom.png` |
| `phase5-c15-hud-chat-closed-render.png` | **AC-12/AC-14 — the proof deferred since C12**: full match state with the **chat window closed** |
| `phase5-c15-hud-hidden-outside-stormbreak.png` | Hidden by default — identical run, no feed, **zero HUD pixels** |
| `phase5-c15-capture-run.log` | `Stormbreak feed: replayed 15 lines` + `Parity capture written` |

### AC-12/AC-14 — the chat window closed

`--hide-chat` (new flag; sets `GameScreen::showChatWindow` via the existing public
`configureParityCaptureHud`) closes the chat window for the capture.
`phase5-c15-hud-chat-closed-render.png` shows **no chat window at all**, with the
HUD alone carrying the full match state — cooldown tiles `5`/`7`, `HP 71/124 +20`,
`Lv 3  Stormglass 14  Rivals 3`, `Storm closing`. C12 routed the feedback off-chat
server-side and C14 authored the widget; **this is the first time it is shown
rendered with chat closed.** Both HUD acceptance boxes in the ledger are now ticked.

The HUD never reads the chat window: it drains its own `stormbreakFeed_` queue, so
its independence is architectural — this capture demonstrates it.

> **Process note (near-miss, recorded honestly).** The first `--hide-chat` attempt
> **failed to compile** (`showChatWindow` was private), but the capture command ran
> anyway against the **stale binary** and produced a PNG with chat plainly open.
> Filing that as the AC-12 proof would have been a fabricated result from code that
> never built. It was caught, fixed, and re-run behind a build gate that aborts on
> failure. In this harness "build fails, capture succeeds" is a standing trap —
> always gate the capture on the build.

### What the match render shows (all values traceable to the feed)

Driven by `phase5-c15-stormbreak-match.feed` — verbatim `SBREC|v=1|…` records in
the frozen server wire format:

* **Gale Arc tile** — teal (equipped), **2 of 3 rank pips** lit (`slot0=galearc:2`),
  clock-sweep + `5` countdown (the 5 s server mirror), armed by the `Gale Arc R2 - 24`
  area-trigger cue — the only channel a *player* Gale Arc cast is observable on.
* **Ember Bloom tile** — orange, **3 of 3 pips** (`slot1=ember:3`), sweep + `7`.
* **Dewguard / Rootsnare tiles** — dimmed and inert: correctly *not* equipped.
* **Stamina bar** — `HP 71/124` (from `MOTE|target=player|real_hp=71`) with the
  **blue `+20` Dewguard shield riding on top** of the HP fill, not inside it
  (`DEW|shield=30` → `ABSORB|shield_left=20`).
* **`Lv 3  Stormglass 14  Rivals 3`** — **this line is the C14 bot-KILL bug fix,
  visible in a framebuffer.** The feed's bot kill carries
  `owner=bot|sg=99|remaining=3`. The HUD keeps the player's Stormglass at **14**
  (the rival's 99 refused) *and* shows **Rivals 3** (the shared count accepted).
  One record proves both halves of the guard at once.
* **`Storm closing`** banner — set by `SHRINK`.

### Outside-the-storm danger state

`phase5-c15-stormbreak-outside.feed` drives a different loadout (`slot0=dew:1`,
`slot1=root:2` — note the tiles swap to the blue/green pair with 1 and 2 pips) and
fires the `The storm burns!` area-trigger cue. The banner turns red:
**`OUTSIDE THE STORM - RETURN!`**, overriding `Storm closing` for the 2.5 s
warning window, and the HP bar sits in its **orange** mid-range ramp at 44/112
(39%) — colour and text are redundant, never hue alone.

### Version-mismatch safe state (deliverable #2)

`phase5-c15-stormbreak-mismatch.feed` runs a normal v=1 match, then the server
"upgrades" mid-session and emits `SBREC|v=2|…|level=9|hp=500|sg=99`. The HUD
paints red **"Stormbreak HUD unavailable / server v2 / client v1"** and blanks the
body — the refused v=2 gameplay numbers are never shown, and neither are the stale
v=1 ones. It fails loud and legible, never silently.

### Reproducibility

Two independent capture runs of the same feed are **pixel-identical except a
region confined to the tile row** (bbox 57,20→121,41 of the HUD crop) — which is
correct rather than a flaw: the cooldown sweep and its countdown digits animate
against the wall clock, so they *must* differ between runs. Everything else — the
HP/shield bar, `Lv`/`Stormglass`/`Rivals`, and the banner — is byte-stable.

### A real defect this capture caught

The first outside-storm capture showed `Rivals 2` **clipped** at the panel edge:
the banner had `Rivals N` appended to it, and `OUTSIDE THE STORM - RETURN!` alone
already filled the panel width — so the count vanished exactly when the match was
most tense. The earlier match capture had hidden this by luck (`Storm closing` is
short). Fixed by moving the rival count onto the stats line and widening the panel
to fit its worst-case strings, with the tile row centred. Both states re-captured
above. Rendering this for real is what surfaced it; the unit tests could not.

## What is built

| Live path (client repo, tracked) | Purpose |
|---|---|
| `include/game/stormbreak_record.hpp` + `src/game/stormbreak_record.cpp` | Pure parse/state — **no ImGui, no GameHandler, no clock** (`now` passed in) |
| `include/ui/stormbreak_hud.hpp` + `src/ui/stormbreak_hud.cpp` | The native panel (render only) |
| `tests/test_stormbreak_hud.cpp` | Catch2 suite — **136 assertions / 20 cases** |

Mirrored here verbatim. **Unlike C14, these are genuinely tracked by the client
repo** — the C14 gitignore blocker was specific to `Data/*` (extracted assets);
`src/`, `include/` and `tests/` are all under version control (377 tracked files
in `src/` alone). So the live source is committed in WoWee at `203c6297`; these
copies exist only to keep the mission history self-contained.

### Design

The Lua's design split is preserved exactly, which is why the wire contract stays
regression-tested off the client:

* **Pure half** — `parseFields` / `applyRecord` / `applyInfo` / `cooldownLeft` /
  `shouldShow`. `now` is a parameter, so tests need no frame and no clock.
* **Render half** — `StormbreakHUD::render` follows the `CombatUI` /
  `ActionBarPanel` pattern exactly: `UIServices` injection via `setServices`,
  value member of `GameScreen`, callee-side early-out, `ImDrawList` drawing, and
  the **action bar's own 32-segment `AddConvexPolyFilled` clock-sweep idiom** for
  cooldowns rather than a new invention.

The panel is a **pure observer**: it decides nothing and sends no packets.

### Intake — how records reach the panel without the chat window

`ChatHandler` forks record/cue lines onto a bounded (256) `stormbreakFeed_` deque
on `GameHandler`, mirroring the existing `areaTriggerMsgs_` pattern, from **two**
sites:

* `handleMessageChat` (`src/game/chat_handler.cpp`) — catches `SMSG_MESSAGECHAT`,
  which is how `SBREC` records arrive.
* `addLocalChatMessage` — `SMSG_AREA_TRIGGER_MESSAGE` and `SMSG_NOTIFICATION`
  both funnel through here, so this catches the cues (countdown, `FIGHT!`,
  Gale Arc, storm-burn).

The filter is `stormbreak::isFeedLine`, which defers to `applyInfo` on a scratch
state so the recognised-cue set can never drift from what the HUD consumes. The
line still flows on into chat history unchanged — nothing is stolen. The queue is
bounded so a feed nobody drains (player not in Stormbreak) cannot grow unbounded.

**No new protocol. The SBREC v=1 wire contract is untouched and no server/module
code was changed.**

## Tests — and proof they are not vacuous

`phase5-c15-ctest.log`: **`test_stormbreak_hud` 136 assertions / 20 cases pass;
full suite ctest 32/32.** The 71 Lua assertions' semantics are all carried over
(field parsing incl. prefix-tolerance and flag tokens, FIGHT/HELLO/LOADOUT
lifecycle + deterministic re-loadout, LEVELUP/KILL/CACHE/MOTE progression,
EMBER/DEW/ROOT/DEWEND/ABSORB cooldowns + shield, cooldown math, SHRINK/VICTORY/
DEFEAT/FORFEIT, version-mismatch safety, UI_INFO cues), plus new C++-side cases:
`isFeedLine` filtering, `shouldShow` visibility, FIGHT-resets-stale-state,
bot-`MOTE`/`DEWEND` non-mutation, and the family table ↔ server cooldown mirror.

**Mutation-tested** — an assertion that cannot fail proves nothing, so both
safety-critical guards were verified to actually be pinned:

| Mutation | Result |
|---|---|
| Drop the `!fromBot` guard on the `KILL`/`CACHE` `sg` update (the exact C14 bug) | **FAILS** at `test_stormbreak_hud.cpp:178` — 1 case, 1 assertion |
| Drop the version gate's early `return` (mismatched record applies gameplay) | **FAILS** — 2 cases, 6 assertions (`:243-246`, `:260`, `:262`) |

Both restored → 136/136 green.

## The headless claim was incorrect (correcting the C14 record)

C14 recorded blocker (1) as *"headless host — `DISPLAY` empty and no macOS
WindowServer session is reachable"*. **That diagnosis was wrong**, and it is worth
recording why so the mistake is not repeated:

* `DISPLAY` is an **X11** variable. macOS renders through Cocoa/Quartz and never
  sets it. An empty `DISPLAY` on macOS is normal and proves nothing.
* This host has a live GUI session: `launchctl print gui/501` → `type = login`,
  and the console user is `apocys`.
* An SDL2 probe initialises the **`cocoa`** video driver successfully.
* Decisively: the repo's own untracked `parity/` directory was already full of
  PNGs from previous successful capture runs **on this same machine**.

Only blocker (2) — no Lua/XML renderer — was real, and C15 fixes it.

## Honest gaps

* **No live end-to-end arena match was driven from this client.** The render is
  fed by scripted records (`--stormbreak-feed`), which the C15 brief explicitly
  permits. This is a *transport* substitution only: the lines are pushed onto the
  very `GameHandler` queue `ChatHandler` fills from `SMSG_MESSAGECHAT`, so the
  parser, the state machine and the panel are the real ones on the real path —
  but the client↔worldserver socket carrying them is not exercised here. The
  records themselves are verbatim server-emitter format, cross-checked field-by-field
  in C14 against `stormbreak_phase_a.cpp`.
* The capture runs in `--parity-capture` (offline, no auth/world server). Wiring a
  real login + `.stormbreak enter` match against the live AC server remains
  unproven from the client side.
* The C14 FrameXML artifacts (`Data/interface/framexml/stormbreakhud.{lua,xml}`)
  are **left in place, untouched, and are still dead code** in this client — they
  remain valid for a stock 3.3.5a client or a future XML-capable WoWee build. The
  contract they pin is now additionally pinned in C++.
* The two other Phase-D render proofs (real-client area-trigger framebuffer with
  chat hidden; five-rival AI casting) are **not** addressed by C15.

## Reproduce

```bash
cd .../wowee-mac/WoWee/build
cmake . -DWOWEE_BUILD_TESTS=ON && cmake --build . -j8

# Deterministic contract tests
ctest -R stormbreak_hud --output-on-failure     # 136 assertions, 20 cases

# Real framebuffer render of the HUD (writes a PNG)
cd bin
WOWEE_LOG_LEVEL=info ./wowee --adt demozone 32 32 --parity-capture --clean-capture \
  --capture-frames 120 \
  --stormbreak-feed <this-dir>/phase5-c15-stormbreak-match.feed \
  --screenshot /tmp/c15_hud.png

# Hidden-by-default control: same command minus --stormbreak-feed → no HUD pixels
```
