# MorphDeck playtest checklist (HUMAN, H1)

Required by `SPEC-M2-wind-curl-deck-ui.md` §7 and `ROADMAP.md` M4 / H1. Written by the agent; **not executed by
the agent** — every result field below is blank until a human fills it in.

Run every section **twice**: once with an **Alliance** level-1 human in **Northshire Valley**, once with a
**Horde** level-1 orc in **Valley of Trials** (C4 raises the character to level 5 with a GM command; every
other step stays at level 1 until then). Use a stock 3.3.5a (build 12340) client and a **level-0 (player)
account** unless a step says **GM** (a second account with `account set gmlevel <name> 3 -1`, or the worldserver
console). Fill in each result cell with `pass`, `fail` or `n/a`, and put anything unexpected (exact chat text,
screenshot name, `.gps` output) in Notes.

Tester: ______________________  Date: ______________  Realm commit / image tag: ______________________

Server defaults assumed (RUNBOOK §6): `MorphDeck.Enable = 1`, `LoginMessage = 1`, `GroupBondRange = 74`,
`WindCurl.MaxEnergy = 100`, `WindCurl.EnergyCost = 35`, `WindCurl.RegenPerMinute = 20`, `WindCurl.AnnounceUse = 1`.
Wind Curl item cooldown is 30 s. If the realm runs other values, note them here: ______________________

Useful GM commands: `.gps` (position), `.additem <id> [count]`, `.levelup <n>`, `.morphdeck status <name>`,
`.morphdeck reset <name>`, `.quest remove 900301`.

---

## A. Arrival and First Thorn (M1)

**A1. Login message.** Log in a fresh character.
Expected: one chat line `MorphDeck is active on this realm. Seek Warden Bramblewick, or type .morphdeck deck.`
appears once (not repeated on zoning).

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**A2. Spawns on the ground.** Visit the Warden and each Thornback / Purrli spawn listed in `SPEC-M1` §4
(Warden next to Deputy Willem / Kaltunk). Expected: every creature stands on the ground, not floating or inside
geometry; Warden shows the Timberling model (*Sky Nursery Warden* subname), Thornbacks the boar model. If a
position is wrong, record `.gps` at the right spot (the fix is a new SQL file, never an edit).

| Faction | Result | Notes (guid + `.gps` if wrong) |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**A3. Warden greeting.** Talk to Warden Bramblewick. Expected: greeting text, quest **First Thorn** offered, and
the option `Show me my Morphdeck.`; choosing it shows the header `Morphdeck 0/12 - Wind Curl energy 100/100` and
twelve `[n] ??? - undiscovered` rows plus `Back.`; clicking a row keeps the page open; `Back.` returns to the
greeting.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**A4. Quest First Thorn — loot.** Accept the quest. Kill a Thornback: it drops one **Bramble Plate** (100 %).
Kill a second Thornback while the plate is in your bags: it drops no plate. A character **without** the quest
gets no plate.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**A5. Quest First Thorn — turn-in.** Turn in at the Warden. Expected: plate removed, **Leaf Charm** received;
it equips in a trinket slot; tooltip shows Stamina, Attack Power and Spell Power; item icons render (plate and
charm).

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**A6. Purrli is not a quest objective.** Do **not** kill Purrli here: B1 needs this character's *first* Purrli
kill. Check A6 during B1: with First Thorn (or any quest) in the quest log, the B1 kill advances no quest objective
and shows no quest progress text. (Alternatively use a separate fresh character for A6.)

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

## B. Purrli bond (M0/M2)

