# C23 — AC-09 true PvE target profiles + AC-10 client-visible five-name roster

Cycle C23 closes two long-tracked defects with one live capture:

1. **AC-09 (profiles):** the C20 finding — `creature_classlevelstats` treats `BaseHealth <= 1`
   as "no data" and falls back to the highest lower-expansion value (effective base 102), so
   the C18 pack "38/110 HP" values were actually 3,876/11,220 live. The phase-C pending SQL
   now sets `HealthModifier` 0.372549 (Marauder/Gustling profile: ceil(102 × 0.372549) =
   exactly 38) and 1.078431 (Warden/Craggleam profile: ceil(102 × 1.078431) = exactly 110),
   plus `ExperienceModifier 1 → 0` (a killable pack must never leak real character XP —
   AC-06 isolation, same rationale as the phase-A rival's C20 change). Damage, detection,
   faction, warden pulse, and the seeded reward path are untouched.
2. **AC-10 (roster):** the client resolves creature names per ENTRY through its query cache
   (`CMSG_CREATURE_QUERY` → `SMSG_CREATURE_QUERY_RESPONSE`), so C22's runtime `SetName` could
   never reach the screen while all five rivals shared template 900100. Each ledger slot now
   summons its OWN template entry — 900100 'Brin' (phase-A file) and 900107..900110
   'Cinder'/'Luma'/'Moss'/'Vale' (`2026_07_17_00_stormbreak_c23_roster.sql`, exact stat clones
   of the Brin row) — paired 1:1 with `Protocol::RivalNames` via the new unit-pinned
   `Protocol::RivalEntries` (U27 `RivalEntriesRosterContract`: values + pairing + all-distinct).
   All five entries carry the shared `stormbreak_rival` script, so AI behavior is
   byte-identical across the roster. `SetName` stays as the server-side belt for
   records/emotes/logs.

## Live proof (one match, real world socket)

`phase5-c23-live-roster-profiles-raw.log` — a single `.stormbreak enter` → populate →
`.stormbreak leave` session against the recreated worldserver (rev `26bbdc2a852a+`,
image rebuilt from this working tree; DB retuned manually — autoupdater is off):

* `ROSTER CREATE entry=900103 hp=38` × **12** — every Gustling-profile Marauder spawns at
  exactly 38 HP (spawn-time `UNIT_FIELD_HEALTH` from the CREATE block = max health).
* `ROSTER CREATE entry=900104 hp=110` × **2** — both Craggleam-profile Wardens at exactly 110.
* `ROSTER CREATE entry=<E> hp=100` × 1 each for E ∈ {900100, 900107, 900108, 900109, 900110}
  — five DISTINCT rival templates in one match, all on the shared 100-HP vitals.
* `CREATURE QUERY entry=900100 name='Brin'`, `…900107 name='Cinder'`, `…900108 name='Luma'`,
  `…900109 name='Moss'`, `…900110 name='Vale'` — the server answers the exact per-entry name
  query the real client's display cache uses, one canonical name per slot.
* `POPULATION|rivals=5|normals=12|elites=2|caches=5` unchanged; clean `leave` back to map 0.

Probe additions this cycle (client repo `tools/world_entry_probe/main.cpp`):
`--query-entries A,B,…` sends one `CMSG_CREATURE_QUERY` per entry and decodes
`SMSG_CREATURE_QUERY_RESPONSE` (opcode 0x061), and logs every CREATE of a listed entry as
`ROSTER CREATE entry=E hp=H guid=…` (hp before the run-varying guid so the acceptance suite
can count one fixed substring).

## Commands

```bash
# DB retune (autoupdater disabled in this stack — applied manually)
docker exec -i ac-database mysql -u... acore_world \
  < data/sql/updates/pending_db_world/2026_07_15_00_stormbreak_phase_c_pve.sql
docker exec -i ac-database mysql -u... acore_world \
  < data/sql/updates/pending_db_world/2026_07_17_00_stormbreak_c23_roster.sql
docker compose build ac-worldserver && docker compose up -d ac-worldserver  # recreated onto the new image

# live capture (client repo build/bin)
./world_entry_probe 127.0.0.1 3724 WOWEEPROBE ... Morphhero --observe-ms 60000 \
  --chat-seq "2000=.revive;3000=.cheat god on;4200=.modify hp 8000;5500=.stormbreak enter;50000=.stormbreak leave" \
  --query-entries 900100,900103,900104,900107,900108,900109,900110
```

## Deterministic gates

* `phase5-c23-ctest.log` — full `unit_tests`: 11454 ran, 5968 passed, 0 failed (5486 skipped
  are the pre-existing spell-proc placeholders), including the new U27
  `StormbreakAbility.RivalEntriesRosterContract`; plus the isolated U27 run.
* Acceptance suite updated: assertion 1 now checks the five live name resolutions, the five
  distinct-entry spawns, U27, and the roster-SQL clone pins; assertion 5 pins the corrected
  pack modifiers and counts the live `hp=38`×12 / `hp=110`×2 reads. (LIVE/PIN read committed
  HEAD blobs, so the suite's 25/25 run postdates the C23 commit.)

## Honest limitations

* **On-screen framebuffer of the five nameplates was not captured this cycle.** The proof is
  at the wire level: the probe issues the exact `CMSG_CREATURE_QUERY` the real client's name
  cache issues and receives the five canonical names. A real-client visual pass (AC-14) still
  owes the rendered frame.
* Gustling "leash polish" was never separately exercised — the pack uses native evade/leash
  behavior only (observed as evade-reset in the C21 GM-on control run).
* The pack's ~8/~15 average damage was not re-measured this cycle (damage rows untouched by
  the retune; C21's live `dmg=8` stream remains the reference).
* `ExperienceModifier 0` is asserted from SQL + the live DB read; no character-XP-leak
  counterexample run was performed (the AC-06 isolation tests still cover session XP).
