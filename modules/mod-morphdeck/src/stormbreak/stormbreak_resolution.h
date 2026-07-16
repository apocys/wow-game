/* Stormbreak Arena — pure match-resolution model (AC-04/AC-05).
 *
 * Header-only and dependency-free beyond the pure ledger (which pulls only `Define.h`
 * and the progression math) so the exact placement, exactly-once elimination, and
 * sole-survivor semantics can be exercised from the unit tests without linking any
 * core game object. Slots mirror the ledger: 0 is the player, 1..5 the rivals. These
 * are session-scoped model numbers, not any player's persisted state.
 */
#ifndef STORMBREAK_RESOLUTION_H
#define STORMBREAK_RESOLUTION_H

#include "stormbreak_ledger.h"

#include <array>

namespace Stormbreak::Resolution
{
constexpr uint32 ContestantCount = Ledger::SlotCount;
constexpr uint32 PlayerSlot = Ledger::PlayerSlot;
// Placement 0 means "not placed yet"; real placements are 1 (the winner) down from the
// field size (the first contestant out of a full six-field places 6th).
constexpr uint32 NoPlacement = 0;
// The "no contestant killer" sentinel — a storm, environment, or unknown death. It is
// exactly Ledger::InvalidSlot, so a killer slot resolved by Attribution::ResolveOwnerSlot
// feeds straight in and an unowned killer is never credited an elimination.
constexpr uint32 UnattributedSlot = Ledger::InvalidSlot;

// One match's resolution state: which slots hold a real contestant, each contestant's
// settled placement (NoPlacement while alive), and how many eliminations each contestant
// has been credited.
struct Match
{
    std::array<bool, ContestantCount> registered{};
    std::array<uint32, ContestantCount> placement{};
    std::array<uint32, ContestantCount> eliminations{};
};

// The outcome of one Eliminate call. `fresh` is true exactly once per contestant: a
// re-delivered death (or an invalid victim) is not fresh, carries NoPlacement, and
// leaves `remaining` at the unchanged live count.
struct Elimination
{
    bool fresh = false;
    uint32 placement = NoPlacement;
    uint32 remaining = 0;
};

// Register `slot` as a real contestant. Out-of-range or already-registered slots are
// left unchanged — an unsummoned rival's slot never joins the field.
inline bool Register(Match& match, uint32 slot)
{
    if (slot >= ContestantCount || match.registered[slot])
        return false;
    match.registered[slot] = true;
    return true;
}

// A living contestant: registered and not yet placed.
inline bool IsAlive(Match const& match, uint32 slot)
{
    return slot < ContestantCount && match.registered[slot] && match.placement[slot] == NoPlacement;
}

// Living contestants still in the match.
inline uint32 Remaining(Match const& match)
{
    uint32 remaining = 0;
    for (uint32 slot = 0; slot < ContestantCount; ++slot)
        if (IsAlive(match, slot))
            ++remaining;
    return remaining;
}

// Exactly-once elimination. A fresh elimination places the victim at the live count at
// the moment of death (first out of six places 6th) and decrements remaining exactly
// once; the killer is credited one elimination only when it is a living-or-dead REAL
// contestant other than the victim — an unattributed (storm/environment/unknown) or
// self-attributed death places the victim but credits nobody. An invalid or already
// -placed victim mutates nothing.
inline Elimination Eliminate(Match& match, uint32 victim, uint32 killer)
{
    if (!IsAlive(match, victim))
        return { false, NoPlacement, Remaining(match) };

    uint32 const placement = Remaining(match);
    match.placement[victim] = placement;
    if (killer < ContestantCount && killer != victim && match.registered[killer])
        ++match.eliminations[killer];
    return { true, placement, placement - 1 };
}

// True when `slot` is the one living contestant left — the victory condition.
inline bool SoleSurvivor(Match const& match, uint32 slot)
{
    return IsAlive(match, slot) && Remaining(match) == 1;
}

// Crown the sole survivor: assign placement 1 exactly once. Returns the placement (1) on
// the one fresh crowning, NoPlacement otherwise — so a repeated settlement can never
// re-emit a victory placement.
inline uint32 Crown(Match& match, uint32 slot)
{
    if (!SoleSurvivor(match, slot))
        return NoPlacement;
    match.placement[slot] = 1;
    return 1;
}
}

#endif // STORMBREAK_RESOLUTION_H