**B1. Solo bond.** Kill a Purrli yourself. Purrli fights back weakly (about 1 damage every 2 s) and does not run
away or heal to full during a sustained attack (2026_12_09_00), so a level-1 character can finish it (about 35–50 s
in the WoWee retest). It gives XP. If you stop attacking and leave the area it chases you for a while (it is
faster than you), then evades, returns home at full health, and can be pulled again, as any neutral beast does
(in the WoWee retest it gave up about 80 yards out). Expected: chat
`MorphDeck: Purrli bonded. Deck 1/12. Fragment unlocked: Wind Curl.` (names as shown in game), then
`MorphDeck: you receive the Wind Curl.`; item **Wind Curl** in bags with an icon and a `Use:` tooltip line. A
second Purrli kill says the resonance is already part of your deck and gives no second item.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**B2. Pet kill.** On a fresh character with a pet (warlock Imp at level 1, or a hunter after `.levelup 9` and
taming), let the **pet** land the final hit on Purrli. Expected: the owner bonds (same messages as B1). Bond
credit follows the creature's tap (loot recipient / recipient group), not who landed the final hit. Run it with
two fresh owners (or `.morphdeck reset <name>` and check `Deck 0/12` in between): one where the owner also hits
Purrli, one where **only the pet** damages it (the owner never attacks). Both bond with the first-bond messages.

| Faction | Result | Notes (class used) |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**B3. Group in range.** Two fresh characters in one group, both within 74 yards; one kills Purrli. Expected:
both bond. Then `.morphdeck reset <name>` both characters (so earlier ownership cannot hide a wrong grant) and
repeat with the second member more than 74 yards away: only the killer bonds; `.morphdeck status <name>` on the
second member shows `Deck 0/12`.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**B4. Bags full at bond.** Fresh character with full bags kills Purrli. Expected: bond message, then
`your bags are full. Ask Warden Bramblewick for your Wind Curl.` Make room, then either ask the Warden
(`I lost my Wind Curl.`) or log out fully and log back in: the item arrives. A client that drops and reconnects
while the character is still in the world does not run the login hooks, so that reconnect alone does not issue it.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

## C. Wind Curl and energy (M2)

Before C1: `.morphdeck status` shows `Wind Curl energy 100/100` (a fresh bond starts full; otherwise a GM
`.morphdeck reset <name>` and a re-bond, or wait 5 minutes).

**C1. Use.** Use Wind Curl (t = 0 s). Expected: run-speed buff (spell 50216 *Zephyr*, about +50 % for 10 s);
chat `MorphDeck: Wind Curl! Energy 65/100.`; the item shows a 30 s cooldown; no other item goes on cooldown.

| Faction | Result | Notes (buff name/duration seen) |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**C2. Energy math with the defaults** (max 100, cost 35, +20/min = +10 per 30 s, 30 s cooldown). Press Wind Curl
again each time the cooldown ends (within 2 s, otherwise the values below can be 1 higher):

| Use | Time | Energy before | Expected | Energy after |
|---|---|---|---|---|
| 1 | t = 0 s | 100 | succeeds | **65** (100 − 35) |
| 2 | t = 30 s | 65 + 10 = 75 | succeeds | **40** |
| 3 | t = 60 s | 40 + 10 = 50 | succeeds | **15** |
| 4 | t = 90 s | 15 + 10 = **25 < 35** | **fails** | 25 (nothing spent) |

The 4th attempt must show `MorphDeck: not enough Wind Curl energy (25/35 needed).`, no speed buff, **no**
cooldown starts, and the item is not left greyed out (it can be clicked again at once and fails again the same
way). Energy is only spent when the cast succeeds.

| Faction | Result | Notes (energy after uses 1–3, text of use 4) |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**C3. Failed cast spends nothing.** Try to make the server refuse a Wind Curl cast that the client still sends
(for example while stunned or incapacitated by a mob, or mounted if the client lets you click it). Expected: the
cast is refused and `.morphdeck status` shows the same energy as before (energy is debited only after a
successful cast). Mark `n/a` if you cannot produce a refused cast.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**C4. Swiftness Potion and Wind Curl do not block each other.** Swiftness Potion (2459) requires **level 5**, and
all potions share one **60 s category cooldown** (category 4: Swiftness, Minor Healing, ...), separate from Wind
Curl's own 30 s cooldown. So every direction below starts with **both cooldowns clear and energy ≥ 35**.

