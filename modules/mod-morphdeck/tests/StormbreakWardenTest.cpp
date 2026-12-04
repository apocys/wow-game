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

#include "stormbreak_warden.h"
#include "gtest/gtest.h"

#include <limits>

using namespace Stormbreak;

// --- U37: the documented Craggleam pulse contract — 12 damage, 6 s, telegraph first ---

TEST(StormbreakWarden, PulseContract)
{
    // The shipped production numbers (AC-09): a change here is a deliberate design change.
    EXPECT_EQ(Warden::PulseIntervalMs, 6000u);
    EXPECT_EQ(Warden::TelegraphLeadMs, 2000u);
    EXPECT_EQ(Warden::PulseDamage, 12u);
    EXPECT_FLOAT_EQ(Warden::PulseRange, 5.0f);

    // The telegraph lands strictly inside the cycle, so it always precedes its pulse.
    EXPECT_LT(Warden::TelegraphAtMs, Warden::PulseIntervalMs);
    EXPECT_EQ(Warden::TelegraphAtMs, Warden::PulseIntervalMs - Warden::TelegraphLeadMs);
}

// --- U38: the cadence — telegraph at 4 s, pulse at 6 s, repeating identically ---

TEST(StormbreakWarden, CadenceTelegraphsThenPulsesEverySixSeconds)
{
    Warden::Cycle cycle;
    // Two full cycles in 500 ms steps: exactly one Telegraph then one Pulse per cycle,
    // at the documented offsets, and the second cycle repeats the first exactly.
    for (int repeat = 0; repeat < 2; ++repeat)
    {
        uint32 elapsed = 0;
        while (elapsed < Warden::PulseIntervalMs)
        {
            Warden::Cue const cue = Warden::Advance(cycle, 500);
            elapsed += 500;
            if (elapsed == Warden::TelegraphAtMs)
                EXPECT_EQ(cue, Warden::Cue::Telegraph);
            else if (elapsed == Warden::PulseIntervalMs)
                EXPECT_EQ(cue, Warden::Cue::Pulse);
            else
                EXPECT_EQ(cue, Warden::Cue::None);
        }
    }
}

// --- U39: at most one cue per call, telegraph never skipped, stalls never burst ---

TEST(StormbreakWarden, StalledTicksStayBounded)
{
    // A huge stall (many cycles' worth) yields exactly ONE telegraph, then ONE pulse
    // on the following call, then a fresh cycle — never a burst of catch-up pulses.
    Warden::Cycle cycle;
    EXPECT_EQ(Warden::Advance(cycle, 10 * Warden::PulseIntervalMs), Warden::Cue::Telegraph);
    EXPECT_EQ(Warden::Advance(cycle, 0), Warden::Cue::Pulse);
    EXPECT_EQ(Warden::Advance(cycle, 500), Warden::Cue::None);
    EXPECT_EQ(cycle.elapsedMs, 500u);

    // Saturation guard: repeated maximal diffs can never wrap the accumulator.
    Warden::Cycle saturated;
    (void) Warden::Advance(saturated, std::numeric_limits<uint32>::max());
    Warden::Cue const cue = Warden::Advance(saturated, std::numeric_limits<uint32>::max());
    EXPECT_EQ(cue, Warden::Cue::Pulse);
}

// --- U40: reset drops the cycle — no pulse carries across engagements ---

TEST(StormbreakWarden, ResetRestartsTheCycle)
{
    Warden::Cycle cycle;
    // Cross the telegraph, then reset mid-windup: the pending pulse is gone and the
    // next engagement telegraphs again at the full offset.
    EXPECT_EQ(Warden::Advance(cycle, Warden::TelegraphAtMs), Warden::Cue::Telegraph);
    Warden::Reset(cycle);
    EXPECT_EQ(cycle.elapsedMs, 0u);
    EXPECT_FALSE(cycle.telegraphed);
    EXPECT_EQ(Warden::Advance(cycle, Warden::TelegraphAtMs - 1), Warden::Cue::None);
    EXPECT_EQ(Warden::Advance(cycle, 1), Warden::Cue::Telegraph);
    EXPECT_EQ(Warden::Advance(cycle, Warden::TelegraphLeadMs), Warden::Cue::Pulse);
}

// --- U41: pulse reach — the edge is in, beyond it is out (squared-distance authority) ---

TEST(StormbreakWarden, PulseRangeIncludesTheEdge)
{
    float const edgeSq = Warden::PulseRange * Warden::PulseRange;
    EXPECT_TRUE(Warden::InPulseRange(0.0f));
    EXPECT_TRUE(Warden::InPulseRange(edgeSq));
    EXPECT_FALSE(Warden::InPulseRange(edgeSq + 0.01f));
}
