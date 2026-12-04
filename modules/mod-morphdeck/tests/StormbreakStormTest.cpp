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

#include "stormbreak_storm.h"
#include "gtest/gtest.h"

#include <cmath>

using namespace Stormbreak;

// --- U20: the production storm timeline — grace, four phases, sudden break (AC-11 C19) ---

TEST(StormbreakStorm, TimelineContract)
{
    // The documented production schedule. These are the shipped defaults; there is no
    // accelerated-test override anywhere, so a change here is a deliberate design change.
    EXPECT_EQ(Storm::GraceMs, 30000u);
    EXPECT_EQ(Storm::PhaseCount, 4u);
    EXPECT_EQ(Storm::TickIntervalMs, 2000u);
    EXPECT_EQ(Storm::PhaseStartMs(1), 30000u);
    EXPECT_EQ(Storm::PhaseStartMs(2), 75000u);
    EXPECT_EQ(Storm::PhaseStartMs(3), 115000u);
    EXPECT_EQ(Storm::PhaseStartMs(4), 150000u);
    EXPECT_EQ(Storm::SuddenBreakStartMs(), 180000u);

    // Radii strictly decrease from the opening radius through every phase.
    float previous = Storm::InitialRadius;
    for (Storm::ShrinkPhase const& phase : Storm::Phases)
    {
        EXPECT_LT(phase.radius, previous);
        previous = phase.radius;
    }

    // The pure timeline agrees with the schedule on both sides of every boundary.
    EXPECT_EQ(Storm::PhaseAtElapsed(0), Storm::GracePhase);
    EXPECT_EQ(Storm::PhaseAtElapsed(Storm::GraceMs - 1), Storm::GracePhase);
    for (uint32 phase = 1; phase <= Storm::PhaseCount; ++phase)
    {
        EXPECT_EQ(Storm::PhaseAtElapsed(Storm::PhaseStartMs(phase) - 1), phase - 1);
        EXPECT_EQ(Storm::PhaseAtElapsed(Storm::PhaseStartMs(phase)), phase);
    }
    EXPECT_EQ(Storm::PhaseAtElapsed(Storm::SuddenBreakStartMs() - 1), Storm::PhaseCount);
    EXPECT_EQ(Storm::PhaseAtElapsed(Storm::SuddenBreakStartMs()), Storm::SuddenBreakPhase);

    // RadiusForPhase mirrors the table; the sudden break holds the final ring where it is.
    EXPECT_FLOAT_EQ(Storm::RadiusForPhase(Storm::GracePhase), Storm::InitialRadius);
    for (uint32 phase = 1; phase <= Storm::PhaseCount; ++phase)
        EXPECT_FLOAT_EQ(Storm::RadiusForPhase(phase), Storm::Phases[phase - 1].radius);
    EXPECT_FLOAT_EQ(Storm::RadiusForPhase(Storm::SuddenBreakPhase),
        Storm::Phases[Storm::PhaseCount - 1].radius);
}

// --- U21: every landmark footprint stays strictly inside at least one phase (the C18 hand-off) ---

