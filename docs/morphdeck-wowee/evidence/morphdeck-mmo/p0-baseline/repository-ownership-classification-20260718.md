# Phase 0 repository ownership classification

Classified: 2026-07-18  
Rule: classification is non-destructive. No path listed here is permission to delete, overwrite, stage, commit, publish or package unrelated work.

## Decision classes

- **MORPHDECK_P0_OWNED** — created or changed by this Phase 0 mission; eligible for a dedicated reviewed MorphDeck commit/artifact only.
- **PREEXISTING_PRESERVE** — present before this Phase 0 mission; ownership/destination is outside Phase 0 and the path must remain untouched.
- **OPERATIONAL_PRESERVE** — local agent/build/runtime state; keep out of product commits and release artifacts.
- **COMMITTED_MISSION_FIX** — mission fix already committed separately and identified by commit.

## Server repository

Pinned baseline: `62115d0594d4224df98f2a1fcde266dad903f1e4` on `apomac/stormbreak-arena`.

| Path / group | Class | Disposition |
|---|---|---|
| `modules/mod-morphdeck/mod-morphdeck.cmake` | MORPHDECK_P0_OWNED | Phase 0 protocol-test registration. Review and commit only with the MorphDeck protocol contract; do not mix with older Stormbreak evidence or tools. |
| `docs/morphdeck-wowee/MORPHDECK_MMO_PROGRESS.md` | MORPHDECK_P0_OWNED | Mission progress and acceptance record. |
| `docs/morphdeck-wowee/evidence/morphdeck-mmo/p0-baseline/` | MORPHDECK_P0_OWNED | Phase 0 build, contract and release evidence. |
| `docs/morphdeck-wowee/evidence/phase0-spline-fix/` | MORPHDECK_P0_OWNED | Phase 0 runtime diagnostics. Gate evidence is the final runtime proof, final two screenshots, sanitized log check and Sentinel verdict; intermediate screenshots remain diagnostic-only. |
| `.gitignore` addition for `.omx/` | OPERATIONAL_PRESERVE | Local agent-state exclusion; not part of the MorphDeck product change unless reviewed independently. |
| `.omx/`, `logs/`, `progress.md` | OPERATIONAL_PRESERVE | Local agent/runtime/task state; exclude from commits and artifacts. |
| `docs/morphdeck-wowee/evidence/stormbreak-phase-a/**` untracked paths | PREEXISTING_PRESERVE | Older Stormbreak work recorded before Phase 0; preserve unchanged and do not absorb into Phase 0. |
| `tools/wowee/bake_all_palettes.py`, `tools/wowee/glb2wom_palette.py` | PREEXISTING_PRESERVE | Older palette tooling recorded before Phase 0; preserve unchanged. |

## Client repository

Inventory baseline: `9ffd254d36b69576c6a584ded597ffcb6f313544`; current mission runtime fix: `02bd19fca37b4603799a49c6ba51cf49f32bedd6`.

| Path / group | Class | Disposition |
|---|---|---|
| commit `02bd19fca37b4603799a49c6ba51cf49f32bedd6` (`fix(network): parse single-mod WotLK spline headers`) | COMMITTED_MISSION_FIX | Dedicated client transport fix used by the successful one/two-client runtime proof. |
| `.gitignore` addition for `.omx/` | OPERATIONAL_PRESERVE | Local agent-state exclusion; do not mix with the transport fix or release artifact without independent review. |
| `src/core/application.cpp` | PREEXISTING_PRESERVE | Pre-Phase-0 parity-capture clothing change; not part of MorphDeck Phase 0. |
| `src/game/expansion_profile.cpp` | PREEXISTING_PRESERVE | Pre-Phase-0 expansion-selection change; not part of MorphDeck Phase 0. |
| `src/ui/action_bar_panel.cpp` | PREEXISTING_PRESERVE | Pre-Phase-0 UI parity change; not part of MorphDeck Phase 0. |
| `parity/**` | PREEXISTING_PRESERVE | Pre-Phase-0 visual parity evidence; preserve unchanged. |
| `tools/world_entry_probe/main.cpp.c7bak` | PREEXISTING_PRESERVE | Pre-Phase-0 backup; preserve unchanged and never package. |

## Isolated worktrees

The detached worktrees were clean when created, as recorded in `clean-worktrees.txt`, and were used to isolate the pinned build/release baseline from pre-existing dirty source checkouts. They are no longer asserted clean at final classification time:

- server worktree contains the Phase 0 protocol-test registration plus `.omx/` operational state;
- client worktree submodules are populated at commits differing from the superproject gitlinks and therefore appear modified.

This later state does not rewrite the timestamped clean-creation and build logs. Future release work must use a fresh clean worktree or restore/recreate these only after preserving all mission evidence; no cleanup is authorized by this classification.

## Phase 0 ownership conclusion

Every modified/untracked path observed in the server and client inventory now has an explicit class and disposition. Phase 0 owns only its protocol registration, mission documentation/evidence and the separately committed spline parser fix. All older or operational paths remain excluded and preserved. No credential, `login.cfg`, secret value or auth material was inspected.
