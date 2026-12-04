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
#include "stormbreak_storm.h"
#include "gtest/gtest.h"

#include <algorithm>
#include <cmath>
#include <string>

using namespace Stormbreak;

// --- P1.1: the Warden gate — the one admission rule both player routes share ---

TEST(StormbreakGate, DecisionTableIsComplete)
{
    // Enter: only from outside. Leave/Replay: only from inside. Six cells, no seventh state.
    EXPECT_EQ(Gate::Decide(Gate::Request::Enter, false), Gate::Verdict::EnterOk);
    EXPECT_EQ(Gate::Decide(Gate::Request::Enter, true), Gate::Verdict::AlreadyInside);
    EXPECT_EQ(Gate::Decide(Gate::Request::Leave, true), Gate::Verdict::LeaveOk);
    EXPECT_EQ(Gate::Decide(Gate::Request::Leave, false), Gate::Verdict::NotInside);
    EXPECT_EQ(Gate::Decide(Gate::Request::Replay, true), Gate::Verdict::ReplayOk);
    EXPECT_EQ(Gate::Decide(Gate::Request::Replay, false), Gate::Verdict::NotInside);
}

TEST(StormbreakGate, OnlyEnterOkAdmitsAndOnlyLeaveOkReleases)
{
    // The transition guards are exact: exactly one verdict mints a session and exactly
    // one triggers cleanup/restore — everything else is a feedback-only no-op.
    EXPECT_TRUE(Gate::Admits(Gate::Verdict::EnterOk));
    EXPECT_FALSE(Gate::Admits(Gate::Verdict::AlreadyInside));
    EXPECT_FALSE(Gate::Admits(Gate::Verdict::LeaveOk));
    EXPECT_FALSE(Gate::Admits(Gate::Verdict::NotInside));
    EXPECT_FALSE(Gate::Admits(Gate::Verdict::ReplayOk));

    EXPECT_TRUE(Gate::Releases(Gate::Verdict::LeaveOk));
    EXPECT_FALSE(Gate::Releases(Gate::Verdict::EnterOk));
    EXPECT_FALSE(Gate::Releases(Gate::Verdict::AlreadyInside));
    EXPECT_FALSE(Gate::Releases(Gate::Verdict::NotInside));
    EXPECT_FALSE(Gate::Releases(Gate::Verdict::ReplayOk));

    EXPECT_TRUE(Gate::Replays(Gate::Verdict::ReplayOk));
    EXPECT_FALSE(Gate::Replays(Gate::Verdict::EnterOk));
    EXPECT_FALSE(Gate::Replays(Gate::Verdict::AlreadyInside));
    EXPECT_FALSE(Gate::Replays(Gate::Verdict::LeaveOk));
    EXPECT_FALSE(Gate::Replays(Gate::Verdict::NotInside));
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
    // The replay line is pinned to the exact string `.stormbreak replay` printed in the
    // accepted C1..C25 evidence (em dash included) — both routes now share it via Feedback.
    EXPECT_STREQ(Gate::Feedback(Gate::Verdict::ReplayOk), "Stormbreak: replaying — fresh match.");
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
    EXPECT_NE(Gate::GossipActionEnter, Gate::GossipActionReplay);
    EXPECT_NE(Gate::GossipActionLeave, Gate::GossipActionReplay);
    EXPECT_FALSE(std::string(Gate::EnterLabel).empty());
    EXPECT_FALSE(std::string(Gate::LeaveLabel).empty());
    EXPECT_FALSE(std::string(Gate::ReplayLabel).empty());
    EXPECT_STRNE(Gate::EnterLabel, Gate::LeaveLabel);
    EXPECT_STRNE(Gate::EnterLabel, Gate::ReplayLabel);
    EXPECT_STRNE(Gate::LeaveLabel, Gate::ReplayLabel);
}