Setup (GM, on the test character): `.levelup 4` (level 1 → 5), `.additem 2459 2` (Swiftness Potion),
`.additem 118 1` (Minor Healing Potion). Wait until `.morphdeck status` shows energy 100/100 (or at least 70).

- **(a)** Wind Curl and potions both off cooldown, energy ≥ 35. Drink a Swiftness Potion, then use Wind Curl at
  once. Expected: Wind Curl works (energy −35). Then **wait 60 s** (potion category and Wind Curl cooldowns both
  expire; energy regenerates +20) and check `.morphdeck status` shows ≥ 35.
- **(b)** Use Wind Curl, then drink a Swiftness Potion at once. Expected: the potion works. Then **wait 60 s** again
  and check energy ≥ 35.
- **(c)** Take a little damage (any mob), use Wind Curl, then drink the Minor Healing Potion at once. Expected: the
  healing potion works. (Waiting after (b) matters: the Swiftness Potion from (b) put the healing potion on the
  shared potion cooldown.)

Only check usability and cooldowns; whether the two speed buffs stack does not matter. With the defaults the
energy runs 100 → 65 → (60 s) 85 → 50 → (60 s) 70 → 35.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**C5. Regeneration and persistence.** Note the energy, wait 60 s: `.morphdeck status` shows about +20. Log out
for 2 minutes and log back in: the value kept regenerating while offline (about +40, capped at 100).

| Faction | Result | Notes (values seen) |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

## D. Deck, re-issue, reset (M2)

**D1. Deck via Warden gossip.** After bonding: `Show me my Morphdeck.` shows `Morphdeck 1/12 - Wind Curl energy
<now>/100`, slot `[1] Purrli - Wind Curl`, and eleven `??? - undiscovered` rows (no other creature names).

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**D2. Deck via command.** `.morphdeck deck` prints the same header and 12 rows as D1. `.morphdeck` and
`.morphdeck status` print deck size, fragments and live energy.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**D3. Re-issue.** Destroy the Wind Curl item. Talk to the Warden: option `I lost my Wind Curl.` appears; choosing
it gives the item back and closes the window; talking again, the option is gone.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**D4. Player cannot grant or reset.** On the level-0 account: `.morphdeck grant purrli` and `.morphdeck reset`
are refused: the reply is the `.morphdeck` sub-command list (status, deck), and nothing is granted or reset.
`.morphdeck` and `.morphdeck deck` work.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**D5. Reset (GM).** GM: `.morphdeck reset <name>` while the character is online. Expected: `MorphDeck: deck
reset for <name>.`; the character's deck shows 0/12, energy 100/100, the Wind Curl is removed from bags; quest
status is untouched (use `.quest remove 900301` to redo First Thorn). Killing Purrli again re-bonds.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**D6. Legacy spell cleanup.** A shaman and a non-shaman that bonded Purrli **before** M2: after login the
non-shaman no longer has Sentry Totem (6495); the shaman keeps it. (Skip if no pre-M2 characters exist.)

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

## E. Disabled mode

Operator (RUNBOOK §6): set `MORPHDECK_ENABLE=0` in `deploy/.env`, `dc up -d ac-worldserver`, wait for
`World Initialized`. Restore `MORPHDECK_ENABLE=1` and recreate the container when done.

**E1.** With the module disabled: no login message; killing Purrli bonds nothing; using Wind Curl (on a character
that has one) is refused with `MorphDeck is disabled on this realm.` and spends nothing; the Warden shows no
`Show me my Morphdeck.` option; quest First Thorn is still offered and completable.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

**E2.** After re-enabling: cards, energy and the item are as they were before disabling.

| Faction | Result | Notes |
|---|---|---|
| Alliance (Northshire) | | |
| Horde (Valley of Trials) | | |

---

## Sign-off

| Item | Value |
|---|---|
| All sections pass on both factions | yes / no |
| Failures (step ids) | |
| Follow-up issues filed | |
| Signed | |
