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

#include "stormbreak_progression.h"
#include "gtest/gtest.h"

#include <limits>

using namespace Stormbreak::Progression;

namespace
{
constexpr uint32 U32Max = std::numeric_limits<uint32>::max();
}

// --- Generic capped-heal arithmetic (shared by model HP growth and live Unit motes) ---

TEST(StormbreakCappedHeal, HealBelowMaxAddsAmount)
{
    EXPECT_EQ(CappedHeal(100, 148, 40), 140u);
    EXPECT_EQ(CappedHeal(0, 100, 40), 40u);
}

TEST(StormbreakCappedHeal, HealClampsToMax)
{
    EXPECT_EQ(CappedHeal(120, 148, 40), 148u);
    EXPECT_EQ(CappedHeal(148, 148, 40), 148u); // already full stays full
    EXPECT_EQ(CappedHeal(90, 100, 500), 100u);
}

TEST(StormbreakCappedHeal, HealNeverWrapsPastCeiling)
{
    // Saturating add inside CappedHeal must not overflow before the clamp is applied.
    EXPECT_EQ(CappedHeal(U32Max - 5, U32Max, 100), U32Max);
}

TEST(StormbreakSaturatingAdd, AddsNormallyAndSaturates)
{
    EXPECT_EQ(SaturatingAdd(10, 20), 30u);
    EXPECT_EQ(SaturatingAdd(0, 0), 0u);
    EXPECT_EQ(SaturatingAdd(U32Max - 10, 10), U32Max);
    EXPECT_EQ(SaturatingAdd(U32Max - 10, 50), U32Max);
    EXPECT_EQ(SaturatingAdd(U32Max, 1), U32Max);
}

// --- XP thresholds and level cap ---

TEST(StormbreakProgression, XpBelowThresholdDoesNotLevel)
{
    Model model;
    Advance(model, 24); // one short of the level-2 bar (25)
    EXPECT_EQ(model.level, 1u);
    EXPECT_EQ(model.xp, 24u);
    EXPECT_EQ(model.maxHp, BaseMaxHp);
}

TEST(StormbreakProgression, XpThresholdsAdvanceOneLevelAtATime)
{
    Model model;
    Advance(model, 25); // exactly the level-2 bar
    EXPECT_EQ(model.level, 2u);
    Advance(model, 35); // cumulative 60 == level-3 bar
    EXPECT_EQ(model.level, 3u);
    Advance(model, 45); // cumulative 105 == level-4 bar
    EXPECT_EQ(model.level, 4u);
    EXPECT_EQ(model.xp, 105u);
}

TEST(StormbreakProgression, LargeGrantStopsAtLevelCap)
{
    Model model;
    Advance(model, 160); // enough in a single grant to reach the cap
    EXPECT_EQ(model.level, LevelCap);
    EXPECT_EQ(model.maxHp, BaseMaxHp + (LevelCap - 1) * HpPerLevel); // 100 + 4*12 = 148

    Advance(model, 1000); // already capped — no further level growth
    EXPECT_EQ(model.level, LevelCap);
    EXPECT_EQ(model.maxHp, 148u);
}

// --- Model HP level growth and saturation ---

TEST(StormbreakProgression, FullHealthModelTopsOffEachLevel)
{
    Model model; // full: hp == maxHp == 100
    Advance(model, 25);
    EXPECT_EQ(model.maxHp, BaseMaxHp + HpPerLevel); // 112
    EXPECT_EQ(model.hp, model.maxHp);               // stays topped off
}

TEST(StormbreakProgression, WoundedModelHealsByHpPerLevelNotToFull)
{
    Model model;
    model.hp = 50; // wounded
    Advance(model, 25);
    EXPECT_EQ(model.maxHp, 112u);
    EXPECT_EQ(model.hp, 62u); // 50 + 12, still below the new ceiling
}

TEST(StormbreakProgression, HpNeverExceedsGrownMaxAcrossManyLevels)
{
    Model model;
    Advance(model, 160); // straight to the cap
    EXPECT_EQ(model.maxHp, 148u);
    EXPECT_LE(model.hp, model.maxHp);
    EXPECT_EQ(model.hp, 148u); // began full, so tops off at every step
}

TEST(StormbreakProgression, XpSaturatesAtCeiling)
{
    Model model;
    model.level = LevelCap; // capped: no level growth, only the xp counter accumulates
    model.xp = U32Max - 2;
    Advance(model, 10);
    EXPECT_EQ(model.xp, U32Max);
    EXPECT_EQ(model.level, LevelCap);
    EXPECT_EQ(model.maxHp, BaseMaxHp); // untouched — never advanced
}