TEST(StormbreakGate, ArenaGatePlacementIsInsideEveryStormRadius)
{
    // P1.1 explicit Leave: the arena-side gate Warden must stand strictly inside the
    // opening safe radius AND every shrink phase's radius — including the final core —
    // so the leave surface is reachable without ever crossing the storm boundary. It
    // must also sit within gossip interaction range (~5 yd) of the arrival anchor so
    // the player can click Leave without taking a step. The offset is measured from
    // the arena anchor, the same origin the storm's dist² check uses.
    float const dist = std::sqrt(Gate::ArenaGateOffsetX * Gate::ArenaGateOffsetX +
        Gate::ArenaGateOffsetY * Gate::ArenaGateOffsetY);
    EXPECT_GT(dist, 0.0f); // never on top of the player's spawn point
    EXPECT_LT(dist, 5.0f); // inside default NPC gossip interaction range of the anchor
    EXPECT_LT(dist, Storm::InitialRadius);
    for (uint32 phase = 1; phase <= Storm::PhaseCount; ++phase)
        EXPECT_LT(dist, Storm::RadiusForPhase(phase));
}

TEST(StormbreakGate, ArenaGateReusesTheOneGatekeeperTemplate)
{
    // The in-arena leave surface is the SAME NpcEntry the map-0 gatekeeper uses — one
    // template, one ScriptName, one gossip contract. If a second entry ever appears
    // for the arena side, the single-surface architecture has been broken.
    EXPECT_EQ(Gate::NpcEntry, 900111u);
}

// --- P1.4: the challenge queue — how two humans find each other at the gate ---

TEST(StormbreakGate, ChallengeDecisionTable)
{
    // Challenge precedence: inside beats everything (invariant 1 makes inside+queued
    // impossible at runtime, but the pure rule is total), then queued, then a busy
    // arena, and only a free arena with a waiting peer forms a match.
    for (bool queued : { false, true })
        for (bool peer : { false, true })
            for (bool busy : { false, true })
                EXPECT_EQ(Gate::DecideChallenge(Gate::Request::Challenge, true, queued, peer, busy),
                    Gate::ChallengeVerdict::AlreadyInside)
                    << "queued=" << queued << " peer=" << peer << " busy=" << busy;
    for (bool peer : { false, true })
        for (bool busy : { false, true })
            EXPECT_EQ(Gate::DecideChallenge(Gate::Request::Challenge, false, true, peer, busy),
                Gate::ChallengeVerdict::AlreadyQueued)
                << "peer=" << peer << " busy=" << busy;
    for (bool peer : { false, true })
        EXPECT_EQ(Gate::DecideChallenge(Gate::Request::Challenge, false, false, peer, true),
            Gate::ChallengeVerdict::ArenaBusy)
            << "peer=" << peer;
    EXPECT_EQ(Gate::DecideChallenge(Gate::Request::Challenge, false, false, true, false),
        Gate::ChallengeVerdict::Matched);
    EXPECT_EQ(Gate::DecideChallenge(Gate::Request::Challenge, false, false, false, false),
        Gate::ChallengeVerdict::Queued);

    // QueueLeave depends on exactly one fact: is the requester queued?
    for (bool inside : { false, true })
        for (bool peer : { false, true })
            for (bool busy : { false, true })
            {
                EXPECT_EQ(Gate::DecideChallenge(Gate::Request::QueueLeave, inside, true, peer, busy),
                    Gate::ChallengeVerdict::QueueLeft)
                    << "inside=" << inside << " peer=" << peer << " busy=" << busy;
                EXPECT_EQ(Gate::DecideChallenge(Gate::Request::QueueLeave, inside, false, peer, busy),
                    Gate::ChallengeVerdict::NotQueued)
                    << "inside=" << inside << " peer=" << peer << " busy=" << busy;
            }

    // Non-queue requests never reach this table; feeding them in is a defined no-op.
    for (Gate::Request request : { Gate::Request::Enter, Gate::Request::Leave, Gate::Request::Replay })
        EXPECT_EQ(Gate::DecideChallenge(request, false, true, true, false),
            Gate::ChallengeVerdict::NotQueued);
}

