/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "stormbreak_loadout.h"
#include "gtest/gtest.h"

using namespace Stormbreak::Loadout;

namespace
{
// A slot is empty exactly when it holds the sentinel family at rank 0.
void ExpectEmpty(Slot const& slot)
{
    EXPECT_EQ(slot.ability, Ability::None);
    EXPECT_EQ(slot.rank, 0u);
}

void ExpectSlot(Slot const& slot, Ability ability, uint32 rank)
{
    EXPECT_EQ(slot.ability, ability);
    EXPECT_EQ(slot.rank, rank);
}
}

// --- Fresh board ---

TEST(StormbreakLoadout, FreshBoardIsEmpty)
{
    Board board;
    ExpectEmpty(board.slots[0]);
    ExpectEmpty(board.slots[1]);
    EXPECT_EQ(FindSlot(board, Ability::GaleArc), SlotCount);
    EXPECT_EQ(FindSlot(board, Ability::EmberBloom), SlotCount);
    EXPECT_EQ(FindSlot(board, Ability::None), 0u); // the first empty slot is slot 0
}

// --- Equip into the lowest empty slot ---

TEST(StormbreakLoadout, ShardEquipsEmptyLowestSlot)
{
    Board board;
    EXPECT_EQ(ApplyShard(board, Ability::GaleArc), ShardResult::Equipped);
    ExpectSlot(board.slots[0], Ability::GaleArc, 1u);
    ExpectEmpty(board.slots[1]);
    EXPECT_EQ(FindSlot(board, Ability::GaleArc), 0u);
}

// --- Same family ranks the held slot up ---

TEST(StormbreakLoadout, SameFamilyShardRanksUp)
{
    Board board;
    EXPECT_EQ(ApplyShard(board, Ability::GaleArc), ShardResult::Equipped);
    EXPECT_EQ(ApplyShard(board, Ability::GaleArc), ShardResult::RankedUp);
    ExpectSlot(board.slots[0], Ability::GaleArc, 2u);
    ExpectEmpty(board.slots[1]); // ranking never spills into the second slot
}

// --- Rank cap at three ---

TEST(StormbreakLoadout, RankCapsAtThree)
{
    Board board;
    EXPECT_EQ(ApplyShard(board, Ability::GaleArc), ShardResult::Equipped);  // rank 1
    EXPECT_EQ(ApplyShard(board, Ability::GaleArc), ShardResult::RankedUp);  // rank 2
    EXPECT_EQ(ApplyShard(board, Ability::GaleArc), ShardResult::RankedUp);  // rank 3
    ExpectSlot(board.slots[0], Ability::GaleArc, RankCap);

    // A fourth shard changes nothing — rank is pinned at the cap.
    EXPECT_EQ(ApplyShard(board, Ability::GaleArc), ShardResult::AlreadyMaxRank);
    ExpectSlot(board.slots[0], Ability::GaleArc, RankCap);
}

// --- Second family claims the second slot ---

TEST(StormbreakLoadout, SecondFamilyTakesSecondSlot)
{
    Board board;
    EXPECT_EQ(ApplyShard(board, Ability::GaleArc), ShardResult::Equipped);
    EXPECT_EQ(ApplyShard(board, Ability::EmberBloom), ShardResult::Equipped);
    ExpectSlot(board.slots[0], Ability::GaleArc, 1u);
    ExpectSlot(board.slots[1], Ability::EmberBloom, 1u);
}

// --- Full board: a new family overwrites the weakest slot ---

TEST(StormbreakLoadout, FullBoardNewFamilyReplacesLowestRank)
{
    Board board;
    ApplyShard(board, Ability::GaleArc);    // slot 0 -> {GaleArc, 1}
    ApplyShard(board, Ability::GaleArc);    // slot 0 -> {GaleArc, 2}
    ApplyShard(board, Ability::GaleArc);    // slot 0 -> {GaleArc, 3}
    ApplyShard(board, Ability::EmberBloom); // slot 1 -> {EmberBloom, 1}

    EXPECT_EQ(ApplyShard(board, Ability::Dewguard), ShardResult::Replaced);
    ExpectSlot(board.slots[0], Ability::GaleArc, RankCap); // the strong slot is untouched
    ExpectSlot(board.slots[1], Ability::Dewguard, 1u);     // the rank-1 slot was overwritten
}

