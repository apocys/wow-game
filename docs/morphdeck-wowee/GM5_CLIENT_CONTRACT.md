# GM-5 — Narrative Surface: server ↔ WoWee client contract

Status: server side IMPLEMENTED; client side specified here for the WoWee
`deck_collection_panel` team. Everything below rides existing plumbing —
no new opcodes, no new protocol.

## 1. GM voice (GM-5.1)

- Identity: **"The Nursery's Memory"** — the dream-voice of the Warden's
  nursery. Tone charter: `scripts/gm/GM_CHARTER.md`.
- Transport: actuator `whisper` category (`nameannounce GM {message}`) and
  `announce` for zone-level cues. Both arrive in the normal chat stream;
  the client renders them untouched (they are NOT MDC lines).
- Volume guarantee (AC5): rate limits + tick rules cap unsolicited
  whispers at ≤ 1/day for a non-interacting player.

## 2. MDC NEST feed line (GM-5.2 — deck tombstones)

`.morphdeck sync` (already parsed by the panel for CARD lines) now also
emits, between the last `CARD` line and the `END` line, one line per nest
whose state is not `healthy`:

```
MDC|v=1|BEGIN|total=138
MDC|v=1|CARD|id=1|frag=3|form=1
...
MDC|v=1|NEST|family=Fox|state=fading
MDC|v=1|NEST|family=Drake|state=dead
MDC|v=1|END|owned=12
```

Contract:
- `family` matches the roster `CreatureDef.family` string exactly
  (the same value the panel already knows per card).
- `state` ∈ {`fading`, `dead`}. **Healthy nests emit no line** — absence
  of a NEST line for a family means healthy; the client must CLEAR any
  stored fading/tombstone flag for families not listed in the sync.
- Ordering: NEST lines are sorted by nest_id; clients must not depend on
  order, only on the BEGIN..END window.
- Feed separation (AC2): MDC lines are system messages the client already
  filters out of chat; NEST lines inherit that filtering for free.

### Required panel behaviour

| state | rendering |
|---|---|
| (no NEST line) | normal card |
| `fading` | card greyed/desaturated + wilt icon; tooltip "This family's nest is fading — preserve near it to heal it." |
| `dead` | tombstone overlay on every card of the family; tooltip "The nest has faded. Fragments no longer drop until it is restored." |

AC1: state is applied on next `.morphdeck sync` (panel open triggers a
sync) — no client restart.

## 3. Warning surfacing (GM-5.3)

- `healthy → fading` (tick rule A) and last-warning day both fire a zone
  `announce` via the actuator (see `gm_lifecycle.py`).
- In-world marker at the nest anchor: a wilting prop creature spawned via
  the `npc_add` category at the nest's (map, x, y, z) from
  `morphdeck_nests` — enabled once `npc_add` passes its go-live
  checkpoint. Screenshot evidence lands in `evidence/gm/gm-5/`.

## 4. Restoration payoff (GM-5.4)

- Server: `gm_lifecycle.py` RESTORE/REVIVE path sets the nest `healthy`,
  reverts removed spawns, and sends the celebratory whisper
  ("The … nest breathes again…").
- Client: next sync carries no NEST line for the family → panel clears
  the tombstone/fade rendering (rule in §2). No special-case code needed
  beyond the clear-on-absence rule.

## 5. Scarcity tie-in (GM-4.3, context)

While a family's nest is `dead`, `.morphdeck absorb` on that family
returns the readable failure *"its family's nest has gone dark…"*
(`Verdict::FamilyFaded`) and fragment/card grants stop server-side. The
panel needs no logic for this — the tombstone tooltip explains it.

## 6. Acceptance evidence map

| AC | Evidence |
|---|---|
| 1 tombstone w/o restart | WOWEEPROBE run log, `evidence/gm/gm-5/` |
| 2 feed separation | chat log excerpt showing whisper visible, no MDC lines |
| 3 fading cue visible | screenshot at nest anchor |
| 4 full loop demo | recording: ignore → warning → death → tombstone → preservation → restoration → lifted |
| 5 no spam | 7-day whisper count query for a passive character |
