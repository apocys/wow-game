# mod-morphdeck

AzerothCore module for the MorphDeck comparison track.

## Current milestone

M1: prove the module compiles/loads before implementing Purrli absorption.

Included now:

- player login hook: confirms MorphDeck module loaded;
- `.morphdeck status` command;
- config file: `conf/morphdeck.conf.dist`;
- initial character DB tables for later deck/card/fragment persistence.

Next milestone:

- Purrli kill/bond condition;
- `Deck 1/12` persistence;
- Wind Curl spell/aura unlock;
- reuse-first creature visual mapping.

## Commands

In-game or worldserver console:

```text
.morphdeck status
```

Expected response:

```text
MorphDeck status: module loaded. Next milestone: Purrli -> Deck 1/12 -> Wind Curl.
```
