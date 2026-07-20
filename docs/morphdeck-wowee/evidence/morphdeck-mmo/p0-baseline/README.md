# MorphDeck MMO Phase 0 — Baseline evidence

Evidence date: 2026-07-17

This directory records the non-destructive repository, build, runtime and release baseline for the WoWee MorphDeck MMORPG mission. It does **not** close Phase 0 by itself.

## Evidence status

| Gate | Status | Evidence / blocker |
|---|---|---|
| P0.1 repository inventory | PASS | `repository-inventory.txt` pins both repositories and their dirty/untracked state; `clean-worktrees.txt` records isolated clean detached worktrees at creation time; `repository-ownership-classification-20260718.md` assigns every observed modified/untracked path to mission-owned, committed mission fix, pre-existing preserve or operational preserve. No cleanup, staging or unrelated commit was performed. |
| P0.2 workstream separation | PASS (baseline) | `clean-worktrees.txt` proves release/build isolation at the pinned commits without touching either dirty checkout; campaign and release changes still require separate named branches before implementation. |
| P0.3 reproducible procedures | PASS (documentation) | `procedures-and-release-boundary.md` records redacted startup, build and acceptance prerequisites. Runtime secrets and `login.cfg` were not read. |
| P0.4 clean arm64 builds | PASS | Fresh isolated client build at `9ffd254d36b69576c6a584ded597ffcb6f313544` produced arm64 `wowee` and `wowee_editor`; CTest passed 32/32. Fresh isolated server build at `62115d0594d4224df98f2a1fcde266dad903f1e4` produced arm64 `worldserver`, `authserver` and `unit_tests`; 5968 tests passed with exit 0. See `client-arm64-*` and `server-module-macos-r2*.log`. |
| P0.5 one-client world entry | PASS | `p0.5-one-client-world-entry-20260717.txt` plus the final rebuilt-client runtime evidence prove authenticated world entry and a non-black rendered framebuffer. Credentials and `login.cfg` values were not read. |
| P0.5a two-client transport | PASS | At `2026-07-18T01:50:29Z`, `../../phase0-spline-fix/two-client-runtime-proof.txt` records two distinct simultaneous client PIDs with independent established world sockets; client B logged `SMSG_LOGIN_VERIFY_WORLD state=IN_WORLD`. The paired final screenshot shows two separate rendered world windows and mutual counterpart visibility; Sentinel verdict is PASS in `../../phase0-spline-fix/sentinel-p0.5a-verdict-20260718.md`. |
| P0.5b message/action-bar contract | PASS | Protocol v1 is defined in `modules/mod-morphdeck/src/morphdeck_protocol.h` with a shared action-bar binding route for crafted spells and Stormbreak abilities. `morphdeck-protocol-build.log` records build exit 0 and 4/4 targeted tests PASS, including deterministic round trip and invalid-version/message/slot rejection. |
| P0.6 private artifact | PASS | Private macOS arm64 artifact: `~/Documents/WoWee-private-releases/wowee-macos-arm64-p0-20260717-client-9ffd254-server-62115d0.zip` (66,676,835 bytes, 239 files), SHA-256 `80ea17eaeb37effcef2e4077d0831b6300bd8e897e88eb6e966ceb6f79a54d58`. Client `9ffd254d36b69576c6a584ded597ffcb6f313544`; compatible server `62115d0594d4224df98f2a1fcde266dad903f1e4`; protocol v1. `private-release-artifact.txt` records inventory and `private-release-scan.log` records zero forbidden member names, zero payload credential/private-path matches, zero Mach-O private-path strings, and PASS for internal/archive checksums. Release notes and compatibility manifest are bundled. No external upload occurred. |
| P0.7 licensing boundary | PASS (documentation) | Server GPLv2; client software MIT; Kelsi Davis original music/audio all rights reserved and excluded from MIT. External client publication remains blocked pending explicit clearance. |

## Non-destructive rule

The inventory is a snapshot; `repository-ownership-classification-20260718.md` is the ownership decision. Modified and untracked paths remain preserved according to that classification. In particular, do not stage or commit the client parity/expansion/UI changes, `parity/`, the `main.cpp.c7bak` backup, operational `.gitignore`/`.omx` state, logs, palette tools or older untracked Stormbreak evidence as part of MorphDeck Phase 0.

## Prior evidence reused only as context

- `docs/demo/wowee-mac-report.md` records an earlier native arm64 WoWee build and one-account protocol path through `SMSG_LOGIN_VERIFY_WORLD`.
- `docs/morphdeck-wowee/evidence/stormbreak-phase-f/c24-runtime-qa/` contains earlier real-client world-entry logs.
- `docs/morphdeck-wowee/evidence/stormbreak-phase-f/c25-release/` documents the committed-HEAD acceptance discipline and its prebuilt `unit_tests` prerequisite.

These are not substituted for the fresh Phase 0 clean-build, two-client transport or message-contract gates. The private release-artifact gate is now freshly proved above.
