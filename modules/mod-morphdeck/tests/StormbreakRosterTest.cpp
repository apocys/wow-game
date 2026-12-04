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

#include "stormbreak_roster.h"
#include "gtest/gtest.h"

#include <algorithm>
#include <vector>

#include <array>
#include <set>
#include <string_view>

using namespace Stormbreak;

namespace
{
// A full six-contestant field on a fresh resolution match — the shape every
// shared match has after summoning completes, regardless of the human count.
Resolution::Match FullField()
{
    Resolution::Match match;
    for (uint32 slot = 0; slot < Roster::ContestantCount; ++slot)
        Resolution::Register(match, slot);
    return match;
}
}

// --- P1.4: the pure roster model — who fills the six slots and who has won ---

TEST(StormbreakRoster, HumanCountsAreOneOrTwoOnly)
{
    // The shared match admits exactly one or two humans — never an empty match,
    // never a third human in v1.
    EXPECT_FALSE(Roster::ValidHumanCount(0));
    EXPECT_TRUE(Roster::ValidHumanCount(1));
    EXPECT_TRUE(Roster::ValidHumanCount(2));
    for (uint32 humans = 3; humans <= 7; ++humans)
        EXPECT_FALSE(Roster::ValidHumanCount(humans)) << "humans=" << humans;
}

TEST(StormbreakRoster, SixContestantsAlways)
{
    // Humans + AI always total the fixed six-slot field the ledger owns; an
    // invalid human count fields no AI at all.
    EXPECT_EQ(Roster::ContestantCount, Ledger::SlotCount);
    EXPECT_EQ(Roster::AiCount(1), 5u);
    EXPECT_EQ(Roster::AiCount(2), 4u);
    EXPECT_EQ(Roster::AiCount(0), 0u);
    EXPECT_EQ(Roster::AiCount(3), 0u);
    EXPECT_EQ(Roster::AiCount(1) + 1, Roster::ContestantCount);
    EXPECT_EQ(Roster::AiCount(2) + 2, Roster::ContestantCount);
}

TEST(StormbreakRoster, SlotAssignmentIsDeterministicForOneHuman)
{
    // Solo keeps the accepted C1..C25 layout: the human is the ledger's player
    // slot 0 and the five bots fill 1..5 in bot-index order.
    EXPECT_EQ(Roster::HumanSlot(1, 0), Ledger::PlayerSlot);
    for (uint32 bot = 0; bot < 5; ++bot)
        EXPECT_EQ(Roster::BotSlot(1, bot), 1 + bot) << "bot=" << bot;
}

TEST(StormbreakRoster, SlotAssignmentIsDeterministicForTwoHumans)
{
    // Two humans take slots 0 and 1 in admission order; the four bots fill 2..5.
    EXPECT_EQ(Roster::HumanSlot(2, 0), 0u);
    EXPECT_EQ(Roster::HumanSlot(2, 1), 1u);
    for (uint32 bot = 0; bot < 4; ++bot)
        EXPECT_EQ(Roster::BotSlot(2, bot), 2 + bot) << "bot=" << bot;
}

TEST(StormbreakRoster, SlotAssignmentCoversAllSixSlotsExactlyOnce)
{
    // For every valid human count the human and bot assignments partition the
    // six slots: no gap, no overlap.
    for (uint32 humans = Roster::MinHumans; humans <= Roster::MaxHumans; ++humans)
    {
        std::set<uint32> slots;
        for (uint32 index = 0; index < humans; ++index)
            slots.insert(Roster::HumanSlot(humans, index));
        for (uint32 bot = 0; bot < Roster::AiCount(humans); ++bot)
            slots.insert(Roster::BotSlot(humans, bot));
        EXPECT_EQ(slots.size(), Roster::ContestantCount) << "humans=" << humans;
        for (uint32 slot = 0; slot < Roster::ContestantCount; ++slot)
            EXPECT_EQ(slots.count(slot), 1u) << "humans=" << humans << " slot=" << slot;
    }
}

TEST(StormbreakRoster, OutOfRangeAssignmentsAreInvalid)
{
    // Any index beyond the roster shape — or any invalid human count — resolves
    // to the ledger's invalid slot, never to a real contestant.
    EXPECT_EQ(Roster::HumanSlot(1, 1), Ledger::InvalidSlot);
    EXPECT_EQ(Roster::HumanSlot(2, 2), Ledger::InvalidSlot);
    EXPECT_EQ(Roster::HumanSlot(0, 0), Ledger::InvalidSlot);
    EXPECT_EQ(Roster::HumanSlot(3, 0), Ledger::InvalidSlot);
    EXPECT_EQ(Roster::BotSlot(1, 5), Ledger::InvalidSlot);
    EXPECT_EQ(Roster::BotSlot(2, 4), Ledger::InvalidSlot);
    EXPECT_EQ(Roster::BotSlot(0, 0), Ledger::InvalidSlot);
    EXPECT_EQ(Roster::BotSlot(3, 0), Ledger::InvalidSlot);
}

