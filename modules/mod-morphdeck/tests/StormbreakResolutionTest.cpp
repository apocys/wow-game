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

#include "stormbreak_resolution.h"
#include "gtest/gtest.h"

using namespace Stormbreak;

namespace
{
// A full six-contestant match: the player (slot 0) plus five rivals (slots 1..5).
Resolution::Match FullMatch()
{
    Resolution::Match match;
    for (uint32 slot = 0; slot < Resolution::ContestantCount; ++slot)
        Resolution::Register(match, slot);
    return match;
}
}

// --- U25: placement counts down from the field size; the sole survivor is crowned first (AC-04) ---

TEST(StormbreakResolution, PlacementSequenceCountsDownToTheCrown)
{
    Resolution::Match match = FullMatch();
    EXPECT_EQ(Resolution::Remaining(match), 6u);

    // Rivals fall one by one: the first out of six places 6th, the next 5th, ... the last rival 2nd.
    for (uint32 victim = 5; victim >= 1; --victim)
    {
        uint32 const aliveBefore = Resolution::Remaining(match);
        Resolution::Elimination const result = Resolution::Eliminate(match, victim, Resolution::PlayerSlot);
        EXPECT_TRUE(result.fresh);
        EXPECT_EQ(result.placement, aliveBefore);
        EXPECT_EQ(result.remaining, aliveBefore - 1);
        EXPECT_FALSE(Resolution::IsAlive(match, victim));
    }

    // The player is the sole living contestant: victory, placement 1, exactly once.
    EXPECT_TRUE(Resolution::SoleSurvivor(match, Resolution::PlayerSlot));
    EXPECT_EQ(Resolution::Crown(match, Resolution::PlayerSlot), 1u);
    EXPECT_EQ(Resolution::Remaining(match), 0u);
    EXPECT_EQ(match.eliminations[Resolution::PlayerSlot], 5u);
}

// --- U26: the same elimination can never decrement remaining twice (AC-05, AC-13 #7) ---

TEST(StormbreakResolution, DuplicateEliminationNeverDecrementsTwice)
{
    Resolution::Match match = FullMatch();

    Resolution::Elimination const first = Resolution::Eliminate(match, 3, Resolution::PlayerSlot);
    EXPECT_TRUE(first.fresh);
    EXPECT_EQ(first.placement, 6u);
    EXPECT_EQ(first.remaining, 5u);

    // A re-delivered death of the same contestant mutates nothing: not fresh, no new placement,
    // remaining unchanged, and the killer is not credited a second elimination.
    Resolution::Elimination const repeat = Resolution::Eliminate(match, 3, Resolution::PlayerSlot);
    EXPECT_FALSE(repeat.fresh);
    EXPECT_EQ(repeat.placement, Resolution::NoPlacement);
    EXPECT_EQ(repeat.remaining, 5u);
    EXPECT_EQ(match.placement[3], 6u);
    EXPECT_EQ(match.eliminations[Resolution::PlayerSlot], 1u);
}

// --- U27: elimination credit — real contestant killers only (AC-04 "eliminations") ---

TEST(StormbreakResolution, KillerCreditRules)
{
    Resolution::Match match = FullMatch();

    // A registered killer other than the victim is credited.
    EXPECT_TRUE(Resolution::Eliminate(match, 1, Resolution::PlayerSlot).fresh);
    EXPECT_EQ(match.eliminations[Resolution::PlayerSlot], 1u);

    // An unattributed death (storm, environment, unknown) eliminates but credits nobody.
    EXPECT_TRUE(Resolution::Eliminate(match, 2, Resolution::UnattributedSlot).fresh);

    // A self-kill (a rival burned by its own storm-tick attribution) eliminates but never
    // credits the victim an elimination of itself.
    EXPECT_TRUE(Resolution::Eliminate(match, 3, 3).fresh);
    EXPECT_EQ(match.eliminations[3], 0u);

    // A rival killer is credited on its own slot, independent of the player's tally.
    EXPECT_TRUE(Resolution::Eliminate(match, 4, 5).fresh);
    EXPECT_EQ(match.eliminations[5], 1u);
    EXPECT_EQ(match.eliminations[Resolution::PlayerSlot], 1u);
}

