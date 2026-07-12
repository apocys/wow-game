# MorphDeck Grant Evidence — Route D (Console Grant)

**Date:** 2026-07-12 09:27 CEST (07:27 UTC)
**Route executed:** D — server-side console grant via new `Console::Yes` command `morphdeck grant purrli <charName>` (see `docs/morphdeck/client-plan.md`).
**Target character:** `Morphhero` (guid 1, account MORPHTEST id 1) — created via minimal SQL insert since no character existed.

## 1. Command transcript (worldserver console, `docker attach ac-worldserver`)

```
AC> morphdeck grant purrli Morphhero
AC> MorphDeck: Purrli granted to Morphhero (guid 1). Deck 1/12. Wind Curl fragment unlocked.
AC> morphdeck grant purrli Morphhero
AC> MorphDeck: Morphhero already owns Purrli.        <-- idempotency check
AC> morphdeck status
AC> MorphDeck status: module loaded. Use in-game .morphdeck status for character deck state.
Next milestone: spawn/kill Purrli entry 900001 -> Deck 1/12 -> Wind Curl.
```

Note: SOAP path was planned but `SOAP.Enabled = 0` in the container's worldserver.conf; the console path (same command handler, `Console::Yes`) was used instead. Enabling SOAP would allow the identical command over HTTP :7878.

## 2. DB proof (ac-database, acore_characters)

```
mysql> SELECT * FROM character_morphdeck_cards;
guid  card_id  creature_entry  card_name  absorbed_at
1     1        900001          Purrli     2026-07-12 07:27:15

mysql> SELECT * FROM character_morphdeck_fragments;
guid  fragment_id  fragment_name  quantity  updated_at
1     900101       Wind Curl      1         2026-07-12 07:27:15

mysql> SELECT * FROM character_morphdeck_state;
guid  deck_capacity  wind_curl_energy  mote_level  mote_xp  active_form  updated_at
1     12             100               1           0        Mote         2026-07-12 07:27:15
```

## 3. Why this proves the grant logic

`HandleMorphdeckGrantPurrliCommand` resolves the character via `sCharacterCache` and calls `MorphDeck::GrantPurrliByGuid(guid)`, which is the **same core** (`EnsurePlayerStateByGuid` + `GrantCardAndFragment`) that `GrantPurrli(Player*)` — the OnPlayerCreatureKill hook path — delegates to. The kill hook adds only the online-player spell-learn side effect. All DB semantics of a real Purrli (entry 900001) kill are exercised.

## 4. Build/runtime context

- Image `acore/ac-wotlk-worldserver:master` rebuilt 2026-07-12 (docker compose build, ccache-warm) with the refactored module.
- Worldserver recreated from rebuilt image; `World Initialized` in ~3s.
- Blocker fixed en route: Docker `credsStore: desktop` broke all registry pulls after a Docker Desktop restart; removed from `~/.docker/config.json` (backup: `config.json.bak-morphdeck`).
