# MorphDeck Client Route Plan

Goal: prove the mod-morphdeck Purrli-grant logic (card 1 / creature entry 900001 / Wind Curl
fragment) fires for a character on the local AzerothCore stack, with DB-level evidence — and
pick the route an autonomous agent can actually execute end-to-end on this machine
(macOS arm64, Docker stack: ac-database / ac-authserver / ac-worldserver).

## Ground truth (from source, 2026-07-12)

- `MorphDeck::GrantPurrli(Player*)` requires an in-world `Player*`; both current trigger
  paths need one:
  - `OnPlayerCreatureKill` hook (kill Purrli entry **900001**, single spawn in Northshire)
  - `.morphdeck grant purrli` chat command — registered **Console::No**
- The actual DB work is `GrantCardAndFragment(lowGuid, ...)` which already keys on a low
  GUID, not a Player object. The only Player-specific side effect is learning placeholder
  spell 6495.
- Tables: `character_morphdeck_state` / `_cards` / `_fragments` in `acore_characters`,
  keyed by `guid`.
- Worldserver image is built from source: `docker compose build ac-worldserver` →
  `apps/docker/Dockerfile` (target `worldserver`), which COPYs `modules/` and recompiles
  core+modules with a mounted ccache (arm64, ~30–60 min cold, much less warm).
- GM account MORPHTEST exists (placeholder SRP6); SOAP on 7878 once a real password is set
  via console `account set password MORPHTEST <pw> <pw>`.
- No characters exist yet in `acore_characters.characters`.

## Decision matrix

| Route | What it is | Effort | Legality | Autonomy (headless, no human) | Proof value | Risk |
|---|---|---|---|---|---|---|
| **A. Real 3.3.5a client (build 12340)** | Download full retail-era client (~5 GB), edit realmlist to `127.0.0.1`, log in with MORPHTEST, kill Purrli | Medium (human) | **Grey** — Blizzard-owned client, redistribution not sanctioned | **NO** — GUI login, manual download, macOS 3.3.5a client extra pain | Highest (true end-to-end: kill hook fires) | Low technical, legal grey |
| **B. mod-playerbots (liyunfan1223)** | Bot characters that log in and fight | High | OK (open source) | Medium | Good (real kill credit possible) | **High** — NOT a drop-in module: requires the playerbots *core fork*, incompatible with this stock azerothcore tree/image; full arm64 rebuild of a different core; then must script bot pathing to a specific spawn |
| **C. Clientless protocol client** (PseuWoW, wowser, python wow-srp/pont) | Speak the 3.3.5a protocol from a script | High | OK | **Partial/unreliable** | Weak-to-good | **High** — SRP6 auth libs work, but no maintained lib reliably enters world *and* performs melee combat producing server-side kill credit on 3.3.5a; movement/combat opcodes abandoned |
| **D. Server-side console/SOAP grant** | Small C++ change: GUID-based grant core + `morphdeck grant purrli <charName>` usable from console/SOAP | **Low** (small diff + 1 image rebuild) | OK | **YES** — fully headless via worldserver console or SOAP 7878 | Good — exercises the *identical* grant/DB code path the kill hook calls (`GrantCardAndFragment`) | Low — no fork, no third-party client; only cost is one ccache-warmed rebuild |

## Decision: Route D

Rationale: the grant logic already has a GUID-keyed core (`GrantCardAndFragment`). Adding
`GrantPurrliByGuid(uint32 lowGuid)` and a Console::Yes name-resolving subcommand exercises
the exact same insert/transaction logic the kill hook fires, without touching the
`OnPlayerCreatureKill` path, and is executable entirely headless by this agent.

- **Route A** remains the documented *human* verification path (below) — highest proof
  value, but requires Kira at a GUI.
- **Route B** is the future "true end-to-end automated" upgrade if/when we migrate to the
  playerbots core fork.
- **Route C** rejected: reliability of world-entry + combat on 3.3.5a clientless stacks is
  too low to be worth the effort.

### Fallback branches

- If the C++ refactor balloons or the rebuild keeps failing → fall back to Route B
  (playerbots fork) or hand Route A to Kira.
- If `sCharacterCache->GetCharacterGuidByName()` API mismatch → resolve GUID via direct
  `CharacterDatabase` query on `characters.name`.

## Route D execution checklist (mirrored by goal steps S3–S8)

1. **S3** Refactor: add `MorphDeck::GrantPurrliByGuid(uint32 lowGuid)` (state EnsureByGuid +
   `GrantCardAndFragment`); keep `GrantPurrli(Player*)` delegating (adds spell-learn for
   online players). Extend the `purrli` grant command: optional `<charName>` arg,
   Console::Yes; console path resolves GUID via CharacterCache (fallback: DB query).
2. **S4** `docker compose build ac-worldserver` (arm64, ccache; budget 75 min).
3. **S5** `docker compose up -d --force-recreate ac-worldserver`; ensure ≥1 character row
   exists (create MORPHHERO on account MORPHTEST if none).
4. **S6** Fire `morphdeck grant purrli <name>` via console (docker attach/stdin) or SOAP
   7878 as MORPHTEST (set real password first).
5. **S7** Evidence: SQL rows in all three `character_morphdeck_*` tables (card
   creature_entry=900001, fragment Wind Curl) + command transcript →
   `docs/morphdeck/evidence-client-grant.md`.
6. **S8** Commit + push to origin main.

## Route A — manual steps for Kira (kept for the real-client milestone)

1. Obtain a WoW 3.3.5a (build 12340) client (enGB/enUS). We do not redistribute it.
2. Edit `Data/<locale>/realmlist.wtf` → `set realmlist 127.0.0.1`.
3. Ensure stack is up: `docker compose up -d` in `tmp/wow-game`.
4. Set GM password on worldserver console: `account set password MORPHTEST <pw> <pw>`.
5. Log in as MORPHTEST, create a character, `.gm on`.
6. Fly/walk to Northshire, find **Purrli** (entry 900001), kill it.
7. Verify: `.morphdeck status` shows Deck 1/12 + Wind Curl; DB rows appear in
   `acore_characters.character_morphdeck_cards` / `_fragments`.
