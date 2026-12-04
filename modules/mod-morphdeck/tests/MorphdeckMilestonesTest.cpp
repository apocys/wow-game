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

#include "morphdeck_creatures.h"
#include "morphdeck_milestones.h"
#include "gtest/gtest.h"

#include <set>

using namespace MorphDeck;

// --- P8.7: the milestone table is a frozen contract mirrored by world SQL ---

TEST(MorphdeckMilestones, TableIsAscendingAndEndsAtFullDeck)
{
    uint32 prev = 0;
    for (Milestones::Def const& def : Milestones::Table)
    {
        EXPECT_GT(def.cards, prev) << def.titleName;
        prev = def.cards;
    }
    // The last milestone is the complete roster — collect-them-all.
    EXPECT_EQ(Milestones::Table.back().cards, Creatures::RosterSize);
}

TEST(MorphdeckMilestones, QuestIdsAreUniqueAndInModuleRange)
{
    std::set<uint32> ids;
    for (Milestones::Def const& def : Milestones::Table)
    {
        EXPECT_TRUE(ids.insert(def.markerQuestId).second) << def.titleName;
        EXPECT_TRUE(ids.insert(def.unlockQuestId).second) << def.titleName;
        // Module quest range, clear of the story chains (900001–900014).
        EXPECT_GE(def.markerQuestId, 900020u);
        EXPECT_LE(def.unlockQuestId, 900027u);
        // Convention: unlock = marker + 1 (mirrors the SQL pairing).
        EXPECT_EQ(def.unlockQuestId, def.markerQuestId + 1) << def.titleName;
    }
}

TEST(MorphdeckMilestones, TitleIdsAreFrozen335ClientEntries)
{
    // Evidenced against the live CharTitles.dbc: 81 Seeker, 172 Patient,
    // 125 Loremaster, 141 Immortal. Frozen — a change here means the SQL
    // and every existing character's granted titles drift.
    ASSERT_EQ(Milestones::Table.size(), 4u);
    EXPECT_EQ(Milestones::Table[0].titleId, 81u);
    EXPECT_EQ(Milestones::Table[1].titleId, 172u);
    EXPECT_EQ(Milestones::Table[2].titleId, 125u);
    EXPECT_EQ(Milestones::Table[3].titleId, 141u);
}

TEST(MorphdeckMilestones, ReachedIsInclusiveAtThreshold)
{
    Milestones::Def const& first = Milestones::Table.front();
    EXPECT_FALSE(Milestones::Reached(first, first.cards - 1));
    EXPECT_TRUE(Milestones::Reached(first, first.cards));
    EXPECT_TRUE(Milestones::Reached(first, Creatures::RosterSize));
}
