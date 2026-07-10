# Milestone M3 — Purrli World Content

Status: implemented SQL foundation.

## What M3 adds

- Purrli creature template: `entry = 900001`.
- Purrli test spawn: `guid = 9000001` near Northshire Abbey / Elwynn.
- Existing WoW cat display IDs reused:
  - `5555`
  - `5556`
  - `5585`
- Small scale (`0.75`) and weak combat stats to keep Purrli mascot-like.
- `creature_template_addon` placeholder for future verified blue/wind visual aura.

## Reuse-first rationale

Purrli should eventually look like a cute blue wind-card cat. For M3 we avoid client assets and reuse existing WotLK cat models/display IDs first. Visual differentiation will be layered next through safe spell visuals/auras and possibly a companion presentation.

## Gameplay integration

The M2 module already watches creature kills for entry `900001`.

Expected local validation:

1. Apply module SQL migrations.
2. Start worldserver.
3. Login a GM/test character.
4. Find/spawn/kill Purrli `900001`.
5. Run `.morphdeck status`.
6. Expected: Purrli owned, deck count increments, Wind Curl fragment exists.

## Next visual work

- Find a verified blue/wind aura or spell visual from existing WotLK data.
- Attach only after visual check to avoid random invisible/broken aura IDs.
- Later replace placeholder Wind Curl spell with a custom spell/aura/resource gate.

## Docker import compatibility

The module SQL uses the `creature.id` column for the test spawn because Docker db-import can apply module updates while the world DB still exposes the classic `creature.id` schema. The Purrli kill hook still uses creature template `entry = 900001`.