TEST(StormbreakRoster, IsHumanSlotTracksAdmissionOrder)
{
    // The first `humans` slots are the humans — exactly the HumanSlot range.
    EXPECT_TRUE(Roster::IsHumanSlot(1, 0));
    for (uint32 slot = 1; slot < Roster::ContestantCount; ++slot)
        EXPECT_FALSE(Roster::IsHumanSlot(1, slot)) << "slot=" << slot;
    EXPECT_TRUE(Roster::IsHumanSlot(2, 0));
    EXPECT_TRUE(Roster::IsHumanSlot(2, 1));
    for (uint32 slot = 2; slot < Roster::ContestantCount; ++slot)
        EXPECT_FALSE(Roster::IsHumanSlot(2, slot)) << "slot=" << slot;
    EXPECT_FALSE(Roster::IsHumanSlot(0, 0));
    EXPECT_FALSE(Roster::IsHumanSlot(3, 0));
}

TEST(StormbreakRoster, ResolveIsOngoingWhileAHumanFightsAField)
{
    // A freshly-summoned field with everyone alive is an ongoing match for both
    // human counts — no victor, no wipe.
    for (uint32 humans = Roster::MinHumans; humans <= Roster::MaxHumans; ++humans)
    {
        Resolution::Match match = FullField();
        Roster::Verdict const verdict = Roster::Resolve(match, humans);
        EXPECT_EQ(verdict.outcome, Roster::Outcome::Ongoing) << "humans=" << humans;
        EXPECT_EQ(verdict.victorSlot, Ledger::InvalidSlot) << "humans=" << humans;
    }
}

TEST(StormbreakRoster, SoleSurvivingHumanIsTheVictor)
{
    // Solo: the human outlasts all five bots — the accepted victory condition.
    Resolution::Match solo = FullField();
    for (uint32 slot = 1; slot < Roster::ContestantCount; ++slot)
        Resolution::Eliminate(solo, slot, Resolution::UnattributedSlot);
    Roster::Verdict const soloVerdict = Roster::Resolve(solo, 1);
    EXPECT_EQ(soloVerdict.outcome, Roster::Outcome::HumanVictor);
    EXPECT_EQ(soloVerdict.victorSlot, 0u);

    // Duo: human slot 1 outlasts the other human AND all four bots — victory is
    // sole survival of the whole field, not merely of the humans.
    Resolution::Match duo = FullField();
    Resolution::Eliminate(duo, 0, 1);
    for (uint32 slot = 2; slot < Roster::ContestantCount; ++slot)
        Resolution::Eliminate(duo, slot, Resolution::UnattributedSlot);
    Roster::Verdict const duoVerdict = Roster::Resolve(duo, 2);
    EXPECT_EQ(duoVerdict.outcome, Roster::Outcome::HumanVictor);
    EXPECT_EQ(duoVerdict.victorSlot, 1u);
}

TEST(StormbreakRoster, HumanIsNotVictorWhileTheOtherHumanLives)
{
    // All four bots down but both humans alive: nobody is sole survivor of the
    // field, so the match is still ongoing — the humans must settle it.
    Resolution::Match match = FullField();
    for (uint32 slot = 2; slot < Roster::ContestantCount; ++slot)
        Resolution::Eliminate(match, slot, Resolution::UnattributedSlot);
    Roster::Verdict const verdict = Roster::Resolve(match, 2);
    EXPECT_EQ(verdict.outcome, Roster::Outcome::Ongoing);
    EXPECT_EQ(verdict.victorSlot, Ledger::InvalidSlot);
}

TEST(StormbreakRoster, AllHumansDownEndsTheMatchWithAiAlive)
{
    // Every human eliminated ends the match even while AI still stand — no
    // human is left to fight or win.
    Resolution::Match solo = FullField();
    Resolution::Eliminate(solo, 0, Resolution::UnattributedSlot);
    Roster::Verdict const soloVerdict = Roster::Resolve(solo, 1);
    EXPECT_EQ(soloVerdict.outcome, Roster::Outcome::AllHumansDown);
    EXPECT_EQ(soloVerdict.victorSlot, Ledger::InvalidSlot);

    Resolution::Match duo = FullField();
    Resolution::Eliminate(duo, 0, Resolution::UnattributedSlot);
    Resolution::Eliminate(duo, 1, Resolution::UnattributedSlot);
    Roster::Verdict const duoVerdict = Roster::Resolve(duo, 2);
    EXPECT_EQ(duoVerdict.outcome, Roster::Outcome::AllHumansDown);
    EXPECT_EQ(duoVerdict.victorSlot, Ledger::InvalidSlot);
}

TEST(StormbreakRoster, SimultaneousDeathTickHasNoVictor)
{
    // Both humans fall in the same resolution tick (storm damage, no killer):
    // the settle that follows finds no living human and crowns nobody.
    Resolution::Match match = FullField();
    Resolution::Eliminate(match, 0, Resolution::UnattributedSlot);
    Resolution::Eliminate(match, 1, Resolution::UnattributedSlot);
    Roster::Verdict const verdict = Roster::Resolve(match, 2);
    EXPECT_EQ(verdict.outcome, Roster::Outcome::AllHumansDown);
    EXPECT_EQ(verdict.victorSlot, Ledger::InvalidSlot);
}

TEST(StormbreakRoster, HumanOnHumanEliminationCreditsTheKillerSlot)
{
    // A human killing the other human is a normal contestant elimination: fresh
    // exactly once, credited to the killer's slot, replay-safe.
    Resolution::Match match = FullField();
    Resolution::Elimination const first = Resolution::Eliminate(match, 1, 0);
    EXPECT_TRUE(first.fresh);
    EXPECT_EQ(match.eliminations[0], 1u);
    Resolution::Elimination const replay = Resolution::Eliminate(match, 1, 0);
    EXPECT_FALSE(replay.fresh);
    EXPECT_EQ(match.eliminations[0], 1u);
}

