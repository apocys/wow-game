/* Stormbreak Arena — pure storm production contract (AC-11).
 *
 * Header-only and dependency-free (only `Define.h` for the width types, the same pattern as
 * `stormbreak_ability.h` / `stormbreak_protocol.h`) so the storm timeline, radii, damage table,
 * sudden-break escalation, and the rival AI's ESCAPE_STORM priority are unit-testable without
 * linking any core game object. There is no `Unit`, no map, and no clock here.
 *
 * This is the SINGLE SOURCE OF TRUTH for the production storm constants. There is deliberately
 * no accelerated/test override anywhere in this header: the unit tests and the runtime read the
 * same values, so test timing can never drift from production defaults (AC-11).
 *
 * The production timeline, measured from FIGHT (t=0):
 *
 *   t=0        FIGHT       radius 30 (InitialRadius) — opening GRACE: no damage, no shrink
 *   t=30 s     phase 1     radius 24,  2% max health per 2 s tick outside
 *   t=75 s     phase 2     radius 16,  4% per tick outside
 *   t=115 s    phase 3     radius 10,  8% per tick outside
 *   t=150 s    phase 4     radius  5, 16% per tick outside
 *   t=180 s    SUDDEN BREAK — the safe zone fails: EVERY contestant burns, wherever they
 *              stand, starting at 24% per tick and escalating +8% each tick (capped at 100%),
 *              so the match must resolve within seconds.
 *
 * Radii are designed around the C17/C18 arena survey (the C18 hand-off constraint): the four
 * ring landmarks anchor at r 20 (Zephyr Ring, Ember Orchard) / 15.5 (Rootspire cache) / 13.5
 * (Dewfall cache), and props extend up to ~3 yd from each anchor. Phase 1's radius 24 keeps
 * every ring-landmark footprint STRICTLY inside the safe zone (the C18 defect was a shrink to
 * exactly the landmark ring's r 20, which put the footprints outside under the strict
 * `dist² > r²` check). The Outer Drift cache at r 27 is inside only the opening radius 30 —
 * by design, so late navigation matters. Pinned by StormbreakStormTest.
 */
#ifndef STORMBREAK_STORM_H
#define STORMBREAK_STORM_H

#include "Define.h"

#include <array>
#include <cmath>

