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

#include "stormbreak_ability.h"
#include "stormbreak_loadout.h"
#include "gtest/gtest.h"

using namespace Stormbreak;
using Loadout::Ability;

// --- U1: per-family cooldowns; Gale Arc's 5 s authority relocated, value-identical ---

TEST(StormbreakAbility, CooldownMsPerFamily)
{
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::GaleArc), 5000u);
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::EmberBloom), 7000u);
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::Dewguard), 0u);   // deferred — no gate yet
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::Rootsnare), 0u);  // deferred — no gate yet
    // The relocated Gale Arc authority must match the shipped 5 s literal exactly.
    EXPECT_EQ(AbilitySpec::GaleArcCooldownMs, 5000u);
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::GaleArc), AbilitySpec::GaleArcCooldownMs);
}

// --- U2: Ember burst rank table — {18,22,26}, monotonic, ~+20%/rank ---

TEST(StormbreakAbility, EmberBurstRankTable)
{
    EXPECT_EQ(AbilitySpec::EmberBurstForRank(1), 18u);
    EXPECT_EQ(AbilitySpec::EmberBurstForRank(2), 22u);
    EXPECT_EQ(AbilitySpec::EmberBurstForRank(3), 26u);
    // Strictly increasing with rank (primary numeric effect scales up).
    EXPECT_LT(AbilitySpec::EmberBurstForRank(1), AbilitySpec::EmberBurstForRank(2));
    EXPECT_LT(AbilitySpec::EmberBurstForRank(2), AbilitySpec::EmberBurstForRank(3));
    // round(18 * 1.2^(n-1)) → 18, 21.6→22, 25.92→26.
    EXPECT_EQ(AbilitySpec::EmberBloomBurstByRank[0], 18u);
    EXPECT_EQ(AbilitySpec::EmberBloomBurstByRank[2], 26u);
}

// --- U3: the pure off-cooldown gate the runtime and tests share ---

TEST(StormbreakAbility, OffCooldownBoundary)
{
    EXPECT_FALSE(AbilitySpec::OffCooldown(6999, 7000)); // one ms short — still on cooldown
    EXPECT_TRUE(AbilitySpec::OffCooldown(7000, 7000));  // exactly ready
    EXPECT_TRUE(AbilitySpec::OffCooldown(7001, 7000));
    EXPECT_FALSE(AbilitySpec::OffCooldown(0, 5000));    // just cast
    EXPECT_TRUE(AbilitySpec::OffCooldown(5000, 5000));  // Gale Arc ready at 5 s
}

// --- U4: CooldownIndex maps the non-None families onto the 4-slot timestamp array ---

TEST(StormbreakAbility, CooldownIndexMapping)
{
    EXPECT_EQ(AbilitySpec::CooldownIndex(Ability::GaleArc), 0u);
    EXPECT_EQ(AbilitySpec::CooldownIndex(Ability::EmberBloom), 1u);
    EXPECT_EQ(AbilitySpec::CooldownIndex(Ability::Dewguard), 2u);
    EXPECT_EQ(AbilitySpec::CooldownIndex(Ability::Rootsnare), 3u);
}

// --- U5: burn totals and cadence match AC-07; radius bounded inside the initial storm ---

TEST(StormbreakAbility, BurnTotalsMatchAc07)
{
    EXPECT_EQ(AbilitySpec::EmberBloomBurnPerTick * AbilitySpec::EmberBloomBurnTicks, 12u); // 4×3
    EXPECT_EQ(AbilitySpec::EmberBloomBurnTickMs, 1000u);                                   // 1 s cadence
    EXPECT_EQ(AbilitySpec::EmberBloomBurnTicks, 3u);                                       // three seconds
    EXPECT_LT(AbilitySpec::EmberBloomRadius, 30.0f); // bounded inside the 30 f initial storm radius
    EXPECT_GT(AbilitySpec::EmberBloomRadius, 0.0f);
}

// --- U6: Ember into the second slot ranks up (C9 slot-1 rank-up nonblocker) ---

TEST(StormbreakAbility, EmberIntoSecondSlotRanksUp)
{
    Loadout::Board board;
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::GaleArc), Loadout::ShardResult::Equipped);    // slot 0
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::EmberBloom), Loadout::ShardResult::Equipped);  // slot 1 r1
    EXPECT_EQ(Loadout::SlotAt(board, 1).ability, Ability::EmberBloom);
    EXPECT_EQ(Loadout::SlotAt(board, 1).rank, 1u);
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::EmberBloom), Loadout::ShardResult::RankedUp);  // slot 1 r2
    EXPECT_EQ(Loadout::SlotAt(board, 1).rank, 2u);
    EXPECT_EQ(Loadout::SlotAt(board, 0).ability, Ability::GaleArc); // slot 0 untouched by the rank-up
}

// --- U7: a full board replaces the weakest slot, sparing the strong Gale Arc slot ---

TEST(StormbreakAbility, EmberReplacesWeakestNotGaleArc)
{
    Loadout::Board board;
    Loadout::ApplyShard(board, Ability::GaleArc);    // slot 0 -> r1
    Loadout::ApplyShard(board, Ability::GaleArc);    // slot 0 -> r2
    Loadout::ApplyShard(board, Ability::GaleArc);    // slot 0 -> r3
    Loadout::ApplyShard(board, Ability::EmberBloom); // slot 1 -> r1

    // Board full; the weakest slot (Ember r1 at slot 1) is overwritten, Gale Arc r3 spared.
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::Dewguard), Loadout::ShardResult::Replaced);
    EXPECT_EQ(Loadout::SlotAt(board, 0).ability, Ability::GaleArc);
    EXPECT_EQ(Loadout::SlotAt(board, 0).rank, Loadout::RankCap);
    EXPECT_EQ(Loadout::SlotAt(board, 1).ability, Ability::Dewguard);
    EXPECT_EQ(Loadout::SlotAt(board, 1).rank, 1u);
}