TEST(StormbreakRoster, GuardHoldsOnlyForTheLiveMatchAndGeneration)
{
    // A deferred action captured under (matchId, generation) fires only while
    // that exact match generation is still live — a stale id or generation is
    // dropped, never applied to the successor match.
    EXPECT_TRUE(Roster::GuardHolds(7, 3, 7, 3));
    EXPECT_FALSE(Roster::GuardHolds(7, 3, 7, 2));
    EXPECT_FALSE(Roster::GuardHolds(7, 3, 6, 3));
    EXPECT_FALSE(Roster::GuardHolds(8, 3, 7, 3));
    EXPECT_FALSE(Roster::GuardHolds(7, 4, 7, 3));
}

TEST(StormbreakRoster, DeferredCallbacksRunOnlyWhileTheirCapturedGuardHolds)
{
    using Action = Roster::DeferredAction;

    EXPECT_EQ(Roster::DecideDeferredAction(true), Action::Run);
    EXPECT_EQ(Roster::DecideDeferredAction(false), Action::Drop);
}

TEST(StormbreakRoster, StaleDeferredCallbackDropsWithoutClosingSuccessor)
{
    Roster::Directory directory;
    Roster::Match& match = directory.Open(7);
    uint32 const matchId = match.id;

    directory.Renew(matchId, 8);
    EXPECT_EQ(Roster::DecideDeferredAction(directory.GuardHolds(matchId, 7)),
        Roster::DeferredAction::Drop);
    ASSERT_NE(directory.Find(matchId), nullptr);
    EXPECT_TRUE(directory.GuardHolds(matchId, 8));
}

TEST(StormbreakRoster, RewardSeedKeepsMatchIdInTheHighWord)
{
    // The reward seed packs the match id into the high 32 bits and folds the
    // generation into the low word — the shift is done in 64-bit space, so the
    // id is never truncated (design NB#3).
    EXPECT_EQ(Roster::RewardSeed(1, 0), uint64(1) << 32);
    EXPECT_EQ(Roster::RewardSeed(0, 5), uint64(5));
    uint64 const seed = Roster::RewardSeed(0xABCD1234, 0x1111);
    EXPECT_EQ(seed >> 32, uint64(0xABCD1234));
    EXPECT_EQ(seed & 0xFFFFFFFF, uint64(0x1111));
    EXPECT_NE(Roster::RewardSeed(1, 1), Roster::RewardSeed(2, 1));
    EXPECT_NE(Roster::RewardSeed(1, 1), Roster::RewardSeed(1, 2));
}

// --- P1.4 stage 2A: the match directory — GUID -> participant -> match ownership ---

namespace
{
// The canonical solo shape: one human at slot 0, five bots at slots 1..5 —
// the exact field StartMatch summons today.
Roster::Match& OpenSoloMatch(Roster::Directory& directory, uint32 generation,
    uint64 humanGuid, uint64 firstBotGuid)
{
    Roster::Match& match = directory.Open(generation);
    directory.Enroll(match.id, humanGuid, Roster::HumanSlot(1, 0), true);
    for (uint32 bot = 0; bot < Roster::AiCount(1); ++bot)
        directory.Enroll(match.id, firstBotGuid + bot, Roster::BotSlot(1, bot), false);
    return match;
}
}

TEST(StormbreakRoster, DirectoryMintsDistinctMatchIdsStartingAtOne)
{
    Roster::Directory directory;
    EXPECT_EQ(directory.Open(5).id, 1u);
    EXPECT_EQ(directory.Open(6).id, 2u);
    EXPECT_NE(directory.Find(1), nullptr);
    EXPECT_NE(directory.Find(2), nullptr);
    EXPECT_EQ(directory.Find(3), nullptr);
}

TEST(StormbreakRoster, DirectoryResolvesGuidToParticipantToMatch)
{
    Roster::Directory directory;
    Roster::Match& match = OpenSoloMatch(directory, 4, 100, 201);

    // Any enrolled GUID — human or bot — resolves to the owning match...
    EXPECT_EQ(directory.FindByParticipant(100), &match);
    EXPECT_EQ(directory.FindByParticipant(203), &match);
    // ...and to its own participant record with the ledger slot and kind.
    Roster::Participant const* human = directory.ParticipantOf(100);
    ASSERT_NE(human, nullptr);
    EXPECT_EQ(human->slot, 0u);
    EXPECT_TRUE(human->human);
    Roster::Participant const* bot = directory.ParticipantOf(203);
    ASSERT_NE(bot, nullptr);
    EXPECT_EQ(bot->slot, 3u);
    EXPECT_FALSE(bot->human);
    // A GUID nobody enrolled resolves to nothing.
    EXPECT_EQ(directory.FindByParticipant(999), nullptr);
    EXPECT_EQ(directory.ParticipantOf(999), nullptr);
}