TEST(StormbreakGate, OnlyQueuedEnqueuesOnlyMatchedFormsOnlyQueueLeftDequeues)
{
    // The transition guards are exact: one verdict adds to the queue, one forms the
    // shared match, one removes from the queue — everything else is feedback-only.
    for (Gate::ChallengeVerdict verdict : { Gate::ChallengeVerdict::Queued,
        Gate::ChallengeVerdict::Matched, Gate::ChallengeVerdict::QueueLeft,
        Gate::ChallengeVerdict::AlreadyQueued, Gate::ChallengeVerdict::AlreadyInside,
        Gate::ChallengeVerdict::NotQueued, Gate::ChallengeVerdict::ArenaBusy })
    {
        EXPECT_EQ(Gate::Enqueues(verdict), verdict == Gate::ChallengeVerdict::Queued);
        EXPECT_EQ(Gate::Forms(verdict), verdict == Gate::ChallengeVerdict::Matched);
        EXPECT_EQ(Gate::Dequeues(verdict), verdict == Gate::ChallengeVerdict::QueueLeft);
    }
}

TEST(StormbreakGate, ChallengeFeedbackLinesAreFrozen)
{
    // One frozen line per challenge verdict, and the AlreadyInside line is the SAME
    // string the entry gate speaks — one vocabulary across both decision tables.
    EXPECT_STREQ(Gate::ChallengeFeedback(Gate::ChallengeVerdict::Queued),
        "Stormbreak: queued — awaiting a rival.");
    EXPECT_STREQ(Gate::ChallengeFeedback(Gate::ChallengeVerdict::Matched),
        "Stormbreak: rival found — forming match.");
    EXPECT_STREQ(Gate::ChallengeFeedback(Gate::ChallengeVerdict::QueueLeft),
        "Stormbreak: left the queue.");
    EXPECT_STREQ(Gate::ChallengeFeedback(Gate::ChallengeVerdict::AlreadyQueued),
        "Stormbreak: already queued.");
    EXPECT_STREQ(Gate::ChallengeFeedback(Gate::ChallengeVerdict::AlreadyInside),
        Gate::Feedback(Gate::Verdict::AlreadyInside));
    EXPECT_STREQ(Gate::ChallengeFeedback(Gate::ChallengeVerdict::NotQueued),
        "Stormbreak: not queued.");
    EXPECT_STREQ(Gate::ChallengeFeedback(Gate::ChallengeVerdict::ArenaBusy),
        "Stormbreak: the arena is busy — try again soon.");
}

TEST(StormbreakGate, ChallengeGossipContractIsDistinctAndStable)
{
    // Two new stable action ids and two new non-empty labels, all distinct from the
    // existing enter/leave/replay surface — the menu grows, it never collides.
    for (uint32 existing : { Gate::GossipActionEnter, Gate::GossipActionLeave,
        Gate::GossipActionReplay })
    {
        EXPECT_NE(Gate::GossipActionChallenge, existing);
        EXPECT_NE(Gate::GossipActionQueueLeave, existing);
    }
    EXPECT_NE(Gate::GossipActionChallenge, Gate::GossipActionQueueLeave);
    EXPECT_FALSE(std::string(Gate::ChallengeLabel).empty());
    EXPECT_FALSE(std::string(Gate::QueueLeaveLabel).empty());
    EXPECT_STRNE(Gate::ChallengeLabel, Gate::QueueLeaveLabel);
    for (char const* existing : { Gate::EnterLabel, Gate::LeaveLabel, Gate::ReplayLabel })
    {
        EXPECT_STRNE(Gate::ChallengeLabel, existing);
        EXPECT_STRNE(Gate::QueueLeaveLabel, existing);
    }
}