TEST(StormbreakStorm, LandmarkFootprintsStayInsideAPhase)
{
    // The C18 defect this radii pass exists to fix: the old single shrink went to exactly the
    // landmark ring's r 20, so a footprint prop past the anchor registered OUTSIDE under the
    // strict dist² > r² check. First pin the failure shape itself: a footprint edge at
    // r 20 + halfWidth IS outside a radius-20 ring.
    float const ringEdge = 20.0f + Storm::LandmarkFootprintHalfWidth;
    EXPECT_TRUE(Storm::OutsideSafety(ringEdge * ringEdge, 20.0f));

    // The production table keeps every ring landmark's WHOLE footprint (anchor + half-width)
    // strictly inside phase 1's radius, using the same OutsideSafety authority the runtime
    // tick applies — so no landmark burns the moment the first shrink lands.
    for (float anchor : Storm::RingLandmarkAnchorRadii)
    {
        float const edge = anchor + Storm::LandmarkFootprintHalfWidth;
        EXPECT_FALSE(Storm::OutsideSafety(edge * edge, Storm::Phases[0].radius))
            << "landmark anchored at r " << anchor << " burns in phase 1";
    }

    // The Outer Drift cache is inside ONLY the opening (grace) radius — late navigation
    // pressure is a design feature, not a regression.
    EXPECT_FALSE(Storm::OutsideSafety(Storm::OuterDriftCacheRadius * Storm::OuterDriftCacheRadius,
        Storm::InitialRadius));
    EXPECT_TRUE(Storm::OutsideSafety(Storm::OuterDriftCacheRadius * Storm::OuterDriftCacheRadius,
        Storm::Phases[0].radius));

    // Boundary semantics: standing exactly ON the ring is inside (strict comparison).
    EXPECT_FALSE(Storm::OutsideSafety(24.0f * 24.0f, 24.0f));
    EXPECT_TRUE(Storm::OutsideSafety(24.01f * 24.01f, 24.0f));
}

// --- U22: the storm damage table — grace immunity, per-phase percentages, break escalation ---

TEST(StormbreakStorm, DamageTableAndEscalation)
{
    // Grace deals nothing, anywhere.
    EXPECT_EQ(Storm::DamagePctAt(Storm::GracePhase, 0), 0u);
    EXPECT_FALSE(Storm::StormBites(Storm::GracePhase, true));
    EXPECT_FALSE(Storm::StormBites(Storm::GracePhase, false));

    // The four documented phase percentages, strictly escalating.
    EXPECT_EQ(Storm::DamagePctAt(1, 0), 2u);
    EXPECT_EQ(Storm::DamagePctAt(2, 0), 4u);
    EXPECT_EQ(Storm::DamagePctAt(3, 0), 8u);
    EXPECT_EQ(Storm::DamagePctAt(4, 0), 16u);

    // Shrink phases bite only outside the ring; the sudden break bites EVERYONE.
    for (uint32 phase = 1; phase <= Storm::PhaseCount; ++phase)
    {
        EXPECT_TRUE(Storm::StormBites(phase, true));
        EXPECT_FALSE(Storm::StormBites(phase, false));
    }
    EXPECT_TRUE(Storm::StormBites(Storm::SuddenBreakPhase, true));
    EXPECT_TRUE(Storm::StormBites(Storm::SuddenBreakPhase, false));

    // Break escalation: the first break tick is one step above phase 4, each later tick climbs
    // another step, and the ramp caps at 100% of max health.
    EXPECT_EQ(Storm::DamagePctAt(Storm::SuddenBreakPhase, 0), 24u);
    EXPECT_EQ(Storm::DamagePctAt(Storm::SuddenBreakPhase, 1), 32u);
    EXPECT_EQ(Storm::DamagePctAt(Storm::SuddenBreakPhase, 2), 40u);
    EXPECT_EQ(Storm::DamagePctAt(Storm::SuddenBreakPhase, 9), 96u);
    EXPECT_EQ(Storm::DamagePctAt(Storm::SuddenBreakPhase, 10), 100u);
    EXPECT_EQ(Storm::DamagePctAt(Storm::SuddenBreakPhase, 1000), 100u);

    // Percent-of-max arithmetic bites identically on both live health scales this slice runs:
    // the rivals' placeholder 37,800 pool and a capture-scale 8,000 player pool — and the
    // floor of 1 keeps the storm biting even a sub-50 pool at 2%.
    EXPECT_EQ(Storm::TickDamage(2, 37800), 756u);
    EXPECT_EQ(Storm::TickDamage(16, 37800), 6048u);
    EXPECT_EQ(Storm::TickDamage(2, 8000), 160u);
    EXPECT_EQ(Storm::TickDamage(2, 30), 1u);
    EXPECT_EQ(Storm::TickDamage(0, 37800), 0u);
    EXPECT_EQ(Storm::TickDamage(2, 0), 0u);
    // 64-bit product: a huge pool cannot overflow the percentage.
    EXPECT_EQ(Storm::TickDamage(100, 4000000000u), 4000000000u);

    // Sudden-break lethality: from full health, the escalating ramp kills any contestant in
    // at most five ticks (24+32+40+48+56 > 100%), so the break really forces resolution.
    uint32 dealtPct = 0;
    uint32 ticks = 0;
    while (dealtPct < 100 && ticks < 100)
        dealtPct += Storm::DamagePctAt(Storm::SuddenBreakPhase, ticks++);
    EXPECT_LE(ticks, 5u);
}