TEST(StormbreakRoster, DirectoryEnrollRejectsUnknownMatchAndDoubleEnroll)
{
    Roster::Directory directory;
    Roster::Match& match = directory.Open(1);
    EXPECT_FALSE(directory.Enroll(99, 100, 0, true));
    EXPECT_TRUE(directory.Enroll(match.id, 100, 0, true));
    // A GUID may own at most one participant record — re-enrolling is refused
    // and the first record is untouched.
    EXPECT_FALSE(directory.Enroll(match.id, 100, 3, false));
    ASSERT_EQ(match.participants.size(), 1u);
    EXPECT_EQ(match.participants[0].slot, 0u);
}

TEST(StormbreakRoster, DirectoryGenerationGuardMatchesTheLiveMatchOnly)
{
    Roster::Directory directory;
    Roster::Match& match = OpenSoloMatch(directory, 7, 100, 201);

    EXPECT_TRUE(directory.GuardHolds(match.id, 7));
    EXPECT_FALSE(directory.GuardHolds(match.id, 6));
    EXPECT_FALSE(directory.GuardHolds(match.id + 1, 7));
    // Replay renews the match under a fresh generation: captures from the
    // finished generation are dropped, captures from the new one hold.
    directory.Renew(match.id, 8);
    EXPECT_FALSE(directory.GuardHolds(match.id, 7));
    EXPECT_TRUE(directory.GuardHolds(match.id, 8));
    // Cleanup closes the match: nothing holds any more.
    directory.Close(match.id);
    EXPECT_FALSE(directory.GuardHolds(match.id, 8));
}

TEST(StormbreakRoster, DirectoryRenewDropsBotsAndKeepsHumans)
{
    Roster::Directory directory;
    Roster::Match& match = OpenSoloMatch(directory, 3, 100, 201);
    directory.Renew(match.id, 4);

    // The finished match's summons are gone from the index; the human remains
    // enrolled for the replayed match, exactly like the legacy replay reset
    // (bots.fill(Empty) while the session survives).
    for (uint64 guid = 201; guid <= 205; ++guid)
        EXPECT_EQ(directory.FindByParticipant(guid), nullptr);
    ASSERT_EQ(match.participants.size(), 1u);
    EXPECT_EQ(directory.FindByParticipant(100), &match);
    // The freed slots are reusable by the replayed match's fresh summons.
    EXPECT_TRUE(directory.Enroll(match.id, 301, Roster::BotSlot(1, 0), false));
}

TEST(StormbreakRoster, DirectoryCloseForgetsEveryParticipant)
{
    Roster::Directory directory;
    Roster::Match& match = OpenSoloMatch(directory, 2, 100, 201);
    uint32 const id = match.id;
    directory.Close(id);

    EXPECT_EQ(directory.Find(id), nullptr);
    EXPECT_EQ(directory.FindByParticipant(100), nullptr);
    EXPECT_EQ(directory.FindByParticipant(201), nullptr);
    // Closing twice is harmless — the second call finds nothing to forget.
    directory.Close(id);
}

TEST(StormbreakRoster, SoloDirectoryLifecycleIsEquivalentToTheLegacySession)
{
    // The legacy solo model is Sessions[guid].generation plus OwnerSlotOf's
    // bots[i] -> slot i+1 rule. The directory must agree with it at every
    // lifecycle step, so swapping the authority later cannot change behavior.
    Roster::Directory directory;
    uint32 legacyGeneration = 7;
    bool legacySessionLive = true;

    Roster::Match& match = OpenSoloMatch(directory, legacyGeneration, 100, 201);

    // Live session, current generation: legacy IsCurrent(guid, gen) == guard.
    EXPECT_EQ(directory.GuardHolds(match.id, 7), legacySessionLive && legacyGeneration == 7);
    // Slot layout: the human is the ledger's player slot 0; bots[i] is slot i+1.
    EXPECT_EQ(directory.ParticipantOf(100)->slot, 0u);
    for (uint32 i = 0; i < Roster::AiCount(1); ++i)
        EXPECT_EQ(directory.ParticipantOf(201 + i)->slot, i + 1);

    // Replay: the legacy generation bump drops every deferred capture.
    legacyGeneration = 8;
    directory.Renew(match.id, 8);
    EXPECT_EQ(directory.GuardHolds(match.id, 7), legacySessionLive && legacyGeneration == 7);
    EXPECT_EQ(directory.GuardHolds(match.id, 8), legacySessionLive && legacyGeneration == 8);

    // Cleanup: Sessions.erase — nothing is current any more.
    legacySessionLive = false;
    directory.Close(match.id);
    EXPECT_EQ(directory.GuardHolds(match.id, 8), legacySessionLive);
}

// --- P1.4 stage 2B: match-keyed correlation and the additive ROSTER wire record ---

TEST(StormbreakRoster, MatchKeyIsTheCrossLogCorrelationKey)
{
    // Every server log line keys the match by "M<id>:<generation>" so one grep
    // correlates both humans' streams without knowing either GUID.
    EXPECT_EQ(Roster::MatchKey(7, 3), "M7:3");
    EXPECT_EQ(Roster::MatchKey(1, 0), "M1:0");
    EXPECT_EQ(Roster::MatchKey(4294967295u, 4294967295u), "M4294967295:4294967295");
}