// --- Replacement tie-breaks toward the lowest index ---

TEST(StormbreakLoadout, ReplacementTieBreaksByLowestIndex)
{
    Board board;
    ApplyShard(board, Ability::GaleArc);    // slot 0 -> {GaleArc, 1}
    ApplyShard(board, Ability::EmberBloom); // slot 1 -> {EmberBloom, 1}

    // Both slots share rank 1, so the lowest index (slot 0) is replaced.
    EXPECT_EQ(ApplyShard(board, Ability::Rootsnare), ShardResult::Replaced);
    ExpectSlot(board.slots[0], Ability::Rootsnare, 1u);
    ExpectSlot(board.slots[1], Ability::EmberBloom, 1u);
}

// --- The whole outcome is a pure function of the shard sequence ---

TEST(StormbreakLoadout, ReplacementIsDeterministicAcrossRuns)
{
    constexpr std::array<Ability, 6> sequence = {{ Ability::GaleArc, Ability::GaleArc, Ability::EmberBloom,
        Ability::Dewguard, Ability::Rootsnare, Ability::Rootsnare }};

    Board first;
    Board second;
    for (Ability family : sequence)
    {
        EXPECT_EQ(ApplyShard(first, family), ApplyShard(second, family)); // same result every step
    }

    for (uint32 i = 0; i < SlotCount; ++i)
    {
        EXPECT_EQ(first.slots[i].ability, second.slots[i].ability);
        EXPECT_EQ(first.slots[i].rank, second.slots[i].rank);
    }
}

// --- FindSlot locates a held family and reports a miss ---

TEST(StormbreakLoadout, FindSlotLocatesAndMisses)
{
    Board board;
    ApplyShard(board, Ability::GaleArc);
    ApplyShard(board, Ability::EmberBloom);
    EXPECT_EQ(FindSlot(board, Ability::GaleArc), 0u);
    EXPECT_EQ(FindSlot(board, Ability::EmberBloom), 1u);
    EXPECT_EQ(FindSlot(board, Ability::Dewguard), SlotCount);   // not equipped
    EXPECT_EQ(FindSlot(board, Ability::None), SlotCount);       // no empty slot remains
}

// --- All four families are distinct and assignable ---

TEST(StormbreakLoadout, AllFourFamiliesAreDistinctAndAssignable)
{
    Board board;
    EXPECT_EQ(ApplyShard(board, Ability::GaleArc), ShardResult::Equipped);    // slot 0
    EXPECT_EQ(ApplyShard(board, Ability::EmberBloom), ShardResult::Equipped); // slot 1
    // Board full with two distinct rank-1 families; the next two families each replace slot 0.
    EXPECT_EQ(ApplyShard(board, Ability::Dewguard), ShardResult::Replaced);
    ExpectSlot(board.slots[0], Ability::Dewguard, 1u);
    ExpectSlot(board.slots[1], Ability::EmberBloom, 1u);
    EXPECT_EQ(ApplyShard(board, Ability::Rootsnare), ShardResult::Replaced);
    ExpectSlot(board.slots[0], Ability::Rootsnare, 1u);
    ExpectSlot(board.slots[1], Ability::EmberBloom, 1u);
}

// --- The two-slot seed the runtime relies on from match start ---

TEST(StormbreakLoadout, StartingSeedMatchesRuntime)
{
    Board board;
    EXPECT_EQ(ApplyShard(board, Ability::GaleArc), ShardResult::Equipped);
    EXPECT_EQ(ApplyShard(board, Ability::EmberBloom), ShardResult::Equipped);
    ExpectSlot(SlotAt(board, 0), Ability::GaleArc, 1u); // slot 0 castable at rank 1 from t=0
    ExpectSlot(SlotAt(board, 1), Ability::EmberBloom, 1u); // slot 1 castable at rank 1 from t=0
}