// --- U23: ESCAPE_STORM priority — the pure AI ranking seam (AC-10/AC-11) ---

TEST(StormbreakStorm, EscapePriorityOutranksEverything)
{
    using Storm::AiPriority;

    // All eight predicate combinations, exhaustively: outside-safety always wins, then the
    // heal run, then the wedged-chase recovery, then nothing.
    EXPECT_EQ(Storm::ChooseAiPriority(true, true, true), AiPriority::EscapeStorm);
    EXPECT_EQ(Storm::ChooseAiPriority(true, true, false), AiPriority::EscapeStorm);
    EXPECT_EQ(Storm::ChooseAiPriority(true, false, true), AiPriority::EscapeStorm);
    EXPECT_EQ(Storm::ChooseAiPriority(true, false, false), AiPriority::EscapeStorm);
    EXPECT_EQ(Storm::ChooseAiPriority(false, true, true), AiPriority::DisengageHeal);
    EXPECT_EQ(Storm::ChooseAiPriority(false, true, false), AiPriority::DisengageHeal);
    EXPECT_EQ(Storm::ChooseAiPriority(false, false, true), AiPriority::RecoverStuck);
    EXPECT_EQ(Storm::ChooseAiPriority(false, false, false), AiPriority::None);
}

// --- U24: the escape run's target point — well inside the ring, along the centre ray ---

TEST(StormbreakStorm, EscapeTargetLandsInsideTheRing)
{
    constexpr float centerX = -266.66666f;
    constexpr float centerY = -266.66666f;

    // A rival burned 14 yd outside the phase-1 ring (r 24, standing at r 38 due "north").
    Storm::EscapePoint const target = Storm::EscapeTarget(centerX, centerY + 38.0f, centerX, centerY, 24.0f);
    float const dx = target.x - centerX;
    float const dy = target.y - centerY;
    float const distance = std::sqrt(dx * dx + dy * dy);

    // The target sits at the inset fraction of the radius (10.8 yd) — strictly inside, deep.
    EXPECT_NEAR(distance, 24.0f * Storm::EscapeInsetFraction, 0.01f);
    EXPECT_FALSE(Storm::OutsideSafety(dx * dx + dy * dy, 24.0f));
    // Direction is preserved: the run heads straight back along the centre ray (pure +y here).
    EXPECT_NEAR(target.x, centerX, 0.01f);
    EXPECT_GT(target.y, centerY);

    // Degenerate case: a rival exactly on the centre has no direction and holds the centre.
    Storm::EscapePoint const centered = Storm::EscapeTarget(centerX, centerY, centerX, centerY, 24.0f);
    EXPECT_FLOAT_EQ(centered.x, centerX);
    EXPECT_FLOAT_EQ(centered.y, centerY);

    // The inset target stays inside even after the NEXT shrink for every consecutive phase
    // pair (24→16, 16→10, 10→5): 0.45 · r(n) < r(n+1) holds across the production table, so
    // an escape that lands mid-hold is not instantly outside again at the next transition.
    for (uint32 phase = 1; phase < Storm::PhaseCount; ++phase)
        EXPECT_LT(Storm::RadiusForPhase(phase) * Storm::EscapeInsetFraction,
            Storm::RadiusForPhase(phase + 1));
}
