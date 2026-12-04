# C.2 — Act 1 Hunger arc (900007 → 900011), zero chat commands (2026-09-14)

**Verdict: PASS** — five quests played end to end through real walking, melee, absorb and
questgiver packets, continuing from the C.1 state (900006 rewarded, Mote level 2 → 3).

| Beat | Player-equivalent action | Evidence |
|---|---|---|
| 900007 Hunger Made Flesh | accept at Warden; walk 100 yd to the wolf field; melee 4 Hungerlings (wandering, 45 s respawn) | `gate-c2-run8-steps1-3.log`, `1.log`, `2.log`: `KILL 4/4`, 102/102 HP |
| 900007 turn-in + 900008 What You Keep | back to the Warden, OFFER_REWARD → CHOOSE_REWARD, accept next | `step3-isolated-turnin.sh` output in `gate-c2-run8-steps1-3.log` footer; DB `900007 rewarded=1` |
| 900008 What You Keep | weaken Purrli to ≤20 % three times, `.morphdeck absorb` via the panel path each time | `gate-c2-run8b-steps4-7.log`: credit 1 → 2 → 3, status 1 |
| 900009 The Gaunt's Bargain | Warden turn-in/accept, walk 26 yd to Sable, turn in | `5a.log`, `5b.log` |
| 900010 The Hungermaw | accept at Sable, 3-hop journey, melee the Hungermaw Stalker (86 HP) | `6.log`: `KILL 1/1`, Mote 63 → 102 HP |
| 900011 Stormbreak's Call | Sable turn-in/accept, Warden turn-in → Act 1 closing line | `7a.log`, `7b.log` |

Final (DB, `character_queststatus_rewarded` guid 3): **900007 900008 900009 900010 900011**.
Run 8 ran steps 1–3 then stalled at the turn-in once (probe session ended before the gossip
round-trip — the same beat passed standalone, see `step3-isolated-turnin.sh`); `gate-c2-resume.sh`
carried on from the persisted state through step 7. Run 7 (`gate-c2-run7.log`) is the earlier
full pass of steps 1–5 before the Stalker balance change; `6-stalker-rerun.log` is the isolated
Stalker kill that produced the 900010 credit for that run.

## Defects found and fixed on the way
1. **Probe bad-facing (test harness, client repo)** — `2-badfacing-before-fix.log`: the probe
   faced the target once at selection; Hungerlings wander (`wander_distance` 3) so every later
   `CMSG_ATTACKSWING` was answered `SMSG_ATTACKSWING_BADFACING` — 48 swings, 0 damage, "0/4 kills"
   in runs 5–6. Fix: `MSG_MOVE_SET_FACING` to the target's live position before each swing
   (`tools/world_entry_probe/main.cpp`).
2. **Hungermaw Stalker unwinnable** — 129 HP × 2–3 dmg vs a 102 HP Mote at 2–3 dmg = a DPS race
   the player always lost (102 → 6 HP, Stalker still at 43). `2026_09_14_01`: HealthModifier 1.0 /
   DamageModifier 0.35 → 86 HP, ~1 dmg; the fight now ends with the Mote around 60–100 %.
   Tunable upward once the crafted spell contributes (below).
3. **Stalker chain-aggro** — placed 12 yd from the pack, it joined every Hungerling pull.
   `2026_09_14_00` moves it 40 yd deeper into the field (-8765,-140), still clear of guards.
4. **Wind Curl (forge recipe 1) was uncastable** — Raptor Strike 2973 has `EquippedItemClass=2`
   (needs a main-hand weapon); a Mote has none → `SPELL_FAILED_EQUIPPED_ITEM_CLASS_MAINHAND` (30)
   on every cast in every run (`CAST FAILED spell=2973 reason=30`). Recipe now maps to **5708
   Swoop** (creature melee strike, no gear, no SkillLineAbility row); Ember Wisp to **701
   Firebolt** for the same reasons. `Forge::ReapplyOnLogin` migrates rows crafted under the
   old ids. **Proven live on the rebuilt worldserver** (`b4-forge-swoop-live-cast.log`,
   `scripts/morphdeck-wowee/b4-forge-swoop-proof.sh`): login migrated the row 2973 → 5708 and
   purged 2973 from `character_spell`; three `CAST spell=5708` → `SPELL_GO` on a Hungerling
   (one `reason=67` = cooldown), kill credited.
5. Also carried from 2026-09-13 (uncommitted until now): Hungerling pack relocation to the wolf
   field (`2026_09_13_08`) and spacing/damage tuning (`2026_09_13_09`).

## Reproduce
`bash scripts/morphdeck-wowee/gate-c2.sh` (steps 1–7, ~25 min). If a beat's probe session
ends before its gossip round-trip, `gate-c2-resume.sh` resumes from step 4 using the DB state.
Reset the QA password via SOAP first (`scripts/qa-login.sh` does it) — the SRP verifier
still goes stale between sessions.
