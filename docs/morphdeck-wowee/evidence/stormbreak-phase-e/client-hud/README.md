# Stormbreak Phase E — C14 client HUD (evidence mirror)

Date: 2026-07-16 · Branch: `apomac/stormbreak-arena`

This directory mirrors the Phase-E slice C14 deliverable — a persistent, non-chat
FrameXML/Lua heads-up display that consumes the `SBREC|v=1|…` records the C12/C13
server already emits. The live source lives in the **client** repo
(`../wowee-mac/WoWee/Data/interface/framexml/`), which is a separate git repo that
**intentionally does not track its `Data/` tree** (see the git-tracking note below),
so these are verbatim copies committed here in `wow-game`, where the whole Stormbreak
mission history and evidence live.

## Files

| Mirror file | Live path (client repo) | Purpose |
|---|---|---|
| `stormbreakhud.lua` | `WoWee/Data/interface/framexml/stormbreakhud.lua` | HUD: pure parse/state half + in-game render half |
| `stormbreakhud.xml` | `WoWee/Data/interface/framexml/stormbreakhud.xml` | FrameXML widget tree (tiles, pips, cooldown swipe, HP/shield bar, status/error banner) |
| `test_stormbreakhud.lua` | `WoWee/Data/interface/framexml/tests/test_stormbreakhud.lua` | Deterministic off-client harness (stock Lua 5.1) |
| `phase5-c14-hud-test-run.log` | — | Captured harness output: **71 passed, 0 failed → `STORMBREAK_HUD_TESTS_OK`** |
| `phase5-c14-framexml-toc-entry.txt` | — | The `StormbreakHUD.xml` line added to `framexml.toc` |

## What is built and PROVEN

The HUD is split so the wire contract is regression-tested off the client:

* **Pure parse/state half** (`ParseFields` / `ApplyRecord` / `ApplyInfo` /
  `CooldownLeft` / `NewState`) — no frame, no clock; `now` is passed in. Exercised by
  `test_stormbreakhud.lua` under a stock Lua 5.1.5 interpreter built from the client's
  vendored `WoWee/extern/lua-5.1.5` source (no `lua`/`luajit` on this host's PATH; the
  vendored source compiles a standalone interpreter cleanly — warnings only).
  **Result: 71/71 assertions pass, exit 0** (`phase5-c14-hud-test-run.log`).
* Coverage: field parsing (prefix-tolerant, flag tokens), FIGHT/HELLO/LOADOUT
  lifecycle + deterministic re-loadout, LEVELUP/KILL/CACHE/MOTE progression,
  EMBER/DEW/ROOT/DEWEND/ABSORB cooldowns + Dewguard shield, cooldown math,
  SHRINK/VICTORY/DEFEAT/FORFEIT storm+results, **version-mismatch safety**
  (a `v≠1` record latches a sticky flag, refuses gameplay fields, and a compatible
  record clears it), and the UI_INFO area-trigger cues (Gale Arc cast vs. the
  cooldown-remaining line, storm-burn warning, countdown, FIGHT).

### Wire-contract verification against the real server

Every phase/field the HUD parses was cross-checked against the server emitter
`modules/mod-morphdeck/src/stormbreak/stormbreak_phase_a.cpp`:

* Literal phases emitted: `HELLO LOADOUT LEVELUP KILL CACHE MOTE EMBER DEW DEWEND
  ROOT ROOTEND BURN ABSORB FORFEIT`.
* Parametrized `SendRecord` (`SBREC|v={}|phase={}|radius={:.0f}`) emits `FIGHT SHRINK
  VICTORY DEFEAT`.
* `owner=bot` variants (EMBER/DEW/ROOT/DEWEND/ROOTEND/BURN/KILL) and `target=bot`
  (MOTE) are correctly ignored or non-mutating for player state; `ABSORB` is
  player-only (`victim->ToPlayer()`), so its unconditional shield update is correct.

### Bug found and fixed in the resumed work (with regression test)

The inherited `ApplyRecord` updated the player's Stormglass on **any** `KILL`
record. But the server emits a bot-owned kill
`SBREC|v=1|phase=KILL|owner=bot|slot=N|…|sg={rival's Stormglass}|remaining=…`
whose `sg` is the **rival's** total ("the player's mirror … untouched", server
comment). The HUD would clobber the player's Stormglass with the bot's value.

