/* Stormbreak Arena — pure two-slot ranked ability loadout.
 *
 * Header-only and dependency-free (only `Define.h`) so the closed four-ability
 * vocabulary, the two-slot cap, rank-to-three limit, and the deterministic
 * full-slot replacement policy can be exercised from the unit tests without
 * linking any core game object. There is no `Unit`, no spell, and no world API
 * here: a shard is an `Ability` value and a board is a small array of slots.
 * These are session-scoped model numbers, not any player's persisted state.
 *
 * `ApplyShard` is choice-free — every outcome is fully determined by the board
 * and the incoming family — so the AI never has to pause for a decision.
 */
#ifndef STORMBREAK_LOADOUT_H
#define STORMBREAK_LOADOUT_H

#include "Define.h"

#include <array>

namespace Stormbreak::Loadout
{
// The closed four-ability vocabulary (AC-07). `None` is the empty-slot sentinel.
enum class Ability : uint32
{
    None = 0,
    GaleArc = 1,
    EmberBloom = 2,
    Dewguard = 3,
    Rootsnare = 4
};

constexpr uint32 SlotCount = 2; // AC-07: exactly two ability slots
constexpr uint32 RankCap = 3;   // AC-07: matching shards rank an ability to 3 only

// One equipped ability and its earned rank. An empty slot is `{None, 0}`.
struct Slot
{
    Ability ability = Ability::None;
    uint32 rank = 0;
};

// A contestant's whole loadout: the fixed pair of slots.
struct Board
{
    std::array<Slot, SlotCount> slots{};
};

// What applying a shard did to the board. Every outcome leaves the board in a
// well-defined state; only `AlreadyMaxRank` mutates nothing.
enum class ShardResult
{
    Equipped,       // family took a previously empty slot at rank 1
    RankedUp,       // family was already equipped and gained a rank
    AlreadyMaxRank, // family was already equipped at RankCap — no change
    Replaced        // both slots were full; the lowest-rank slot was overwritten
};

// Index of the slot holding `family`, or `SlotCount` when it is not equipped.
constexpr uint32 FindSlot(Board const& board, Ability family)
{
    for (uint32 i = 0; i < SlotCount; ++i)
        if (board.slots[i].ability == family)
            return i;
    return SlotCount;
}

// Deterministic, choice-free shard application (the AI never pauses for a choice):
//  - family already equipped     -> rank up, capped at RankCap (RankedUp / AlreadyMaxRank)
//  - an empty slot exists         -> equip {family, 1} in the LOWEST empty index (Equipped)
//  - both slots full, new family  -> REPLACE the lowest-rank slot (tie broken by the
//                                    lowest index) with {family, 1} (Replaced)
constexpr ShardResult ApplyShard(Board& board, Ability family)
{
    if (uint32 const owned = FindSlot(board, family); owned != SlotCount)
    {
        if (board.slots[owned].rank >= RankCap)
            return ShardResult::AlreadyMaxRank;
        ++board.slots[owned].rank;
        return ShardResult::RankedUp;
    }

    if (uint32 const empty = FindSlot(board, Ability::None); empty != SlotCount)
    {
        board.slots[empty] = Slot{ family, 1 };
        return ShardResult::Equipped;
    }

    // Both slots full with other families: overwrite the weakest, lowest index winning ties.
    uint32 weakest = 0;
    for (uint32 i = 1; i < SlotCount; ++i)
        if (board.slots[i].rank < board.slots[weakest].rank)
            weakest = i;
    board.slots[weakest] = Slot{ family, 1 };
    return ShardResult::Replaced;
}

// The slot at `index` (0 <= index < SlotCount). The runtime reads slot 0 for Gale Arc.
constexpr Slot const& SlotAt(Board const& board, uint32 index)
{
    return board.slots[index];
}
}

#endif // STORMBREAK_LOADOUT_H
