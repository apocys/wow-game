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

#include "morphdeck_form.h"
#include "gtest/gtest.h"

using namespace MorphDeck;
using FormModel::Form;
using FormModel::ToggleVerdict;

// --- P2.1: the frozen slime display mapping is a contract, not a tunable ---

TEST(MorphdeckForm, FrozenSlimeDisplayMapping)
{
    // Display 470 = base display of model 81 (Slime.mdx) with the aqua-blue
    // skin (SlimeSkinAquaBlue). Deliberate design change 2026-07: the Mote
    // birth form is BLUE, not green. A change here invalidates the Phase 3/4
    // prerequisite "frozen slime display/scale" and must be deliberate.
    EXPECT_EQ(FormModel::SlimeDisplayId, 470u);
    EXPECT_FLOAT_EQ(FormModel::SlimeDisplayScale, 1.0f);
}

// --- P2.6 persistence: the DB token round-trips and unknown tokens are safe ---

TEST(MorphdeckForm, FormTokenRoundTrip)
{
    EXPECT_EQ(FormModel::ParseForm(FormModel::FormToken(Form::Slime)), Form::Slime);
    EXPECT_EQ(FormModel::ParseForm(FormModel::FormToken(Form::Human)), Form::Human);

    // The schema default 'Mote' and any corrupt/unknown token collapse to
    // Slime — the always-authorized birth identity, never Human.
    EXPECT_EQ(FormModel::ParseForm("Mote"), Form::Slime);
    EXPECT_EQ(FormModel::ParseForm(""), Form::Slime);
    EXPECT_EQ(FormModel::ParseForm("human"), Form::Slime); // case-exact only
    EXPECT_EQ(FormModel::ParseForm("Gargoyle"), Form::Slime);
}

// --- P2.5: the complete toggle rule table ---

TEST(MorphdeckForm, ToggleAllowedBothWaysWhenUnlockedAndUnencumbered)
{
    auto up = FormModel::EvaluateToggle(Form::Slime, true, true, false, false);
    EXPECT_TRUE(up.Allowed());
    EXPECT_EQ(up.target, Form::Human);

    auto down = FormModel::EvaluateToggle(Form::Human, true, true, false, false);
    EXPECT_TRUE(down.Allowed());
    EXPECT_EQ(down.target, Form::Slime);
}

TEST(MorphdeckForm, SpoofCannotReachHumanBeforeUnlock)
{
    // The unlock flag is the server-persisted spell-known fact. A client
    // request with humanUnlocked=false can never produce an Allowed verdict
    // toward Human — this is the acceptance line "cannot be spoofed".
    auto decision = FormModel::EvaluateToggle(Form::Slime, false, true, false, false);
    EXPECT_FALSE(decision.Allowed());
    EXPECT_EQ(decision.verdict, ToggleVerdict::NotUnlocked);

    // But the reverse direction (Human -> Slime) never needs the unlock:
    // returning to the birth form is always authorized when unencumbered.
    auto back = FormModel::EvaluateToggle(Form::Human, false, true, false, false);
    EXPECT_TRUE(back.Allowed());
    EXPECT_EQ(back.target, Form::Slime);
}

TEST(MorphdeckForm, DeathCombatAndMountEachLockTheToggle)
{
    // Dead: locked regardless of unlock state, in both directions.
    EXPECT_EQ(FormModel::EvaluateToggle(Form::Slime, true, false, false, false).verdict,
        ToggleVerdict::DeadLocked);
    EXPECT_EQ(FormModel::EvaluateToggle(Form::Human, true, false, false, false).verdict,
        ToggleVerdict::DeadLocked);

    // In combat: locked.
    EXPECT_EQ(FormModel::EvaluateToggle(Form::Slime, true, true, true, false).verdict,
        ToggleVerdict::CombatLocked);

    // Mounted: locked.
    EXPECT_EQ(FormModel::EvaluateToggle(Form::Human, true, true, false, true).verdict,
        ToggleVerdict::MountLocked);

    // Priority is documented and stable: death > combat > mount > unlock,
    // so feedback never reports a lesser reason while a greater one holds.
    EXPECT_EQ(FormModel::EvaluateToggle(Form::Slime, false, false, true, true).verdict,
        ToggleVerdict::DeadLocked);
    EXPECT_EQ(FormModel::EvaluateToggle(Form::Slime, false, true, true, true).verdict,
        ToggleVerdict::CombatLocked);
    EXPECT_EQ(FormModel::EvaluateToggle(Form::Slime, false, true, false, true).verdict,
        ToggleVerdict::MountLocked);
}

// --- P2.2/P2.5 reapply: the persisted flag fully determines the display ---

TEST(MorphdeckForm, ReapplyDerivesDisplayFromFlagOnly)
{
    auto slime = FormModel::ReapplyDecision(Form::Slime);
    EXPECT_TRUE(slime.morph);
    EXPECT_FALSE(slime.demorph);

    auto human = FormModel::ReapplyDecision(Form::Human);
    EXPECT_FALSE(human.morph);
    EXPECT_TRUE(human.demorph);
}