Fix: gate the `sg` update with `not fromBot` (the shared `remaining` count — identical
on both emitters, `state.pveMobs.size()` — still refreshes from either owner). A new
assertion pins it:

```
player kill sets sg          → 8
bot kill keeps player sg     → 8   (was 99 before the fix)
bot kill refreshes remaining → 4
```

Proven real: against an unpatched copy the new assertion fails
(`FAIL: bot kill keeps player sg (got 99, want 8)`, exit 1); patched it passes.

## What is HONESTLY BLOCKED — no live framebuffer render (not faked)

A real WoWee framebuffer showing the HUD with chat hidden could **not** be captured.
Two independent, root-caused reasons:

1. **Headless host.** `DISPLAY` is empty and no macOS WindowServer session is
   reachable, so the Vulkan client cannot open a rendering surface. (The AC server
   itself is up: `ac-authserver`/`ac-database`/`ac-worldserver` all running.)

2. **The WoWee client has no working Lua/XML UI renderer** — the deeper blocker,
   established by reading the client source:
   * The client loads addons **only** from `<assetPath>/interface/AddOns/`
     (`src/core/application.cpp:290`), each a `<dir>/<dir>.toc`. It does **not** load
     the base `Data/interface/framexml/framexml.toc` at all — so the C14 `framexml.toc`
     edit is on a path the current loader never reads.
   * `AddonManager::loadAddon` (`src/addons/addon_manager.cpp`) **skips every `.xml`
     file**: *"XML frames not yet implemented"*. It executes only `.lua`.
   * The Lua frame API (`src/addons/lua_engine.cpp`) is an **API-compatibility stub,
     not a renderer**: `frame:CreateTexture` / `CreateFontString` return inert tables
     whose `SetVertexColor` / `SetText` / `SetWidth` / `Show` / `Hide` are empty
     no-op functions. The visible in-game UI is native C++ (`src/ui/chat_panel.cpp`,
     `action_bar_panel.cpp`, …), which merely *mimics* FrameXML layout.

   Net: neither the XML route (skipped) nor a programmatic `CreateFrame` rewrite
   (stub widgets) can draw pixels in the WoWee client as built. A visibly-rendered
   Stormbreak HUD requires a **client-source change** — a native C++ HUD panel, or
   promoting the addon engine's texture/fontstring stubs to real rendered widgets.
   Both are out of scope for this slice (no client/core change mandated) and are a
   substantial effort. This is recorded, not worked around.

The state/parser layer — the wire contract, version safety, and cooldown math that
any renderer (native panel, a future XML-capable WoWee build, or a stock WoW 3.3.5a
client) would drive — is fully implemented and deterministically proven here.

## Client-repo git-tracking note (gitignore blocker resolution)

`git check-ignore` reports the three HUD files ignored by
`WoWee/.gitignore:96` — the broad `Data/*` rule ("Extracted assets"). This is
**intentional**: of the whole `Data/` tree only `expansions/` and (via `!Data/opcodes`)
`opcodes/` are tracked; `Data/interface/` has **zero** tracked files — the entire
FrameXML/AddOns tree (hundreds of stock files) is deliberately outside version control.
Adding a narrow `!` negation would commit three files into a tree the client repo
deliberately excludes, beside hundreds of untracked siblings, in a repo that does not
hold the Stormbreak mission history. Per the resume brief's second branch, the files
are therefore **committed as this evidence mirror in `wow-game`**; the live copies
remain in place on disk in the client repo for any future WoWee build to pick up.

## Reproduce the test

```bash
# Build a standalone Lua 5.1.5 from the client's vendored source (no lua on PATH):
cd .../wowee-mac/WoWee/extern/lua-5.1.5/src
cc -O2 -DLUA_USE_MACOSX -o /tmp/lua $(ls *.c | grep -vE '^(luac|print)\.c$') -lm
# Run the harness:
cd .../wowee-mac/WoWee/Data/interface/framexml/tests
/tmp/lua test_stormbreakhud.lua      # → "71 passed, 0 failed" / STORMBREAK_HUD_TESTS_OK / exit 0
```