// --- U28: invalid victims are rejected without mutation; partial fields count correctly ---

TEST(StormbreakResolution, InvalidVictimsRejectedAndPartialFieldsCount)
{
    // Only three of five rivals summoned: the field is player + 3 = 4 contestants.
    Resolution::Match match;
    Resolution::Register(match, Resolution::PlayerSlot);
    for (uint32 slot = 1; slot <= 3; ++slot)
        Resolution::Register(match, slot);
    EXPECT_EQ(Resolution::Remaining(match), 4u);

    // An unregistered slot, an out-of-range slot, and a double registration all reject.
    EXPECT_FALSE(Resolution::Eliminate(match, 4, Resolution::PlayerSlot).fresh);
    EXPECT_FALSE(Resolution::Eliminate(match, Resolution::ContestantCount, Resolution::PlayerSlot).fresh);
    EXPECT_FALSE(Resolution::Register(match, 2));
    EXPECT_EQ(Resolution::Remaining(match), 4u);
    EXPECT_EQ(match.eliminations[Resolution::PlayerSlot], 0u);

    // Placement starts from the actual field size, not the nominal six.
    Resolution::Elimination const result = Resolution::Eliminate(match, 1, Resolution::PlayerSlot);
    EXPECT_TRUE(result.fresh);
    EXPECT_EQ(result.placement, 4u);
    EXPECT_EQ(result.remaining, 3u);
}

// --- U29: player defeat records the player's placement at the moment of death (AC-04) ---

TEST(StormbreakResolution, PlayerDefeatPlacementAtMomentOfDeath)
{
    Resolution::Match match = FullMatch();
    EXPECT_TRUE(Resolution::Eliminate(match, 1, Resolution::PlayerSlot).fresh);
    EXPECT_TRUE(Resolution::Eliminate(match, 2, Resolution::UnattributedSlot).fresh);

    // Four contestants stood when the player fell: the player places 4th.
    Resolution::Elimination const defeat =
        Resolution::Eliminate(match, Resolution::PlayerSlot, Resolution::UnattributedSlot);
    EXPECT_TRUE(defeat.fresh);
    EXPECT_EQ(defeat.placement, 4u);
    EXPECT_EQ(defeat.remaining, 3u);

    // Multiple rivals still stand — nobody is a sole survivor and nobody is crowned.
    for (uint32 slot = 0; slot < Resolution::ContestantCount; ++slot)
        EXPECT_FALSE(Resolution::SoleSurvivor(match, slot));
    EXPECT_EQ(Resolution::Crown(match, 3), Resolution::NoPlacement);
}

// --- U30: the crown is granted exactly once and only to a sole survivor (AC-04 "settles once") ---

TEST(StormbreakResolution, CrownExactlyOnceAndOnlySoleSurvivor)
{
    Resolution::Match match = FullMatch();

    // No crown while more than one contestant stands.
    EXPECT_EQ(Resolution::Crown(match, Resolution::PlayerSlot), Resolution::NoPlacement);

    for (uint32 victim = 1; victim <= 5; ++victim)
        Resolution::Eliminate(match, victim, Resolution::UnattributedSlot);

    // An eliminated contestant can never be crowned; the sole survivor is, exactly once.
    EXPECT_EQ(Resolution::Crown(match, 5), Resolution::NoPlacement);
    EXPECT_EQ(Resolution::Crown(match, Resolution::PlayerSlot), 1u);
    EXPECT_EQ(match.placement[Resolution::PlayerSlot], 1u);
    EXPECT_EQ(Resolution::Crown(match, Resolution::PlayerSlot), Resolution::NoPlacement);
}
