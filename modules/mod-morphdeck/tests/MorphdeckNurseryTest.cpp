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

#include "morphdeck_nursery.h"
#include "gtest/gtest.h"

using namespace MorphDeck;

// --- P3.1: the chain ids and their DB counterparts are a frozen contract ---

TEST(MorphdeckNursery, ChainIdsMatchWorldSql)
{
    // These values mirror 2026_07_21_01_morphdeck_sky_nursery_chain.sql.
    // A change on either side without the other is a content bug.
    EXPECT_EQ(Nursery::QuestWardensTest, 900001u);
    EXPECT_EQ(Nursery::QuestFadingNests, 900002u);
    EXPECT_EQ(Nursery::QuestHeraldOfHunger, 900003u);
    EXPECT_EQ(Nursery::QuestFirstForge, 900004u);
    EXPECT_EQ(Nursery::QuestSkyNestAlpha, 900005u);
    EXPECT_EQ(Nursery::QuestFirstFall, 900006u);

    EXPECT_EQ(Nursery::NpcWarden, 900111u);
    EXPECT_EQ(Nursery::NpcFadingNest, 900112u);
    EXPECT_EQ(Nursery::NpcSableGaunt, 900113u);
    EXPECT_EQ(Nursery::NpcForgeWarden, 900114u);
    EXPECT_EQ(Nursery::NpcSkyNestAlpha, 900115u);
}

// --- Module-range collision guard: new entries must not reuse pinned ids ---

TEST(MorphdeckNursery, NewEntriesAvoidPinnedModuleRange)
{
    // Ids pinned by earlier phases (StormbreakGateTest pins the same set):
    // 900000-900003 legacy, 900100-900110 rival roster, 900111 Warden.
    for (uint32 used : { 900000u, 900001u, 900002u, 900003u,
        900100u, 900101u, 900102u, 900103u, 900104u, 900105u,
        900106u, 900107u, 900108u, 900109u, 900110u, 900111u })
    {
        EXPECT_NE(Nursery::NpcFadingNest, used);
        EXPECT_NE(Nursery::NpcSableGaunt, used);
        EXPECT_NE(Nursery::NpcForgeWarden, used);
        EXPECT_NE(Nursery::NpcSkyNestAlpha, used);
    }
}

// --- P3.4: strict ordering — every link requires exactly its predecessor ---

TEST(MorphdeckNursery, ChainOrderingIsStrictAndComplete)
{
    // The opener has no prerequisite inside the model (its own PrevQuestID,
    // 900001's completion, is the Phase 2 quest — the DB carries that link).
    EXPECT_EQ(Nursery::PrevInChain(Nursery::QuestWardensTest), 0u);

    EXPECT_EQ(Nursery::PrevInChain(Nursery::QuestFadingNests), Nursery::QuestWardensTest);
    EXPECT_EQ(Nursery::PrevInChain(Nursery::QuestHeraldOfHunger), Nursery::QuestFadingNests);
    EXPECT_EQ(Nursery::PrevInChain(Nursery::QuestFirstForge), Nursery::QuestHeraldOfHunger);
    EXPECT_EQ(Nursery::PrevInChain(Nursery::QuestSkyNestAlpha), Nursery::QuestFirstForge);
    EXPECT_EQ(Nursery::PrevInChain(Nursery::QuestFirstFall), Nursery::QuestSkyNestAlpha);

    // Non-chain quests resolve to 0, matching quest_template_addon semantics.
    EXPECT_EQ(Nursery::PrevInChain(0u), 0u);
    EXPECT_EQ(Nursery::PrevInChain(12345u), 0u);
}

TEST(MorphdeckNursery, ChainMembershipIsExact)
{
    for (uint32 quest : Nursery::ChainQuests)
        EXPECT_TRUE(Nursery::IsChainQuest(quest));

    EXPECT_FALSE(Nursery::IsChainQuest(0u));
    EXPECT_FALSE(Nursery::IsChainQuest(900007u));
    EXPECT_FALSE(Nursery::IsChainQuest(900111u)); // an NPC id is not a quest id
}

// --- P3.4 credit model: exactly one scripted (gossip-credit) objective ---

TEST(MorphdeckNursery, OnlyTheNestIsGossipCredit)
{
    // The Fading Nest is the single scripted objective; every other beat is
    // a native delivery or kill objective, so no custom credit code exists
    // to double-grant (the documented no-double-credit acceptance).
    EXPECT_TRUE(Nursery::IsGossipCreditNpc(Nursery::NpcFadingNest));

    EXPECT_FALSE(Nursery::IsGossipCreditNpc(Nursery::NpcWarden));
    EXPECT_FALSE(Nursery::IsGossipCreditNpc(Nursery::NpcSableGaunt));
    EXPECT_FALSE(Nursery::IsGossipCreditNpc(Nursery::NpcForgeWarden));
    EXPECT_FALSE(Nursery::IsGossipCreditNpc(Nursery::NpcSkyNestAlpha));
}
