# P1.5 — first live two-client runtime capture (2026-08-06)

**Server:** native `build/src/server/apps/worldserver`, rev `cdb59fa` on `apomac/stormbreak-arena`,
with `mod-morphdeck` compiled in. Auth `127.0.0.1:3724`, world `127.0.0.1:8085`, MySQL 8.4 in Docker.

**Clients:** two `world_entry_probe` sessions run **concurrently** (started 2 s apart, both observing
120 s). Each traverses the real path — SRP6 logon proof, realmlist, world challenge/auth handshake,
`CMSG_PLAYER_LOGIN` — then issues scripted chat input. Per the P1.5 checklist, scripted input is
allowed; what must be real is the auth/client/world traversal, and it is.

| | client A | client B |
|---|---|---|
| account / character | `WOWEEPROBE` / `Morphhero` | `WOWEEQA2` / `Final` |
| arena transfer | `NEW_WORLD PASS map=44` | `NEW_WORLD PASS map=44` |
| match | `match=M1` | `match=M2` |
| terminal | `phase=RESULT placement=6 time_ms=42005` | `phase=RESULT placement=5 time_ms=36997` |
| return | `NEW_WORLD PASS map=0` | `NEW_WORLD PASS map=0` |

## What this proves

The acceptance verdict for stage 2B-2 (`sentinel-acceptance-verdict-2b2-20260806.md`) passed
BLOCKER #1 but kept one residual concern: the directory-model unit tests prove the ownership
*lookup* is correct, never that the `RivalAI` hooks actually call it in a live map. **That concern
is now closed by observation.** Both captures contain rival-attributed records that can only be
emitted from inside the live AI tick chain, through `OwningHumanOf`:

- `SBREC|v=1|phase=ROOT|owner=bot|slot=2|rank=1|dmg=10|slow_rate=0.55|dur_ms=2500|targets=1`
  — a **rival-initiated ability cast** (`RivalCastDecision`).
- `SBREC|v=1|phase=KILL|owner=bot|slot=...|xp=...|token=...`
  — **rival-attributed kill credit** (`JustDied` → `Attribution::ResolveOwnerSlot`).
- `SBREC|v=1|phase=ROOTEND|owner=bot|slot=2|restored=1` — the deferred root-expiry callback firing
  under a live generation guard.

Had the severed summoner link of `8480a73` still been in force, every one of these paths would have
early-returned and the rivals would have stood inert. They did not.

Two concurrent humans each hold their **own** match id (`M1`, `M2`) with `humans=1`, which is the
expected topology today: the sole enroll site is `HumanSlot(1, 0)`, so a shared H>=2 match is still
latent. The `9e178e0` hardening therefore remains unexercised at runtime and is **not** claimed here.

## Not yet covered (remaining P1.5 checklist)

Replay minting a fresh match id under a live client; cross-client elimination/crown attribution in a
shared match; and the logout/disconnect/restart residue sweep.

## Reproducing (environment gotchas — all non-code)

Every failure hit while producing this capture was environmental, not a module defect:

1. compose ships only mysql `root`; the confs expect `acore` — create `acore@'%'`.
2. `CONF_DIR` is **compiled into** the binary as `/Users/apocys/azeroth-server/etc`; the module conf
   must live at `.../etc/modules/morphdeck.conf`, not under `env/dist/etc`, or MorphDeck silently
   runs without its config.
3. map 44 is a level-gated instance — set `Instance.IgnoreLevel = 1` / `Instance.IgnoreRaid = 1`.
4. `AccountInstancesPerHour` throttles repeated entries — raised to 100 for QA.
5. stale rows in `character_instance` / `instance` / `account_instance_times` bind a character to a
   dead map-44 instance so re-entry never transfers; delete them with the **worldserver stopped**,
   otherwise shutdown re-saves them.
6. **the silent killer:** a character that died in a previous match keeps ghost aura `8326`, and a
   dead player is never teleported. `.stormbreak enter` still answers "entering arena", a session is
   created, `.stormbreak status` reports "inside" — but no `NEW_WORLD` is ever sent and the countdown
   ends in `COUNTDOWN_ABORT ... map=0`. Clear aura `8326` (and `2457`) and restore health first.
