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

// --- AC-07 Dewguard constants (defensive absorb) ---
constexpr uint32 DewguardCooldownMs = 10000;                             // AC-07: ten-second cooldown
constexpr uint32 DewguardDurationMs = 4000;                              // AC-07: four-second shield window
constexpr std::array<uint32, 3> DewguardAbsorbByRank = {{ 30, 36, 43 }}; // AC-07 base 30, ~+20%/rank

// --- AC-07 Rootsnare constants (control snare) ---
constexpr uint32 RootsnareCooldownMs = 8000;                                     // AC-07: eight-second cooldown
constexpr uint32 RootsnareDamage = 10;                                           // AC-07: 10 damage on application
constexpr float  RootsnareSlowRate = 0.55f;                                      // AC-07 45% slow -> move at 55%
constexpr float  RootsnareRadius = 8.0f;                                         // AC-07 "bounded radius" (< storm)
constexpr std::array<uint32, 3> RootsnareDurationByRank = {{ 2500, 3000, 3600 }}; // AC-07 base 2.5s, ~+20%/rank

// --- Run-speed teardown policy (C13 speed cleanup) ---
// A Rootsnare drives its victim's MOVE_RUN to RootsnareSlowRate; once rivals cast through the shared seam
// (C13) the victim can be the PLAYER. The deferred restore (RootsnareRestoreTick) is generation/ended/
// session guarded, so it no-ops the moment the match ends, its generation bumps on replay, or the session
// is erased on leave/logout — exactly what every teardown path does. A snare still live at teardown must
// therefore be undone UNCONDITIONALLY: every teardown restores the player to NormalRunSpeed, independent
// of the guard the deferred closure checks. Otherwise the player is stranded below normal speed forever.
constexpr float NormalRunSpeed = 1.0f;

// The run speed a player must hold after ANY match teardown (match end, replay, .stormbreak leave,
// logout, reconnect eject) — always the baseline, never the snare's slow. Unconditional by design: it
// does not depend on session/generation state, so a runtime caller must never gate it behind the same
// checks the deferred restore closure uses.
constexpr float RunSpeedAfterTeardown() { return NormalRunSpeed; }

// Whether the deferred, generation-guarded snare-restore closure (RootsnareRestoreTick) would actually
// write NormalRunSpeed: only while its session is still current and the match has not ended. This is
// precisely why the closure alone cannot restore a snare that is still live when the match tears down —
// teardown moves the session into a state (ended, or no-longer-current) in which this returns false.
constexpr bool GuardedRestoreWouldFire(bool sessionCurrent, bool matchEnded)
{
    return sessionCurrent && !matchEnded;
}

// Per-family cooldown in milliseconds. All four families now cast, so each reports its own
// gate; only `Ability::None` falls through to 0 (never dispatched).
constexpr uint32 CooldownMs(Loadout::Ability ability)
{
    switch (ability)
    {
        case Loadout::Ability::GaleArc:    return GaleArcCooldownMs;
        case Loadout::Ability::EmberBloom: return EmberBloomCooldownMs;
        case Loadout::Ability::Dewguard:   return DewguardCooldownMs;
        case Loadout::Ability::Rootsnare:  return RootsnareCooldownMs;
        default:                           return 0; // Ability::None only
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

// Dewguard absorb for a 1..3 rank. The array is authoritative; the rationale is
// round(30 * 1.2^(n-1)) → 30, 36, 43.2→43. Out-of-range ranks clamp to the nearest
// bound so a caller can never index past the table (same shape as EmberBurstForRank).
constexpr uint32 DewguardAbsorbForRank(uint32 rank1to3)
{
    uint32 const index = (rank1to3 == 0 ? 0 : rank1to3 - 1);
    return DewguardAbsorbByRank[index < DewguardAbsorbByRank.size() ? index : DewguardAbsorbByRank.size() - 1];
}

// Rootsnare slow duration (ms) for a 1..3 rank. The array is authoritative; the rationale
// is round(2500 * 1.2^(n-1)) → 2500, 3000, 3600. Ranks clamp to the nearest bound.
constexpr uint32 RootsnareDurationForRank(uint32 rank1to3)
{
    uint32 const index = (rank1to3 == 0 ? 0 : rank1to3 - 1);
    return RootsnareDurationByRank[index < RootsnareDurationByRank.size() ? index : RootsnareDurationByRank.size() - 1];
}

// Pure shield-before-HP arithmetic shared by the Dewguard OnDamage hook and the unit test:
// an incoming hit is soaked up to the remaining shield, never more.
constexpr uint32 AbsorbAmount(uint32 incoming, uint32 shield)
{
    return incoming < shield ? incoming : shield;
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