TEST(StormbreakRoster, RosterRecordPinsTheSoloWireFormat)
{
    std::array<Roster::RosterEntry, 6> const entries = {{
        { 0, true, "Apo" }, { 1, false, "Brin" }, { 2, false, "Cinder" },
        { 3, false, "Luma" }, { 4, false, "Moss" }, { 5, false, "Vale" },
    }};
    EXPECT_EQ(Roster::RosterRecord(1, 7, 0, entries),
        "SBREC|v=1|phase=ROSTER|match=M7|you=0|humans=1|"
        "slots=0:player:Apo,1:bot:Brin,2:bot:Cinder,3:bot:Luma,4:bot:Moss,5:bot:Vale");
}

TEST(StormbreakRoster, RosterRecordPinsTheDuoWireFormat)
{
    std::array<Roster::RosterEntry, 6> const entries = {{
        { 0, true, "Apo" }, { 1, true, "Kel" }, { 2, false, "Brin" },
        { 3, false, "Cinder" }, { 4, false, "Luma" }, { 5, false, "Moss" },
    }};
    EXPECT_EQ(Roster::RosterRecord(1, 9, 1, entries),
        "SBREC|v=1|phase=ROSTER|match=M9|you=1|humans=2|"
        "slots=0:player:Apo,1:player:Kel,2:bot:Brin,3:bot:Cinder,4:bot:Luma,5:bot:Moss");
}

TEST(StormbreakRoster, RosterRecordStatesRealSlotsAcrossSummonGaps)
{
    // A rival that failed to summon leaves its ledger slot empty. The wire
    // record states the REAL slots — the same numbers ELIM/KILL and the
    // server-log participants line use — never a survivors-compacted layout
    // that would desynchronize the client's slot map from the ledger.
    std::array<Roster::RosterEntry, 3> const entries = {{
        { 0, true, "Apo" }, { 1, false, "Brin" }, { 3, false, "Luma" },
    }};
    EXPECT_EQ(Roster::RosterRecord(1, 7, 0, entries),
        "SBREC|v=1|phase=ROSTER|match=M7|you=0|humans=1|"
        "slots=0:player:Apo,1:bot:Brin,3:bot:Luma");
}

TEST(StormbreakRoster, CountdownWaitsForMaterialArenaArrival)
{
    using Action = Roster::ArrivalAction;

    EXPECT_EQ(Roster::DecideArrivalAction(true, true, true, false, false, 1), Action::Wait);
    EXPECT_EQ(Roster::DecideArrivalAction(true, true, true, true, false, 5), Action::Wait);
    EXPECT_EQ(Roster::DecideArrivalAction(true, true, true, true, true, 5), Action::Advance);
}

TEST(StormbreakRoster, CountdownProbeProgressionReachesTheExactBound)
{
    EXPECT_EQ(Roster::ArrivalProbeNumber(0), 1u);
    EXPECT_EQ(Roster::ArrivalProbeNumber(Roster::ArrivalProbeLimit - 2),
        Roster::ArrivalProbeLimit - 1);
    EXPECT_EQ(Roster::ArrivalProbeNumber(Roster::ArrivalProbeLimit - 1),
        Roster::ArrivalProbeLimit);
}

TEST(StormbreakRoster, CountdownAbortPathsAreBoundedAndSessionAware)
{
    using Action = Roster::ArrivalAction;

    EXPECT_EQ(Roster::DecideArrivalAction(false, true, true, true, true, 1), Action::Drop);
    EXPECT_EQ(Roster::DecideArrivalAction(true, false, true, true, true, 1), Action::Drop);
    EXPECT_EQ(Roster::DecideArrivalAction(true, true, false, false, false, 1), Action::Abort);
    EXPECT_EQ(Roster::DecideArrivalAction(true, true, true, false, false,
        Roster::ArrivalProbeLimit - 1), Action::Wait);
    EXPECT_EQ(Roster::DecideArrivalAction(true, true, true, false, false,
        Roster::ArrivalProbeLimit), Action::Abort);
}

TEST(StormbreakRoster, StaleCountdownCannotDestroyTheSuccessorGeneration)
{
    Roster::Directory directory;
    Roster::Match& match = directory.Open(7);
    ASSERT_TRUE(directory.Enroll(match.id, 100, 0, true));
    uint32 const matchId = match.id;

    directory.Renew(matchId, 8);
    EXPECT_EQ(Roster::DecideArrivalAction(directory.GuardHolds(matchId, 7), false,
        true, true, true, 1), Roster::ArrivalAction::Drop);
    ASSERT_NE(directory.Find(matchId), nullptr);
    EXPECT_TRUE(directory.GuardHolds(matchId, 8));
    EXPECT_EQ(directory.FindByParticipant(100), directory.Find(matchId));
}

TEST(StormbreakRoster, StaleIndexEntryRecoversByClosingTheStaleMatch)
{
    // 2B-core review N-5: a human whose GUID is still indexed under a dead
    // match refuses the fresh Enroll. The recovery is to close the match the
    // stale index entry points at — freeing the GUID — and retry: the fresh
    // match then holds the participant and the stale one is gone, so neither
    // match leaks.
    Roster::Directory directory;
    Roster::Match& stale = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(stale.id, 100, 0, true));
    uint32 const staleId = stale.id;

    Roster::Match& fresh = directory.Open(2);
    EXPECT_FALSE(directory.Enroll(fresh.id, 100, 0, true));
    ASSERT_NE(directory.FindByParticipant(100), nullptr);
    directory.Close(directory.FindByParticipant(100)->id);
    EXPECT_TRUE(directory.Enroll(fresh.id, 100, 0, true));
    EXPECT_EQ(directory.Find(staleId), nullptr);
    EXPECT_EQ(directory.FindByParticipant(100), &fresh);
}

