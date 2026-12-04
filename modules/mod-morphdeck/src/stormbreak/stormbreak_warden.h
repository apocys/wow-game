/* Stormbreak Arena — pure Storm Warden telegraph/pulse contract (AC-09 Craggleam profile).
 *
 * Header-only and dependency-free (only `Define.h`, the same pattern as
 * `stormbreak_storm.h`) so the warden's melee-telegraph cadence and its bounded
 * 12-damage pulse are unit-testable without linking any core game object. There is
 * no `Unit`, no map, and no clock here — the runtime feeds `Advance` its update
 * diffs and acts on the returned cue.
 *
 * The documented production cycle, per warden, while it is in combat:
 *
 *   t=4 s   TELEGRAPH — a readable windup (emote + record) announcing the pulse
 *   t=6 s   PULSE     — exactly PulseDamage (12, flat — never scaled) to every
 *                       contestant within PulseRange, then the cycle restarts
 *
 * The cadence is BOUNDED by construction: `Advance` emits at most one cue per call
 * and a pulse resets the cycle to zero, so a stalled server tick can never burst
 * more than one telegraph + one pulse, and the telegraph always precedes its pulse.
 */
#ifndef STORMBREAK_WARDEN_H
#define STORMBREAK_WARDEN_H

#include "Define.h"

#include <limits>

namespace Stormbreak::Warden
{
// One pulse every six seconds (AC-09 "12-damage bounded pulse every six seconds"),
// telegraphed TelegraphLeadMs before impact so the pulse is dodgeable on read.
constexpr uint32 PulseIntervalMs = 6000;
constexpr uint32 TelegraphLeadMs = 2000;
constexpr uint32 TelegraphAtMs = PulseIntervalMs - TelegraphLeadMs;

// Flat, bounded pulse damage: exactly 12, on the shared 100-HP contestant scale.
// It never scales with level, rank, or health — the bound IS the contract.
constexpr uint32 PulseDamage = 12;

// Melee reach of the pulse. A contestant standing exactly ON the edge is hit.
constexpr float PulseRange = 5.0f;

enum class Cue : uint8
{
    None,
    Telegraph,
    Pulse,
};

// One warden's in-combat cycle position. Default-initialised = a fresh cycle.
struct Cycle
{
    uint32 elapsedMs = 0;
    bool telegraphed = false;
};

// Advance the cycle by one update diff and return the cue it crossed, at most one
// per call: Telegraph once elapsed reaches TelegraphAtMs, then Pulse once it
// reaches PulseIntervalMs (which restarts the cycle). A diff spanning both
// boundaries telegraphs THIS call and pulses the next, so the windup is never
// skipped and a stall can never burst more than one pulse.
inline Cue Advance(Cycle& cycle, uint32 diffMs)
{
    constexpr uint32 maxMs = std::numeric_limits<uint32>::max();
    cycle.elapsedMs = cycle.elapsedMs > maxMs - diffMs ? maxMs : cycle.elapsedMs + diffMs;
    if (!cycle.telegraphed && cycle.elapsedMs >= TelegraphAtMs)
    {
        cycle.telegraphed = true;
        return Cue::Telegraph;
    }
    if (cycle.telegraphed && cycle.elapsedMs >= PulseIntervalMs)
    {
        cycle = {};
        return Cue::Pulse;
    }
    return Cue::None;
}

// Drop the cycle back to fresh — the runtime calls this when the warden leaves
// combat, so a pulse can never carry over into the next engagement.
inline void Reset(Cycle& cycle)
{
    cycle = {};
}

// Pulse reach authority, on squared distance like Storm::OutsideSafety: the edge
// itself is in reach.
constexpr bool InPulseRange(float distSq)
{
    return distSq <= PulseRange * PulseRange;
}
}

#endif // STORMBREAK_WARDEN_H
