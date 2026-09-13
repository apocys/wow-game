# D.1 — Stormbreak live match on the rebuilt server, entered through the Warden (2026-09-13)

**Verdict: PASS (lifecycle + teardown)** — worldserver built from origin HEAD (29 Aug fixes) + the
Sept 13 module changes; `stormbreak_acceptance.py` 25/25 on the same build.

Run: `gate-d.sh` → `match.log`. Entry was the Warden's gossip line "Enter the Stormbreak." (no
`.stormbreak enter`). The probe then fought whatever it could reach in kill mode; no GM commands
inside the run (revive out of band beforehand).

Lifecycle observed, in order: ROSTER (you=0, humans=1, bots Brin/Cinder/Luma/Moss/Vale) → FIGHT
(radius 30, grace 30 s) → HELLO (proto 1, 4 abilities) → LOADOUT (galearc:1, ember:1) →
POPULATION (5 rivals, 12 normals, 2 elites, 5 caches, 3 motes, 3 wisps) → AGGRO / ROOT / EMBER /
BURN / WARDEN telegraph+pulse / MOTE heals / AIDISENGAGE / AIDODGE → ELIM ×5 (placement 6→2,
`by=none` = storm) → **VICTORY** → **RESULT placement=1 elims=0 kills=0 sg=0 time_ms=28999** →
return teleport: map 0, (-8946,-129), HP unchanged (77).

Honest read: a level-1 Mote survived the storm longer than 5 bots that disengaged at low HP;
the win is by attrition, not by kills (kills=0). The player-combat victory/defeat captures from
C20 remain the evidence for kill attribution.

Still open for Phase D: a real 2-client match (two human sessions) — needs a second logged-in
account; the roster/countdown code paths for it are unit-covered but not live-proven this cycle.
