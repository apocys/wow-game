# Milestone M2 — Purrli / Deck / Wind Curl Foundation

Status: implemented foundation, compile-verified.

## What works now

- `mod-morphdeck` is detected by AzerothCore CMake.
- Module builds as part of the `modules` static target.
- Login hook ensures each player has a row in `character_morphdeck_state`.
- `.morphdeck status` shows per-character deck summary when used in game.
- `.morphdeck grant purrli` grants:
  - Purrli card (`card_id = 1`),
  - Wind Curl fragment (`fragment_id = 900101`),
  - placeholder Wind Curl spell using existing spell ID `6495`,
  - duplicate protection.
- Killing canonical creature entry `910001` also triggers Purrli bonding.

## Reuse-first details

- No custom client asset yet.
- Purrli uses canonical creature entry `910001`, shared with the clean-content SQL generator.
- Wind Curl currently uses a harmless existing spell placeholder until custom spell/aura SQL is created.

## Verification

Command run on sycopa-us:

```bash
cmake -S . -B /tmp/wow-game-cmake-check \
  -DTOOLS=0 \
  -DSCRIPTS=static \
  -DMODULES=static \
  -DWITH_WARNINGS=0 \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo

cmake --build /tmp/wow-game-cmake-check --target modules -j2
```

Result:

```text
* Modules configuration (static):
  +- worldserver
  |   +- mod-morphdeck

[100%] Built target modules
```

## Next step

M3 should add real world content:

1. Purrli creature template/spawn with reused cute feline display ID.
2. Blue/wind visual aura or spell visual reuse.
3. Replace placeholder Wind Curl with custom spell/aura/resource gate.
4. Start Warden Bramblewick / First Thorn content.
