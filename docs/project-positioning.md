# Project Positioning — Three Parallel Game Tracks

Date: 2026-07-10 UTC

## Canonical source game

The most advanced/current MorphDeck implementation is:

- `https://github.com/apocys/morphdeck`
- local mirror inspected at `/home/apocyz_runner/morphdeck`

This repo (`apocys/wow-game`) must treat `apocys/morphdeck` as the canonical game-design and mechanic source unless Kira/YI explicitly changes that.

## Role of this repo

`apocys/wow-game` is one of three parallel game-project tracks that Kira/YI wants to compare.

This track's base technology is:

- AzerothCore WotLK: `https://github.com/azerothcore/azerothcore-wotlk`

The purpose is not to supersede MorphDeck, but to test whether the MorphDeck loop — creature absorption, deck/roster progression, fragments, powers, quest/forge rewards — becomes compelling inside a WoW/AzerothCore structure.

## Working assumption

Parallel comparison means each track should preserve the same core MorphDeck fantasy but adapt it natively to its engine/platform:

1. `apocys/morphdeck` — canonical/current advanced implementation and design source.
2. `apocys/wow-game` — AzerothCore/WotLK adaptation track.
3. third project — TBD / outside this repo unless specified.

## Consequence for implementation

For this repo:

- Pull mechanics and naming from `apocys/morphdeck` first.
- Use AzerothCore module architecture as the execution base.
- Avoid flattening the concept into a generic WoW mod; it must remain recognizably MorphDeck.
- Keep docs and tickets framed as an adaptation track for comparison, not as a migration that abandons the original project.