namespace Stormbreak::Storm
{
// One storm damage tick every 2 s — the cadence the pre-C19 BoundaryTick already used and the
// C15/C18-proven client outside-danger window is tuned to (2.5 s hold per "The storm burns!").
constexpr uint32 TickIntervalMs = 2000;

// Opening grace period: from FIGHT until the first shrink, nobody takes storm damage and the
// radius does not move. This is the looting/positioning window of the product loop.
constexpr uint32 GraceMs = 30000;

// The storm's opening radius, held for the whole grace period. Relocated authority: the former
// `InitialRadius` local in stormbreak_phase_a.cpp.
constexpr float InitialRadius = 30.0f;

// One shrink phase: the radius the storm contracts TO, how long it holds there, and the storm
// damage applied each tick to a contestant caught outside, as a percentage of that contestant's
// real max health. Percent-of-max is the one scale that bites identically on the player's
// ~100-HP-model mirror and on the rivals' still-placeholder 37,800-HP vitals (AC-04/AC-10 vitals
// unification is the next slice); the shared-ruleset model keeps flat numbers.
struct ShrinkPhase
{
    uint32 holdMs;
    float radius;
    uint32 damagePct;
};

// The four documented production shrink phases (AC-11). Radii strictly decrease and every hold
// is long enough to cross the arena at the C18-measured 2.48 yd/s ground speed.
constexpr std::array<ShrinkPhase, 4> Phases = {{
    { 45000, 24.0f,  2 },
    { 40000, 16.0f,  4 },
    { 35000, 10.0f,  8 },
    { 30000,  5.0f, 16 },
}};
constexpr uint32 PhaseCount = Phases.size();

// Phase indices used across the runtime and the tests: 0 = grace, 1..PhaseCount = shrink
// phases, SuddenBreakPhase = the final escalation.
constexpr uint32 GracePhase = 0;
constexpr uint32 SuddenBreakPhase = PhaseCount + 1;

// Sudden-break escalation (AC-11 "final sudden-break escalation ... forces resolution"): once
// phase 4's hold expires the safe zone fails entirely — every contestant burns each tick,
// starting one step above phase 4's damage and climbing another step per tick, capped at 100%
// of max health. Nothing outlives it for long, so an otherwise-stalled match must end.
constexpr uint32 SuddenBreakStepPct = 8;
constexpr uint32 MaxDamagePct = 100;

// Start of shrink phase 1..PhaseCount, in ms since FIGHT: grace first, then each prior hold.
constexpr uint32 PhaseStartMs(uint32 phase1toN)
{
    uint32 start = GraceMs;
    for (uint32 i = 1; i < phase1toN && i <= PhaseCount; ++i)
        start += Phases[i - 1].holdMs;
    return start;
}

constexpr uint32 SuddenBreakStartMs()
{
    return PhaseStartMs(PhaseCount) + Phases[PhaseCount - 1].holdMs;
}

// The phase in effect at `elapsedMs` since FIGHT — the pure timeline the scheduled runtime
// events mirror. 0 = grace, 1..PhaseCount = shrink phases, SuddenBreakPhase past the end.
constexpr uint32 PhaseAtElapsed(uint32 elapsedMs)
{
    if (elapsedMs >= SuddenBreakStartMs())
        return SuddenBreakPhase;
    uint32 phase = GracePhase;
    for (uint32 i = 1; i <= PhaseCount; ++i)
        if (elapsedMs >= PhaseStartMs(i))
            phase = i;
    return phase;
}

// Safe-zone radius per phase. The sudden break does not move the boundary — the phase-4 ring
// stays rendered while the burn goes everywhere (the zone FAILS; it does not contract to zero).
constexpr float RadiusForPhase(uint32 phase)
{
    if (phase == GracePhase)
        return InitialRadius;
    return Phases[(phase <= PhaseCount ? phase : PhaseCount) - 1].radius;
}

// Inside/outside authority: the strict comparison every storm decision shares (the same
// `dist² > r²` the pre-C19 BoundaryTick applied). A contestant standing exactly ON the
// boundary is inside.
constexpr bool OutsideSafety(float distSq, float radius)
{
    return distSq > radius * radius;
}

// Whether the storm bites a contestant this tick: never during grace, only outside the safe
// radius during the shrink phases, and EVERYONE during the sudden break.
constexpr bool StormBites(uint32 phase, bool outsideSafety)
{
    if (phase == GracePhase)
        return false;
    if (phase >= SuddenBreakPhase)
        return true;
    return outsideSafety;
}

// Tick damage percentage for a phase. `breakTicksApplied` counts sudden-break ticks already
// dealt, so the first break tick is one step above phase 4 and each later tick climbs a step.
constexpr uint32 DamagePctAt(uint32 phase, uint32 breakTicksApplied)
{
    if (phase == GracePhase)
        return 0;
    if (phase <= PhaseCount)
        return Phases[phase - 1].damagePct;
    uint32 const pct = Phases[PhaseCount - 1].damagePct + SuddenBreakStepPct * (breakTicksApplied + 1);
    return pct < MaxDamagePct ? pct : MaxDamagePct;
}

// Percent-of-max-health tick damage with a floor of 1 so the storm always bites (a sub-100 max
// health can never round the burn to zero). 64-bit product so a large live pool cannot overflow.
constexpr uint32 TickDamage(uint32 pct, uint32 maxHealth)
{
    if (pct == 0 || maxHealth == 0)
        return 0;
    uint64 const damage = static_cast<uint64>(maxHealth) * pct / 100;
    return damage == 0 ? 1 : static_cast<uint32>(damage);
}

// --- Landmark design radii the phase table is built around (pinned by unit test) ---
// Anchor distances from the arena centre, from the C17 layout + C18 `.gps` survey, and the
// footprint half-width their props extend to. Every ring landmark must sit STRICTLY inside
// phase 1's radius including its footprint; the Outer Drift cache is inside only the grace
// radius by design.
constexpr std::array<float, 4> RingLandmarkAnchorRadii = {{ 20.0f, 15.5f, 13.5f, 20.0f }};
constexpr float LandmarkFootprintHalfWidth = 3.0f;
constexpr float OuterDriftCacheRadius = 27.0f;

// --- Rival AI storm priority (AC-10 `ESCAPE_STORM`, AC-11 "AI ... escapes appropriately") ---
// The one recovery-priority rule the RivalAI scan applies, pure so the ordering is unit-pinned
// exactly like C18's disengage/stuck seams: escaping the burn outranks running to a heal,
// which outranks re-issuing a wedged chase.
enum class AiPriority : uint8
{
    None,
    EscapeStorm,
    DisengageHeal,
    RecoverStuck,
};

constexpr AiPriority ChooseAiPriority(bool outsideSafety, bool wounded, bool stuck)
{
    if (outsideSafety)
        return AiPriority::EscapeStorm;
    if (wounded)
        return AiPriority::DisengageHeal;
    if (stuck)
        return AiPriority::RecoverStuck;
    return AiPriority::None;
}

// An escaping rival runs to this fraction of the current safe radius along the centre→rival
// ray — deep inside the ring, not just barely across it. 0.45 is chosen against the phase
// table: 0.45 · r(n) < r(n+1) for every consecutive pair (10.8 < 16, 7.2 < 10, 4.5 < 5), so a
// completed escape is never instantly outside again at the very next shrink (pinned by U24).
constexpr float EscapeInsetFraction = 0.45f;

// The 2D point an escaping rival runs to: EscapeInsetFraction of `radius` from the centre,
// along the centre→(x, y) direction. A rival standing (degenerately) on the exact centre has
// no direction, so it holds the centre. Pure 2D math — the runtime supplies the ground Z.
struct EscapePoint
{
    float x;
    float y;
};

inline EscapePoint EscapeTarget(float x, float y, float centerX, float centerY, float radius)
{
    float const dx = x - centerX;
    float const dy = y - centerY;
    float const distSq = dx * dx + dy * dy;
    if (distSq <= 0.0001f)
        return { centerX, centerY };
    float const scale = radius * EscapeInsetFraction / std::sqrt(distSq);
    return { centerX + dx * scale, centerY + dy * scale };
}
}

#endif // STORMBREAK_STORM_H
