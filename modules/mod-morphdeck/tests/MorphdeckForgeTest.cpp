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
#include "morphdeck_forge.h"
#include "gtest/gtest.h"

#include <set>

using namespace MorphDeck;

// --- Phase 5 v0: the recipe table is a frozen, server-validated contract ---

TEST(MorphdeckForge, RecipeIdsAndSpellsAreUnique)
{
    std::set<uint32> ids, spells;
    for (Forge::Recipe const& r : Forge::Table)
    {
        EXPECT_TRUE(ids.insert(r.recipeId).second) << r.name;
        EXPECT_TRUE(spells.insert(r.spellId).second) << r.name;
        EXPECT_GE(r.fragmentCost, 1u) << r.name;
        EXPECT_NE(r.spellId, 0u) << r.name;
    }
}

TEST(MorphdeckForge, EveryRecipeConsumesARosterFragment)
{
    // A recipe whose fragment no creature drops could never be crafted.
    for (Forge::Recipe const& r : Forge::Table)
    {
        bool dropped = false;
        for (Creatures::CreatureDef const& c : Creatures::Roster)
            if (c.fragmentId == r.fragmentId)
                dropped = true;
        EXPECT_TRUE(dropped) << r.name << " fragment " << r.fragmentId;
    }
}

TEST(MorphdeckForge, WindCurlIsTheFirstRecipeAndCostsOnePurrliFragment)
{
    Forge::Recipe const* wc = Forge::Find(1);
    ASSERT_NE(wc, nullptr);
    EXPECT_STREQ(wc->name, "Wind Curl");
    EXPECT_EQ(wc->fragmentId, 900101u); // FRAGMENT_WIND_CURL, granted by the first Purrli absorb
    EXPECT_EQ(wc->fragmentCost, 1u);   // the 10-15 min journey row: one absorb → one craft
}

TEST(MorphdeckForge, LookupsRejectUnknownIds)
{
    EXPECT_EQ(Forge::Find(0), nullptr);
    EXPECT_EQ(Forge::Find(999), nullptr);
    EXPECT_EQ(Forge::FindBySpell(1), nullptr);
    EXPECT_EQ(Forge::FindBySpell(5708)->recipeId, 1u);
}

TEST(MorphdeckForge, CraftVerdictOrder)
{
    Forge::Recipe const* wc = Forge::Find(1);
    EXPECT_EQ(Forge::EvaluateCraft(nullptr, false, 99), Forge::CraftVerdict::UnknownRecipe);
    EXPECT_EQ(Forge::EvaluateCraft(wc, true, 99), Forge::CraftVerdict::AlreadyCrafted);
    EXPECT_EQ(Forge::EvaluateCraft(wc, false, 0), Forge::CraftVerdict::NotEnoughFragments);
    EXPECT_EQ(Forge::EvaluateCraft(wc, false, 1), Forge::CraftVerdict::Ok);
    // Costlier recipes need the full amount, not just "some".
    Forge::Recipe const* rt = Forge::Find(3);
    ASSERT_NE(rt, nullptr);
    EXPECT_EQ(Forge::EvaluateCraft(rt, false, rt->fragmentCost - 1), Forge::CraftVerdict::NotEnoughFragments);
    EXPECT_EQ(Forge::EvaluateCraft(rt, false, rt->fragmentCost), Forge::CraftVerdict::Ok);
}

TEST(MorphdeckForge, VerdictTextIsNeverEmpty)
{
    for (auto v : { Forge::CraftVerdict::Ok, Forge::CraftVerdict::UnknownRecipe,
                    Forge::CraftVerdict::AlreadyCrafted, Forge::CraftVerdict::NotEnoughFragments })
        EXPECT_STRNE(Forge::VerdictText(v), "");
}
