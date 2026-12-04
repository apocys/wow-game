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

#include "morphdeck_absorb.h"
#include "morphdeck_creatures.h"
#include "gtest/gtest.h"

#include <set>

using namespace MorphDeck;

// --- P4.1/P4.2: the roster is a frozen contract mirrored by world SQL ---

TEST(MorphdeckCreatures, RosterIsTheFullDeck)
{
    EXPECT_EQ(Creatures::Roster.size(), Creatures::RosterSize);
    EXPECT_EQ(Creatures::RosterSize, 138u);
    EXPECT_EQ(Creatures::RegistryVersion, 2u);
}

TEST(MorphdeckCreatures, PurrliKeepsItsFrozenPhase1Identity)
{
    Creatures::CreatureDef const* purrli = Creatures::FindByCardId(1);
    ASSERT_NE(purrli, nullptr);
    // Frozen Phase 1 constants (morphdeck_state.h): entry 900001, card 1,
    // fragment 900101 — repeated literally so this test stays core-free.
    EXPECT_EQ(purrli->entry, 900001u);
    EXPECT_EQ(purrli->cardId, 1u);
    EXPECT_EQ(purrli->fragmentId, 900101u);
    EXPECT_STREQ(purrli->name, "Purrli");
    EXPECT_STREQ(purrli->fragmentName, "Wind Curl");
}

TEST(MorphdeckCreatures, IdsAreUniqueAndOrdered)
{
    std::set<uint32> cards, entries, fragments;
    for (Creatures::CreatureDef const& def : Creatures::Roster)
    {
        EXPECT_TRUE(cards.insert(def.cardId).second) << def.name;
        EXPECT_TRUE(entries.insert(def.entry).second) << def.name;
        EXPECT_TRUE(fragments.insert(def.fragmentId).second) << def.name;
    }
    // Card ids are exactly 1..12 (collection slot order).
    EXPECT_EQ(*cards.begin(), 1u);
    EXPECT_EQ(*cards.rbegin(), Creatures::RosterSize);
}

TEST(MorphdeckCreatures, NewEntriesAvoidPinnedModuleRange)
{
    // Pinned by earlier phases: 900000-900003 legacy, 900100-900110 rival
    // roster, 900111 Warden, 900112-900115 nursery chain NPCs.
    for (Creatures::CreatureDef const& def : Creatures::Roster)
    {
        if (def.entry == 900001u) // frozen Phase 1 exception (Purrli)
            continue;
        EXPECT_GT(def.entry, 900115u) << def.name;
        // Cards 2..12 live in 900116..900126; the full-roster expansion
        // (cards 13..138) occupies 900300..900425 — both clear of the pinned
        // 900127..900199 range reserved for chain/act NPCs.
        EXPECT_TRUE(def.entry < 900127u || (def.entry >= 900300u && def.entry <= 900425u)) << def.name;
    }
}

TEST(MorphdeckCreatures, LookupsAgree)
{
    for (Creatures::CreatureDef const& def : Creatures::Roster)
    {
        EXPECT_EQ(Creatures::FindByEntry(def.entry), &def);
        EXPECT_EQ(Creatures::FindByCardId(def.cardId), &def);
        EXPECT_TRUE(Creatures::IsRosterEntry(def.entry));
    }
    EXPECT_EQ(Creatures::FindByEntry(0u), nullptr);
    EXPECT_EQ(Creatures::FindByEntry(900111u), nullptr); // the Warden is not absorbable
    EXPECT_EQ(Creatures::FindByEntry(900115u), nullptr); // nor the alpha
    EXPECT_FALSE(Creatures::IsRosterEntry(12345u));
}

TEST(MorphdeckCreatures, EveryRowIsRenderableAndNamed)
{
    for (Creatures::CreatureDef const& def : Creatures::Roster)
    {
        EXPECT_GT(def.displayId, 0u) << def.name;
        EXPECT_GT(def.scale, 0.0f) << def.name;
        EXPECT_LE(def.scale, 2.0f) << def.name; // Primordia (legendary) renders at 1.6
        EXPECT_STRNE(def.name, "");
        EXPECT_STRNE(def.family, "");
        EXPECT_STRNE(def.fragmentName, "");
        EXPECT_STRNE(def.lore, "");
    }
}

// --- P4.4: the Weakened mark rules ---

TEST(MorphdeckAbsorb, WeakenedRequiresRosterPlayerAndThreshold)
{
    // In-threshold player damage against a roster creature marks it.
    EXPECT_TRUE(Absorb::MarksWeakened(true, true, Absorb::WeakenedHealthPct));
    EXPECT_TRUE(Absorb::MarksWeakened(true, true, 1u));

    // Killing blows (projected 0) never mark — death erases.
    EXPECT_FALSE(Absorb::MarksWeakened(true, true, 0u));
    // Above threshold: still resisting.
    EXPECT_FALSE(Absorb::MarksWeakened(true, true, Absorb::WeakenedHealthPct + 1));
    // Non-roster victims and non-player attackers never mark.
    EXPECT_FALSE(Absorb::MarksWeakened(false, true, 10u));
    EXPECT_FALSE(Absorb::MarksWeakened(true, false, 10u));
}

