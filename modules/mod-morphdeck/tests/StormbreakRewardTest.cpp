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

#include "stormbreak_reward.h"
#include "gtest/gtest.h"

#include <set>

using namespace Stormbreak;

namespace
{
bool RewardEquals(Ledger::Reward const& a, Ledger::Reward const& b)
{
    return a.xp == b.xp && a.stormglass == b.stormglass;
}

template <std::size_t N>
bool IsTableEntry(std::array<RewardTable::Entry, N> const& table, Ledger::Reward const& reward)
{
    for (RewardTable::Entry const& entry : table)
        if (RewardEquals(entry.reward, reward))
            return true;
    return false;
}
}

// --- U31: the three production tables keep the documented AC-09 means exactly ---

TEST(StormbreakReward, TablesKeepDocumentedMeans)
{
    // XP never rolls: every entry of a table carries that kind's fixed XP, and the
    // weighted Stormglass mean is exactly the documented constant. These are the
    // shipped tables; a change here is a deliberate balance change.
    struct Expectation
    {
        uint32 xp;
        uint32 meanStormglass;
    };
    auto const check = [](auto const& table, Expectation expected)
    {
        uint32 totalWeight = 0;
        uint32 weightedStormglass = 0;
        for (RewardTable::Entry const& entry : table)
        {
            EXPECT_GT(entry.weight, 0u);
            EXPECT_EQ(entry.reward.xp, expected.xp);
            totalWeight += entry.weight;
            weightedStormglass += entry.weight * entry.reward.stormglass;
        }
        EXPECT_EQ(RewardTable::TotalWeight(table), totalWeight);
        EXPECT_EQ(weightedStormglass % totalWeight, 0u);
        EXPECT_EQ(weightedStormglass / totalWeight, expected.meanStormglass);
    };
    check(RewardTable::Normal, { 10, 5 });
    check(RewardTable::Elite, { 30, 25 });
    check(RewardTable::Cache, { 15, 20 });
}

// --- U32: a roll is a pure function of (seed, token) — retries can never re-roll ---

TEST(StormbreakReward, RollIsDeterministicPerSeedAndToken)
{
    for (uint64 seed : { uint64(0), uint64(0x5EEDF00D), uint64(0xFFFFFFFFFFFFFFFF) })
        for (uint64 token = 0; token < 32; ++token)
        {
            Ledger::Reward const first = RewardTable::Roll(RewardTable::Normal, seed, token);
            for (int repeat = 0; repeat < 3; ++repeat)
                EXPECT_TRUE(RewardEquals(first, RewardTable::Roll(RewardTable::Normal, seed, token)));
        }
}

// --- U33: every roll lands on a real table entry (weighted pick never escapes the table) ---

TEST(StormbreakReward, RollsAreBoundedToTableEntries)
{
    for (uint64 seed : { uint64(1), uint64(0x5EEDF00D) })
        for (uint64 token = 0; token < 256; ++token)
        {
            EXPECT_TRUE(IsTableEntry(RewardTable::Normal, RewardTable::Roll(RewardTable::Normal, seed, token)));
            EXPECT_TRUE(IsTableEntry(RewardTable::Elite, RewardTable::Roll(RewardTable::Elite, seed, token)));
            EXPECT_TRUE(IsTableEntry(RewardTable::Cache, RewardTable::Roll(RewardTable::Cache, seed, token)));
        }
}

// --- U34: the seed matters, and one seed reaches every entry across tokens ---

TEST(StormbreakReward, SeedSpreadsAndDifferentiates)
{
    // Every entry of every table is reachable under one fixed seed (computed against
    // the pinned mix — a regression here means the pick distribution collapsed).
    auto const entriesSeen = [](auto const& table)
    {
        std::set<uint32> stormglass;
        for (uint64 token = 0; token < 64; ++token)
            stormglass.insert(RewardTable::Roll(table, 0x5EEDF00D, token).stormglass);
        return stormglass.size();
    };
    EXPECT_EQ(entriesSeen(RewardTable::Normal), 3u);
    EXPECT_EQ(entriesSeen(RewardTable::Elite), 3u);
    EXPECT_EQ(entriesSeen(RewardTable::Cache), 3u);

    // Two adjacent seeds disagree on many tokens — the seed genuinely feeds the roll.
    uint32 differing = 0;
    for (uint64 token = 0; token < 64; ++token)
        if (!RewardEquals(RewardTable::Roll(RewardTable::Normal, 1, token),
            RewardTable::Roll(RewardTable::Normal, 2, token)))
            ++differing;
    EXPECT_GT(differing, 16u);
}

// --- U35: golden pins — the exact mix and rolls for fixed inputs (the wire contract) ---

TEST(StormbreakReward, GoldenRollsArePinned)
{
    // Computed independently (splitmix64 arithmetic); a change to Mix or the tables
    // is a deliberate, observable contract change and must update these pins.
    EXPECT_EQ(RewardTable::Mix(0x5EEDF00D, 1), 0x94552DD5153EFF37ULL);
    EXPECT_EQ(RewardTable::Mix(0x5EEDF00D, 2), 0x1C8C93945C88D10EULL);

    EXPECT_TRUE(RewardEquals(RewardTable::Roll(RewardTable::Normal, 0x5EEDF00D, 1), { 10, 6 }));
    EXPECT_TRUE(RewardEquals(RewardTable::Roll(RewardTable::Elite, 0x5EEDF00D, 1), { 30, 30 }));
    EXPECT_TRUE(RewardEquals(RewardTable::Roll(RewardTable::Cache, 0x5EEDF00D, 1), { 15, 25 }));
    EXPECT_TRUE(RewardEquals(RewardTable::Roll(RewardTable::Normal, 0x5EEDF00D, 2), { 10, 5 }));
    EXPECT_TRUE(RewardEquals(RewardTable::Roll(RewardTable::Elite, 0x5EEDF00D, 2), { 30, 25 }));
    EXPECT_TRUE(RewardEquals(RewardTable::Roll(RewardTable::Cache, 0x5EEDF00D, 2), { 15, 20 }));
    EXPECT_TRUE(RewardEquals(RewardTable::Roll(RewardTable::Normal, 0xABCDEF, 7), { 10, 5 }));
}

// --- U36: a rolled reward through the ledger stays exactly-once under retries ---

TEST(StormbreakReward, RolledRewardClaimsExactlyOnce)
{
    Ledger::Session session;
    Ledger::Occupy(session, Ledger::PlayerSlot);

    uint64 const seed = 0x5EEDF00D;
    uint64 const token = 1;
    Ledger::Reward const reward = RewardTable::Roll(RewardTable::Elite, seed, token);

    // First delivery pays out; every retry re-rolls the SAME reward (determinism)
    // and is refused by the ledger (exact-once), so the tally reflects one claim.
    EXPECT_EQ(Ledger::Claim(session, { session.generation, token }, Ledger::PlayerSlot, reward),
        Ledger::ClaimStatus::Granted);
    for (int retry = 0; retry < 3; ++retry)
    {
        Ledger::Reward const retried = RewardTable::Roll(RewardTable::Elite, seed, token);
        EXPECT_TRUE(RewardEquals(retried, reward));
        EXPECT_EQ(Ledger::Claim(session, { session.generation, token }, Ledger::PlayerSlot, retried),
            Ledger::ClaimStatus::DuplicateToken);
    }
    EXPECT_EQ(session.slots[Ledger::PlayerSlot].stormglass, reward.stormglass);
    EXPECT_EQ(session.slots[Ledger::PlayerSlot].model.xp, reward.xp);
}