TEST(StormbreakRoster, DirectoryResolvesRivalOwnerSlotAcrossHumanSessions)
{
    // P1.4 stage 2B-2 (owner resolution): the runtime's OwnerSlotOf asks the
    // directory before falling back to the session-scoped bots array. The
    // directory is the shared authority, so a rival enrolled by ONE human
    // resolves to its real ledger slot no matter which human's session asks —
    // the session array can only ever name its own rivals. Humans never resolve
    // as rival owners, and an unknown GUID stays unowned.
    Roster::Directory directory;
    Roster::Match& match = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(match.id, 100, 0, true));

    for (uint32 i = 0; i < 5; ++i)
        ASSERT_TRUE(directory.Enroll(match.id, 200 + i, Roster::BotSlot(1, i), false));

    // Every rival resolves to the same slot the legacy bots[i] scan produced (i + 1),
    // so the solo H=1 stream is unchanged.
    for (uint32 i = 0; i < 5; ++i)
    {
        Roster::Participant const* rival = directory.ParticipantOf(200 + i);
        ASSERT_NE(rival, nullptr);
        EXPECT_FALSE(rival->human);
        EXPECT_EQ(rival->slot, i + 1);
    }

    // A human participant is not a rival owner: the runtime only accepts a
    // non-human participant, so slot 0 here must never be attributed as a rival.
    Roster::Participant const* human = directory.ParticipantOf(100);
    ASSERT_NE(human, nullptr);
    EXPECT_TRUE(human->human);

    EXPECT_EQ(directory.ParticipantOf(999), nullptr);
}

TEST(StormbreakRoster, RenewedMatchDropsRivalOwnersButKeepsHumans)
{
    // Replay renews the match: the old rivals must stop resolving as owners
    // immediately (their summons are despawned), while the humans keep their
    // slots, so a post-replay reward can never be credited to a dead rival.
    Roster::Directory directory;
    Roster::Match& match = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(match.id, 100, 0, true));
    ASSERT_TRUE(directory.Enroll(match.id, 201, Roster::BotSlot(1, 0), false));
    uint32 const matchId = match.id;

    directory.Renew(matchId, 2);

    EXPECT_EQ(directory.ParticipantOf(201), nullptr);
    ASSERT_NE(directory.ParticipantOf(100), nullptr);
    EXPECT_EQ(directory.ParticipantOf(100)->slot, 0);
    EXPECT_TRUE(directory.GuardHolds(matchId, 2));
    EXPECT_FALSE(directory.GuardHolds(matchId, 1));
}

TEST(StormbreakRoster, ReplayMintsFreshMatchIdAndGeneration)
{
    // D-1 (design §6.1/§9): practice Replay mints a fresh generation AND a fresh
    // MatchId. Renew alone kept the id, so two successive practice matches shared
    // one `match=M<id>` key and were indistinguishable in the evidence logs.
    Roster::Directory directory;
    Roster::Match& first = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(first.id, 100, 0, true));
    ASSERT_TRUE(directory.Enroll(first.id, 201, Roster::BotSlot(1, 0), false));
    uint32 const firstId = first.id;

    Roster::Match* fresh = directory.Replay(firstId, 2);
    ASSERT_NE(fresh, nullptr);

    // Fresh id AND fresh generation — the whole point of D-1.
    EXPECT_NE(fresh->id, firstId);
    EXPECT_EQ(fresh->generation, 2u);
    EXPECT_NE(Roster::MatchKey(fresh->id, 2), Roster::MatchKey(firstId, 1));

    // The finished match is gone; the human carried across at the same slot; the
    // finished match's rival did not.
    EXPECT_EQ(directory.Find(firstId), nullptr);
    ASSERT_NE(directory.ParticipantOf(100), nullptr);
    EXPECT_EQ(directory.ParticipantOf(100)->slot, 0);
    EXPECT_TRUE(directory.ParticipantOf(100)->human);
    EXPECT_EQ(directory.FindByParticipant(100), fresh);
    EXPECT_EQ(directory.ParticipantOf(201), nullptr);
}

TEST(StormbreakRoster, ReplayLeavesEveryStaleCaptureUnableToHold)
{
    // The safety contract must survive the id change: work captured under the old
    // (id, generation) now mismatches on BOTH components, so it can only drop and
    // can never close or mutate the successor match.
    Roster::Directory directory;
    Roster::Match& first = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(first.id, 100, 0, true));
    uint32 const firstId = first.id;

    Roster::Match* fresh = directory.Replay(firstId, 2);
    ASSERT_NE(fresh, nullptr);

    EXPECT_FALSE(directory.GuardHolds(firstId, 1));
    EXPECT_FALSE(directory.GuardHolds(firstId, 2));
    EXPECT_FALSE(directory.GuardHolds(fresh->id, 1));
    EXPECT_TRUE(directory.GuardHolds(fresh->id, 2));

    EXPECT_EQ(Roster::DecideDeferredAction(directory.GuardHolds(firstId, 1)),
        Roster::DeferredAction::Drop);
    EXPECT_EQ(Roster::DecideArrivalAction(directory.GuardHolds(firstId, 1), true,
        true, true, true, 1), Roster::ArrivalAction::Drop);

    // The successor is untouched by the stale capture.
    EXPECT_NE(directory.Find(fresh->id), nullptr);
    EXPECT_EQ(directory.FindByParticipant(100), fresh);
}