TEST(MorphdeckAbsorb, MarkFreshnessWindowIsExactAndWrapSafe)
{
    EXPECT_TRUE(Absorb::MarkFresh(1000u, 1000u));
    EXPECT_TRUE(Absorb::MarkFresh(1000u, 1000u + Absorb::WeakenedWindowMs));
    EXPECT_FALSE(Absorb::MarkFresh(1000u, 1001u + Absorb::WeakenedWindowMs));

    // Game-time counter wrap: a mark placed just before wrap stays fresh
    // just after it (unsigned subtraction).
    uint32 const nearWrap = 0xFFFFFF00u;
    EXPECT_TRUE(Absorb::MarkFresh(nearWrap, nearWrap + 0x200u));
}

// --- P4.4/P4.5: the absorb verdict table (order is part of the contract) ---

namespace
{
    Absorb::Request HappyPath()
    {
        Absorb::Request request;
        request.hasTarget = true;
        request.isRosterEntry = true;
        request.targetAlive = true;
        request.tapEligible = true;
        request.weakenedFresh = true;
        request.casterAlive = true;
        request.ownsCard = false;
        request.fragmentsSaturated = false;
        return request;
    }
}

TEST(MorphdeckAbsorb, FirstAbsorbGrantsCard)
{
    EXPECT_EQ(Absorb::Evaluate(HappyPath()), Absorb::Verdict::GrantCard);
    EXPECT_TRUE(Absorb::Grants(Absorb::Verdict::GrantCard));
}

TEST(MorphdeckAbsorb, RepeatAbsorbIsFragmentOnly)
{
    Absorb::Request request = HappyPath();
    request.ownsCard = true;
    EXPECT_EQ(Absorb::Evaluate(request), Absorb::Verdict::GrantFragmentOnly);
    EXPECT_TRUE(Absorb::Grants(Absorb::Verdict::GrantFragmentOnly));
}

TEST(MorphdeckAbsorb, EveryDocumentedFailureHasItsVerdict)
{
    {
        Absorb::Request request = HappyPath();
        request.hasTarget = false;
        EXPECT_EQ(Absorb::Evaluate(request), Absorb::Verdict::NoTarget);
    }
    {
        Absorb::Request request = HappyPath();
        request.isRosterEntry = false;
        EXPECT_EQ(Absorb::Evaluate(request), Absorb::Verdict::NotRosterCreature);
    }
    {
        Absorb::Request request = HappyPath();
        request.casterAlive = false;
        EXPECT_EQ(Absorb::Evaluate(request), Absorb::Verdict::CasterDead);
    }
    {
        // Death-before-absorb: erased, not preserved.
        Absorb::Request request = HappyPath();
        request.targetAlive = false;
        EXPECT_EQ(Absorb::Evaluate(request), Absorb::Verdict::TargetDead);
    }
    {
        // Invalid owner: someone else's tap.
        Absorb::Request request = HappyPath();
        request.tapEligible = false;
        EXPECT_EQ(Absorb::Evaluate(request), Absorb::Verdict::TargetNotYours);
    }
    {
        // Never weakened, or the mark expired/cleared.
        Absorb::Request request = HappyPath();
        request.weakenedFresh = false;
        EXPECT_EQ(Absorb::Evaluate(request), Absorb::Verdict::NotWeakened);
    }
    {
        // Anti-farm saturation only bites on the fragment-only path.
        Absorb::Request request = HappyPath();
        request.ownsCard = true;
        request.fragmentsSaturated = true;
        EXPECT_EQ(Absorb::Evaluate(request), Absorb::Verdict::FragmentsSaturated);
    }
}

TEST(MorphdeckAbsorb, SaturationNeverBlocksTheFirstCard)
{
    // A first-time absorb with a (hypothetically) saturated fragment row
    // still grants the card — the cap protects farming, not discovery.
    Absorb::Request request = HappyPath();
    request.fragmentsSaturated = true;
    EXPECT_EQ(Absorb::Evaluate(request), Absorb::Verdict::GrantCard);
}

TEST(MorphdeckAbsorb, NoFailureVerdictGrants)
{
    for (Absorb::Verdict verdict : {
        Absorb::Verdict::NoTarget, Absorb::Verdict::NotRosterCreature,
        Absorb::Verdict::TargetDead, Absorb::Verdict::TargetNotYours,
        Absorb::Verdict::NotWeakened, Absorb::Verdict::CasterDead,
        Absorb::Verdict::FragmentsSaturated })
        EXPECT_FALSE(Absorb::Grants(verdict));
}
