# P1.1 Stormbreak Warden runtime acceptance — PASS

> **2026-07-18 10:33 CEST update:** the acceptance gap below is CLOSED. A source-owned
> runtime-summoned arena gate Warden (entry `900111`, `Gate::NpcEntry`) is now summoned at
> match ENTER ~4 yd ahead of the arena arrival anchor and despawned in CLEANUP (`gate=1/1`).
> Fresh live run (session `1:5`, client Morphhero GUID Low `1`):
> map-0 Warden gossip → direct click `[Battlemaster] Enter the Stormbreak.` → map `44` →
> `/target Storm` + native interact → gossip `Leave the Stormbreak.` → direct click →
> map `0` restored `(-8954.53,-133.779,83.1997)`, `online=1, map=0, zone=12`.
> Logs: `leave-run/session-1-5-lifecycle.log` (`ENTER return_map=0 return_pos=(-8954.5,-133.8,83.2)`,
> `FIGHT reward_seed=4294967301`, `CLEANUP session_erased=1 restore=1 despawned bots=5/5 wisps=3/3
> pve=4/4 caches=5/5 motes=0/0 gate=1/1 boundary=24`). No RESULT line — the session ended by
> explicit Leave (early forfeit path through `LeaveStormbreak` → `Cleanup(player, true)`), exactly
> as designed. Screenshots: `leave-run/FIN6-*.jpg` (map0 gossip, Enter hover, transition, arena
> arrival, arena target frame `Stormbreak Warden`, arena gossip with `Leave the Stormbreak.`,
> hover, after-click, back-map0). DB snapshot: `leave-run/db-restored-state.txt`.
> Tests: `StormbreakGate` 7/7 green; full unit suite 5,979 passed / 0 failed.
> No chat command was used for Enter or Leave — direct gossip clicks only (`/target` is a
> client-side targeting aid, not a server gate command).

## Historical record (pre-fix, 08:04 CEST) — original OPEN verdict

Explicit-Leave closure attempt: 2026-07-18 07:37–08:04 CEST  
Existing build/import/DB/spawn/binding baseline: `ea29e44` (not rebuilt or re-imported).

## Verdict

**OPEN.** Existing evidence remains valid for Warden visibility, direct gossip Enter, client map `0 -> 44`, Morphhero GUID `1` `ENTER/FIGHT`, and cleanup restoration to approximately `(-8951.5,-132.5,83.4)`. The requested direct in-arena selection of `Leave the Stormbreak.` cannot be performed in the current implementation because no gossip-capable Warden gatekeeper exists on arena map `44`.

No unsupported PASS is claimed.

## Explicit-Leave closure sequence

1. Reconnected the same Morphhero client/account without inspecting or printing credentials or `login.cfg`.
2. Entered the world on map `0` at the recorded Elwynn return position. The client displays approximately `(-132.5,-8951.5)`; the existing server snapshot records map `0`, `(-8951.5,-132.5,83.4)`.
3. Visually reconfirmed `Stormbreak Warden <Gatekeeper of the Stormbreak>` at Northshire.
4. Correlated live DB topology, creature templates, spawn SQL, and source before attempting to claim an in-arena Leave click.
5. Found the exact blocker:
   - gossip gatekeeper entry `900111`, `npcflag=1`, `ScriptName=stormbreak_warden_gate`, has one persistent spawn: GUID `9000011`, map `0`, `(-8949.95,-132.49,83.53)`;
   - map `44` has **zero** entry-`900111` rows;
   - arena entry `900104` is `Storm Warden <Stormbreak Warden>`, `npcflag=0`, `ScriptName=stormbreak_rival`, so it cannot open the gatekeeper gossip;
   - source has no runtime `SummonCreature` route for entry `900111`/`Gate::NpcEntry`.
6. Stopped the acceptance route without using a chat command and without fabricating a visible `Leave the Stormbreak.` option or selection.

## Incremental `p1.1-leave-*` evidence

- `p1.1-leave-reconnected-elwynn.png` — Morphhero reconnected at the recorded Elwynn return position; map-0 gatekeeper visible.
- `p1.1-leave-map0-warden-hover.png` — client-side hover identification of `Stormbreak Warden <Gatekeeper of the Stormbreak>` on map `0`.
- `p1.1-leave-action-sequence.txt` — exact resumed action sequence and constraints followed.
- `p1.1-leave-topology-blocker.txt` — live DB rows plus source/SQL correlation proving no gossip-capable Warden exists on map `44`.
- `p1.1-leave-SHA256SUMS.txt` — checksum manifest for the incremental Leave artifacts and this README.

## GUID / map / state correlation

- Character: Morphhero, database/player low GUID `1`; existing lifecycle evidence uses `GUID Full: 0x0000000000000001 Type: Player Low: 1`.
- Existing valid entry lifecycle: `ENTER return_map=0 return_pos=(-8951.5,-132.5,83.4)` then `FIGHT reward_seed=4294967297` on map `44`.
- Existing cleanup evidence: `CLEANUP session_erased=1 restore=1 ...` and client map `44 -> 0`; this proves restoration but not direct gossip Leave initiation.
- Resumed client: Morphhero is back on map `0` at the recorded return position, with the only gossip gatekeeper visible there.
- Required missing correlation cannot be generated: there can be no direct map-44 gate gossip selection when map `44` has no entry `900111` and its arena Warden entry `900104` has `npcflag=0`.

## No-change confirmation

No build, SQL import, SQL mutation, server-template change, source change, or server restart was performed. The unrelated Westfall client (PID `95559`) was not interacted with. The Morphhero client remains open while all evidence is saved. Only incremental `p1.1-leave-*` evidence and this README/checksum update were written.

## Acceptance gap

Implementation must provide a direct in-arena gossip surface wired to `LeaveStormbreak(Player*)`—for example, spawn/bind the gatekeeper on map `44` or add an equivalent gossip-capable arena object. Then rerun: direct Enter gossip → map `44` → visibly capture and select `Leave the Stormbreak.` → map `0` restored position with matching GUID/lifecycle logs.
