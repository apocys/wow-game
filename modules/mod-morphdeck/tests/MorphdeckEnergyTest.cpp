/*
 * MorphDeck unit tests — Wind Curl energy math. Pure: no world, no database.
 */

#include "morphdeck_energy.h"
#include "gtest/gtest.h"

using namespace MorphDeck;

namespace
{
    constexpr EnergyRules RULES { 100, 35, 20 };
    constexpr uint32 T = 1700000000; // arbitrary unix time
}

// Arithmetic errors fail at compile time too.
static_assert(CurrentEnergy(0, 0, T, RULES) == 100);
static_assert(CurrentEnergy(30, T, T + 60, RULES) == 50);
static_assert(CurrentEnergy(30, T, T - 500, RULES) == 30);
static_assert(TrySpend(100, 0, T, RULES).ok && TrySpend(100, 0, T, RULES).energyAfter == 65);
static_assert(!TrySpend(30, T, T, RULES).ok);

TEST(MorphdeckEnergy, NeverWrittenIsFull)
{
    EXPECT_EQ(CurrentEnergy(100, 0, T, RULES), 100u);
    EXPECT_EQ(CurrentEnergy(0, 0, T, RULES), 100u);
}

TEST(MorphdeckEnergy, RegenIsFlooredAndCapped)
{
    EXPECT_EQ(CurrentEnergy(30, T, T, RULES), 30u);
    EXPECT_EQ(CurrentEnergy(30, T, T + 2, RULES), 30u);
    EXPECT_EQ(CurrentEnergy(30, T, T + 3, RULES), 31u);
    EXPECT_EQ(CurrentEnergy(30, T, T + 60, RULES), 50u);
    EXPECT_EQ(CurrentEnergy(30, T, T + 3600, RULES), 100u);
}

TEST(MorphdeckEnergy, ClockGoingBackwardsDoesNotUnderflow)
{
    EXPECT_EQ(CurrentEnergy(30, T, T - 500, RULES), 30u);
}

TEST(MorphdeckEnergy, StoredAboveLoweredMaxIsCapped)
{
    EXPECT_EQ(CurrentEnergy(250, T, T, RULES), 100u);
}

TEST(MorphdeckEnergy, HugeGapDoesNotOverflow)
{
    EXPECT_EQ(CurrentEnergy(30, 1, 4000000000u, RULES), 100u);
    EXPECT_EQ(CurrentEnergy(30, 1, 4000000000u, EnergyRules{ 10000, 35, 4000000000u }), 10000u);
}

TEST(MorphdeckEnergy, NoRegen)
{
    EXPECT_EQ(CurrentEnergy(30, T, T + 9999, EnergyRules{ 100, 35, 0 }), 30u);
}

TEST(MorphdeckEnergy, Spend)
{
    SpendResult first = TrySpend(100, 0, T, RULES);
    EXPECT_TRUE(first.ok);
    EXPECT_EQ(first.energyAfter, 65u);

    SpendResult second = TrySpend(65, T, T, RULES);
    EXPECT_TRUE(second.ok);
    EXPECT_EQ(second.energyAfter, 30u);

    SpendResult third = TrySpend(30, T, T, RULES);
    EXPECT_FALSE(third.ok);
    EXPECT_EQ(third.energyAfter, 30u);
}

TEST(MorphdeckEnergy, RegenAppliesBeforeSpend)
{
    SpendResult result = TrySpend(34, T, T + 3, RULES);
    EXPECT_TRUE(result.ok);
    EXPECT_EQ(result.energyAfter, 0u);
}

TEST(MorphdeckEnergy, ZeroCostAlwaysSucceeds)
{
    SpendResult result = TrySpend(10, T, T, EnergyRules{ 100, 0, 20 });
    EXPECT_TRUE(result.ok);
    EXPECT_EQ(result.energyAfter, 10u);
}

TEST(MorphdeckEnergy, CostEqualToMax)
{
    SpendResult result = TrySpend(100, T, T, EnergyRules{ 100, 100, 20 });
    EXPECT_TRUE(result.ok);
    EXPECT_EQ(result.energyAfter, 0u);
}
