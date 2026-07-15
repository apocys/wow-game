/* Stormbreak Arena — pure ability spec: cooldowns and rank math.
 *
 * Header-only and dependency-free (only `Define.h` for the width types and
 * `stormbreak_loadout.h` for the `Loadout::Ability` vocabulary) so the AC-07
 * castable-ability numbers — per-family cooldowns, the Ember Bloom burst rank
 * table, and the burn cadence — can be exercised from the unit tests without
 * linking any core game object. There is no `Unit`, no spell, and no clock
 * here: every function is a `constexpr` pure map, so the runtime and the tests
 * share one authority for the numbers and the off-cooldown gate.
 *
 * Caster-agnostic on purpose: a future rival AI feeds the same spec its own
 * caster and targets, so nothing here assumes a `Player`.
 */
#ifndef STORMBREAK_ABILITY_H
#define STORMBREAK_ABILITY_H

#include "Define.h"
#include "stormbreak_loadout.h"

#include <array>

namespace Stormbreak::AbilitySpec
{
// --- AC-07 Ember Bloom constants (source of truth for the runtime) ---

constexpr uint32 EmberBloomCooldownMs = 7000;                    // AC-07: seven-second cooldown
constexpr std::array<uint32, 3> EmberBloomBurstByRank = {{ 18, 22, 26 }}; // primary numeric effect, ~+20%/rank
constexpr float EmberBloomRadius = 6.0f;                         // AC-07 bounded radius, inside the 30 f storm
constexpr uint32 EmberBloomBurnPerTick = 4;                      // AC-07: 4 damage burn ...
constexpr uint32 EmberBloomBurnTickMs = 1000;                    //         ... at a 1 s cadence ...
constexpr uint32 EmberBloomBurnTicks = 3;                        //         ... for three seconds (12 total)

// Relocated Gale Arc authority: value-identical to the shipped `5s` literal, so
// routing the Gale Arc gate through here keeps its cast byte-for-byte unchanged.
constexpr uint32 GaleArcCooldownMs = 5000;

// Per-family cooldown in milliseconds. Deferred families (Dewguard, Rootsnare)
// have no cast yet, so they report 0 — never gated, never dispatched.
constexpr uint32 CooldownMs(Loadout::Ability ability)
{
    switch (ability)
    {
        case Loadout::Ability::GaleArc:    return GaleArcCooldownMs;
        case Loadout::Ability::EmberBloom: return EmberBloomCooldownMs;
        default:                           return 0;
    }
}

// Ember Bloom burst for a 1..3 rank. The array is authoritative; the rationale is
// round(18 * 1.2^(n-1)) → 18, 21.6→22, 25.92→26. Out-of-range ranks clamp to the
// nearest bound so a caller can never index past the table.
constexpr uint32 EmberBurstForRank(uint32 rank1to3)
{
    uint32 const index = (rank1to3 == 0 ? 0 : rank1to3 - 1);
    return EmberBloomBurstByRank[index < EmberBloomBurstByRank.size() ? index : EmberBloomBurstByRank.size() - 1];
}

// The pure off-cooldown gate shared by the runtime and the tests: an ability is
// ready once at least its cooldown has elapsed since the last cast.
constexpr bool OffCooldown(uint32 elapsedMs, uint32 cooldownMs)
{
    return elapsedMs >= cooldownMs;
}

// Maps GaleArc..Rootsnare onto 0..3 for the per-family last-cast timestamp array.
// Only defined for the non-`None` families; callers guard on an equipped slot.
constexpr uint32 CooldownIndex(Loadout::Ability ability)
{
    return static_cast<uint32>(ability) - 1;
}
}

#endif // STORMBREAK_ABILITY_H
