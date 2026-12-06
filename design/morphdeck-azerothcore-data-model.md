> ID allocations and schema in this document are superseded by docs/prod-readiness/SPEC-00-conventions-and-ids.md.

# MorphDeck AzerothCore Data Model

## Character DB tables

```sql
CREATE TABLE IF NOT EXISTS character_morphdeck_state (
  guid INT UNSIGNED NOT NULL,
  deck_capacity SMALLINT UNSIGNED NOT NULL DEFAULT 12,
  wind_curl_energy SMALLINT UNSIGNED NOT NULL DEFAULT 100,
  mote_level SMALLINT UNSIGNED NOT NULL DEFAULT 1,
  mote_xp INT UNSIGNED NOT NULL DEFAULT 0,
  active_form VARCHAR(64) NOT NULL DEFAULT 'Mote',
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (guid)
);

CREATE TABLE IF NOT EXISTS character_morphdeck_cards (
  guid INT UNSIGNED NOT NULL,
  card_id INT UNSIGNED NOT NULL,
  creature_entry INT UNSIGNED NOT NULL,
  card_name VARCHAR(64) NOT NULL,
  absorbed_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (guid, card_id)
);

CREATE TABLE IF NOT EXISTS character_morphdeck_fragments (
  guid INT UNSIGNED NOT NULL,
  fragment_id INT UNSIGNED NOT NULL,
  fragment_name VARCHAR(64) NOT NULL,
  quantity INT UNSIGNED NOT NULL DEFAULT 1,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (guid, fragment_id)
);
```

## World DB concepts

```sql
CREATE TABLE IF NOT EXISTS morphdeck_creature_defs (
  card_id INT UNSIGNED NOT NULL,
  creature_entry INT UNSIGNED NOT NULL,
  card_name VARCHAR(64) NOT NULL,
  primary_fragment_id INT UNSIGNED NOT NULL,
  unlock_spell_id INT UNSIGNED DEFAULT NULL,
  absorb_rule VARCHAR(32) NOT NULL DEFAULT 'kill',
  rarity VARCHAR(16) NOT NULL DEFAULT 'common',
  PRIMARY KEY (card_id),
  UNIQUE KEY uq_morphdeck_creature_entry (creature_entry)
);
```

## Initial IDs / content placeholders

Use a reserved high ID block after checking current world DB entries:

- Creature entries: `900001+`
- Spell IDs: `900101+`
- Item IDs: `900201+`
- Quest IDs: `900301+`

Initial slice:

| Concept | Placeholder ID | Purpose |
|---|---:|---|
| Purrli | 900001 | first bond/absorb creature |
| Thornback | 900002 | first hostile hunt |
| Warden Bramblewick | 900003 | quest/forge NPC |
| Wind Curl | 900101 | first unlock ability |
| Moon Hop Preview | 900102 | later mobility unlock |
| Bramble Plate | 900201 | Thornback drop |
| Leaf Charm | 900202 | crafted reward item/aura |
| First Thorn | 900301 | starter quest |

## State transitions

```text
login
  -> ensure character_morphdeck_state row

kill eligible creature
  -> if absorb_rule satisfied and card not owned:
       insert card
       grant fragment(s)
       teach unlock spell/aura if any
       send broadcast text
       update XP

loot Bramble Plate
  -> inventory item only, no card by itself

quest reward / Warden gossip forge
  -> consume Bramble Plate
  -> give Leaf Charm
  -> apply passive aura / item stat edge

cast Wind Curl
  -> check energy/cooldown
  -> apply movement/combat effect
  -> reduce wind_curl_energy
```
