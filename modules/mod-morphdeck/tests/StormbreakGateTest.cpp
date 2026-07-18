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

#include "stormbreak_gate.h"
#include "stormbreak_protocol.h"
#include "gtest/gtest.h"

#include <algorithm>
#include <string>

using namespace Stormbreak;

// --- P1.1: the Warden gate — the one admission rule both player routes share ---

TEST(StormbreakGate, DecisionTableIsComplete)
{
    // Enter: only from outside. Leave: only from inside. Four cells, no fifth state.
    EXPECT_EQ(Gate::Decide(Gate::Request::Enter, false), Gate::Verdict::EnterOk);
    EXPECT_EQ(Gate::Decide(Gate::Request::Enter, true), Gate::Verdict::AlreadyInside);
    EXPECT_EQ(Gate::Decide(Gate::Request::Leave, true), Gate::Verdict::LeaveOk);
    EXPECT_EQ(Gate::Decide(Gate::Request::Leave, false), Gate::Verdict::NotInside);
}

TEST(StormbreakGate, OnlyEnterOkAdmitsAndOnlyLeaveOkReleases)
{
    // The transition guards are exact: exactly one verdict mints a session and exactly
    // one triggers cleanup/restore — everything else is a feedback-only no-op.
    EXPECT_TRUE(Gate::Admits(Gate::Verdict::EnterOk));
    EXPECT_FALSE(Gate::Admits(Gate::Verdict::AlreadyInside));
    EXPECT_FALSE(Gate::Admits(Gate::Verdict::LeaveOk));
    EXPECT_FALSE(Gate::Admits(Gate::Verdict::NotInside));

    EXPECT_TRUE(Gate::Releases(Gate::Verdict::LeaveOk));
    EXPECT_FALSE(Gate::Releases(Gate::Verdict::EnterOk));
    EXPECT_FALSE(Gate::Releases(Gate::Verdict::AlreadyInside));
    EXPECT_FALSE(Gate::Releases(Gate::Verdict::NotInside));
}

TEST(StormbreakGate, FeedbackLinesAreTheFrozenC25ChatOutputs)
{
    // These strings are pinned to the accepted C1..C25 runtime evidence — the Warden
    // NPC and the QA command must speak the exact same lines. Changing one here is a
    // deliberate product decision, never a drive-by.
    EXPECT_STREQ(Gate::Feedback(Gate::Verdict::EnterOk), "Stormbreak: entering arena.");
    EXPECT_STREQ(Gate::Feedback(Gate::Verdict::AlreadyInside), "Stormbreak: already inside.");
    EXPECT_STREQ(Gate::Feedback(Gate::Verdict::LeaveOk), "Stormbreak: returned.");
    EXPECT_STREQ(Gate::Feedback(Gate::Verdict::NotInside), "Stormbreak: not inside.");
}

TEST(StormbreakGate, NpcEntryIsOutsideEveryMatchSummonAndRivalEntry)
{
    // 900111 must never collide with a match summon: the rival roster is pinned by the
    // shared protocol contract, and the gatekeeper must not be a valid rival/summon.
    for (uint32 rival : Protocol::RivalEntries)
        EXPECT_NE(Gate::NpcEntry, rival);
    // Known non-roster match/world entries in the module's 900xxx range (phase-A SQL:
    // marauder/warden elites, boundary, wisp, cache; MorphDeck world content 900000-3).
    for (uint32 used : { 900000u, 900001u, 900002u, 900003u, 900101u, 900102u,
                         900103u, 900104u, 900105u, 900106u })
        EXPECT_NE(Gate::NpcEntry, used);
}

TEST(StormbreakGate, GossipContractIsDistinctAndStable)
{
    // Two distinct, stable action ids and two non-empty distinct labels — the whole
    // menu surface the client renders.
    EXPECT_NE(Gate::GossipActionEnter, Gate::GossipActionLeave);
    EXPECT_FALSE(std::string(Gate::EnterLabel).empty());
    EXPECT_FALSE(std::string(Gate::LeaveLabel).empty());
    EXPECT_STRNE(Gate::EnterLabel, Gate::LeaveLabel);
}