TEST(StormbreakRoster, ReplayOnUnknownMatchIsRefusedNotSilentlyOpened)
{
    // A session whose match the directory does not know must NOT get a free fresh
    // match: the runtime keeps match id 0, no guard holds, and StartMatch hard-fails
    // the desync instead of proceeding on invented ownership (stage-2A review NB(4)).
    Roster::Directory directory;
    EXPECT_EQ(directory.Replay(4242, 2), nullptr);
    EXPECT_EQ(directory.Find(4242), nullptr);
    EXPECT_FALSE(directory.GuardHolds(0, 2));
}

TEST(StormbreakRoster, ReplayCarriesBothHumansOfASharedMatch)
{
    // A shared (H=2) match replays as one match: both humans keep their slots in
    // the successor, so the replayed match still resolves as a two-human roster.
    Roster::Directory directory;
    Roster::Match& first = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(first.id, 100, Roster::HumanSlot(2, 0), true));
    ASSERT_TRUE(directory.Enroll(first.id, 101, Roster::HumanSlot(2, 1), true));
    for (uint32 i = 0; i < Roster::AiCount(2); ++i)
        ASSERT_TRUE(directory.Enroll(first.id, 300 + i, Roster::BotSlot(2, i), false));

    Roster::Match* fresh = directory.Replay(first.id, 2);
    ASSERT_NE(fresh, nullptr);

    ASSERT_EQ(fresh->participants.size(), 2u);
    ASSERT_NE(directory.ParticipantOf(100), nullptr);
    ASSERT_NE(directory.ParticipantOf(101), nullptr);
    EXPECT_EQ(directory.ParticipantOf(100)->slot, 0u);
    EXPECT_EQ(directory.ParticipantOf(101)->slot, 1u);
    EXPECT_EQ(directory.FindByParticipant(101), fresh);
}

TEST(StormbreakRoster, DirectoryResolvesOwningHumanForMapOwnedSummons)
{
    // Regression pin for the stage 2B-2 map-owned-summons defect: making the rivals
    // map-owned cut the summoner link, so `summon->GetSummonerGUID()` — which every
    // rival AI path used to find its session — became empty. Left unfixed the rivals
    // stood inert (no casts, no aggro, no warden pulse, no death attribution).
    //
    // The runtime seam (OwningHumanOf) resolves creature -> owning human through the
    // directory instead. This pins the directory half of that contract: from ANY
    // match-owned creature, the match's human participant is reachable.
    Roster::Directory directory;
    Roster::Match& match = directory.Open(1);
    uint64 const human = 100;
    ASSERT_TRUE(directory.Enroll(match.id, human, 0, true));
    for (uint32 i = 0; i < Roster::AiCount(1); ++i)
        ASSERT_TRUE(directory.Enroll(match.id, 200 + i, Roster::BotSlot(1, i), false));

    // Every rival resolves back to the one human hosting the session.
    for (uint32 i = 0; i < Roster::AiCount(1); ++i)
    {
        Roster::Match const* owning = directory.FindByParticipant(200 + i);
        ASSERT_NE(owning, nullptr) << "rival " << i << " has no owning match";
        uint64 resolved = 0;
        for (Roster::Participant const& participant : owning->participants)
            if (participant.human)
                resolved = participant.guid;
        EXPECT_EQ(resolved, human) << "rival " << i << " lost its owning human";
    }

    // A creature the directory never enrolled resolves to nothing rather than being
    // misattributed to an unrelated match.
    EXPECT_EQ(directory.FindByParticipant(999), nullptr);
}

TEST(StormbreakRoster, EitherHumanHostsTheSharedMatchCreatures)
{
    // H=2: a rival must resolve to a human of ITS match from either side, and never to
    // a human enrolled in a different match — that mix-up would cross-wire two matches'
    // sessions and is only observable in a live two-client run.
    Roster::Directory directory;
    Roster::Match& shared = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(shared.id, 100, Roster::HumanSlot(2, 0), true));
    ASSERT_TRUE(directory.Enroll(shared.id, 101, Roster::HumanSlot(2, 1), true));
    ASSERT_TRUE(directory.Enroll(shared.id, 300, Roster::BotSlot(2, 0), false));

    Roster::Match& other = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(other.id, 500, 0, true));
    ASSERT_TRUE(directory.Enroll(other.id, 600, Roster::BotSlot(1, 0), false));

    Roster::Match const* owning = directory.FindByParticipant(300);
    ASSERT_NE(owning, nullptr);
    EXPECT_EQ(owning->id, shared.id);

    std::vector<uint64> humans;
    for (Roster::Participant const& participant : owning->participants)
        if (participant.human)
            humans.push_back(participant.guid);
    ASSERT_EQ(humans.size(), 2u);
    EXPECT_NE(std::find(humans.begin(), humans.end(), uint64{ 100 }), humans.end());
    EXPECT_NE(std::find(humans.begin(), humans.end(), uint64{ 101 }), humans.end());
    // The other match's human is NOT a candidate host for this match's rival.
    EXPECT_EQ(std::find(humans.begin(), humans.end(), uint64{ 500 }), humans.end());

    // And the reverse direction stays separated.
    Roster::Match const* otherOwning = directory.FindByParticipant(600);
    ASSERT_NE(otherOwning, nullptr);
    EXPECT_EQ(otherOwning->id, other.id);
    EXPECT_NE(otherOwning->id, shared.id);
}

TEST(StormbreakRoster, DriftIsCleanWhenBothLedgersAgree)
{
    // N-4 (2B-2 acceptance verdict): the session's `bots` array and the directory's
    // participant list are two ledgers of the same field. A fully formed, correctly
    // enrolled match must measure as zero drift — that is the baseline the runtime
    // states once per match start, so a later regression is a change in a stated
    // number rather than the absence of a log line nobody was watching.
    Roster::Directory directory;
    Roster::Match& match = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(match.id, 100, Roster::HumanSlot(1, 0), true));

    std::vector<Roster::TrackedSummon> tracked;
    for (uint32 i = 0; i < Roster::AiCount(1); ++i)
    {
        ASSERT_TRUE(directory.Enroll(match.id, 200 + i, Roster::BotSlot(1, i), false));
        tracked.push_back({ 200 + i, Roster::BotSlot(1, i) });
    }

    Roster::Drift const drift = Roster::MeasureDrift(&match, tracked);
    EXPECT_EQ(drift.tracked, Roster::AiCount(1));
    EXPECT_EQ(drift.missing, 0u);
    EXPECT_EQ(drift.misslotted, 0u);
    EXPECT_TRUE(drift.Clean());
}

TEST(StormbreakRoster, DriftExposesTheEnrollmentRegressionTheFallbackMasks)
{
    // The exact scenario N-4 warns about: a rival's enrollment is refused, but the
    // session still tracks its GUID, so OwningHumanOf's session-scan fallback keeps
    // the AI working and the defect stays invisible. The measurement must SEE it.
    Roster::Directory directory;
    Roster::Match& match = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(match.id, 100, Roster::HumanSlot(1, 0), true));

    std::vector<Roster::TrackedSummon> tracked;
    for (uint32 i = 0; i < Roster::AiCount(1); ++i)
        tracked.push_back({ 200 + i, Roster::BotSlot(1, i) });
    // Slot 0's rival never made it into the directory (refused enroll).
    for (uint32 i = 1; i < Roster::AiCount(1); ++i)
        ASSERT_TRUE(directory.Enroll(match.id, 200 + i, Roster::BotSlot(1, i), false));

    Roster::Drift const drift = Roster::MeasureDrift(&match, tracked);
    EXPECT_EQ(drift.tracked, Roster::AiCount(1));
    EXPECT_EQ(drift.missing, 1u);
    EXPECT_EQ(drift.misslotted, 0u);
    EXPECT_FALSE(drift.Clean());
}

TEST(StormbreakRoster, DriftSeparatesWrongSlotFromMissingEnrollment)
{
    // A rival enrolled at the WRONG slot is a different failure from one not enrolled
    // at all: OwnerSlotOf would return a real-but-incorrect slot, silently misattributing
    // eliminations and rewards. The two counts must not be conflated.
    Roster::Directory directory;
    Roster::Match& match = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(match.id, 100, Roster::HumanSlot(1, 0), true));
    ASSERT_TRUE(directory.Enroll(match.id, 200, Roster::BotSlot(1, 1), false));
    // Enrolled as a HUMAN — also a misslot: OwnerSlotOf's rival-only contract would
    // fall through to the legacy scan for it.
    ASSERT_TRUE(directory.Enroll(match.id, 201, Roster::BotSlot(1, 1), true));

    std::vector<Roster::TrackedSummon> const tracked{
        { 200, Roster::BotSlot(1, 0) },
        { 201, Roster::BotSlot(1, 1) },
    };

    Roster::Drift const drift = Roster::MeasureDrift(&match, tracked);
    EXPECT_EQ(drift.tracked, 2u);
    EXPECT_EQ(drift.missing, 0u);
    EXPECT_EQ(drift.misslotted, 2u);
    EXPECT_FALSE(drift.Clean());
}

TEST(StormbreakRoster, DriftIgnoresUnsummonedSlotsAndUnknownMatches)
{
    // A rival that failed to summon leaves an empty GUID in `bots` — a real gap, not a
    // drift (RosterRecord already states real slots across such gaps). And when the
    // directory knows nothing of the match at all, every tracked summon is missing.
    Roster::Directory directory;
    Roster::Match& match = directory.Open(1);
    ASSERT_TRUE(directory.Enroll(match.id, 100, Roster::HumanSlot(1, 0), true));
    ASSERT_TRUE(directory.Enroll(match.id, 200, Roster::BotSlot(1, 0), false));

    std::vector<Roster::TrackedSummon> const tracked{
        { 200, Roster::BotSlot(1, 0) },
        { 0, Roster::BotSlot(1, 1) },   // never summoned
        { 0, Roster::BotSlot(1, 2) },
    };

    Roster::Drift const drift = Roster::MeasureDrift(&match, tracked);
    EXPECT_EQ(drift.tracked, 1u);
    EXPECT_TRUE(drift.Clean());

    Roster::Drift const orphaned = Roster::MeasureDrift(nullptr, tracked);
    EXPECT_EQ(orphaned.tracked, 1u);
    EXPECT_EQ(orphaned.missing, 1u);
    EXPECT_FALSE(orphaned.Clean());
}
