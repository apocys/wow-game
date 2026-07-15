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

#include "stormbreak_attribution.h"
#include "stormbreak_ledger.h"
#include "gtest/gtest.h"

#include <array>
#include <cstddef>

using namespace Stormbreak::Attribution;
using namespace Stormbreak::Ledger;

namespace
{
constexpr std::size_t RivalBots = 5;   // slots 1..5
constexpr int PlayerId = 99;           // a distinct, non-sentinel player identity
constexpr int Unset = 0;               // the "no identity" sentinel (ObjectGuid::Empty at runtime)

std::array<int, RivalBots> FullBots()
{
    return {{ 11, 12, 13, 14, 15 }};
}

// A fully-registered six-contestant session (player + five rivals) on generation 1.
Session MakeRegisteredSession()
{
    Session session;
    for (uint32 slot = 0; slot < SlotCount; ++slot)
        Occupy(session, slot);
    return session;
}

Token TokenOf(Session const& session, uint64 id)
{
    return Token{ session.generation, id };
}
}

// --- Pure owner-slot attribution ---

TEST(StormbreakAttribution, PlayerKillerResolvesToPlayerSlot)
{
    auto const bots = FullBots();
    EXPECT_EQ(ResolveOwnerSlot(PlayerId, Unset, PlayerId, bots), PlayerSlot);
}

TEST(StormbreakAttribution, EachRivalKillerResolvesToItsOwnSlot)
{
    auto const bots = FullBots();
    for (std::size_t i = 0; i < RivalBots; ++i)
        EXPECT_EQ(ResolveOwnerSlot(bots[i], Unset, PlayerId, bots), static_cast<uint32>(i + 1));
}

TEST(StormbreakAttribution, UnknownKillerIsUnowned)
{
    auto const bots = FullBots();
    EXPECT_EQ(ResolveOwnerSlot(777, Unset, PlayerId, bots), UnownedSlot);
}

TEST(StormbreakAttribution, NoKillerSentinelIsUnowned)
{
    // An environment/unknown death carries the sentinel identity and earns nothing.
    auto const bots = FullBots();
    EXPECT_EQ(ResolveOwnerSlot(Unset, Unset, PlayerId, bots), UnownedSlot);
}

TEST(StormbreakAttribution, EmptyRivalSlotsAreNeverMatched)
{
    // Unfilled rival slots equal the unset sentinel; they must never be credited, even when
    // the killer itself is the sentinel — while a genuinely filled slot still resolves.
    std::array<int, RivalBots> bots = {{ 11, Unset, Unset, Unset, Unset }};
    EXPECT_EQ(ResolveOwnerSlot(Unset, Unset, PlayerId, bots), UnownedSlot);
    EXPECT_EQ(ResolveOwnerSlot(11, Unset, PlayerId, bots), 1u);
}

// --- Bridge to the ledger: an unowned resolution is an invalid owner ---

TEST(StormbreakAttribution, UnownedSlotIsRejectedByLedgerAsInvalidOwner)
{
    Session session = MakeRegisteredSession();
    auto const bots = FullBots();
    uint32 const owner = ResolveOwnerSlot(777, Unset, PlayerId, bots);
    EXPECT_EQ(owner, UnownedSlot);
    EXPECT_EQ(Claim(session, TokenOf(session, 1), owner, Reward{ 10, 5 }), ClaimStatus::InvalidOwner);
    for (Slot const& slot : session.slots)
    {
        EXPECT_EQ(slot.model.xp, 0u);
        EXPECT_EQ(slot.stormglass, 0u);
    }
}

TEST(StormbreakAttribution, AttributedBotOwnerIsCreditedThroughTheLedger)
{
    // The full runtime path in miniature: a rival is attributed as killer, and the ledger
    // grows exactly that rival's slot — the player and other rivals stay untouched.
    Session session = MakeRegisteredSession();
    auto const bots = FullBots();
    uint32 const owner = ResolveOwnerSlot(13, Unset, PlayerId, bots); // bots[2] -> slot 3
    ASSERT_EQ(owner, 3u);
    EXPECT_EQ(Claim(session, TokenOf(session, 1), owner, Reward{ 30, 25 }), ClaimStatus::Granted);
    EXPECT_EQ(session.slots[3].model.level, 2u); // 30 xp clears the level-2 bar
    EXPECT_EQ(session.slots[3].stormglass, 25u);
    EXPECT_EQ(session.slots[PlayerSlot].model.xp, 0u);
    EXPECT_EQ(session.slots[1].model.xp, 0u);
}

// --- Future-generation / replay lifecycle safety ---

TEST(StormbreakAttribution, FutureGenerationClaimForAttributedOwnerPaysNothing)
{
    // A rival is correctly attributed as killer, but a reward token minted under a *later*
    // generation than the live session (as a stale/mis-sequenced record could only present
    // after a replay) is refused, so the attributed owner still earns nothing.
    auto const bots = FullBots();
    uint32 const owner = ResolveOwnerSlot(14, Unset, PlayerId, bots); // slot 4
    ASSERT_EQ(owner, 4u);

    Session session = MakeRegisteredSession(); // generation 1
    Token const future{ session.generation + 1, 500 };
    EXPECT_EQ(Claim(session, future, owner, Reward{ 30, 25 }), ClaimStatus::StaleGeneration);
    EXPECT_EQ(session.slots[owner].model.xp, 0u);
    EXPECT_EQ(session.slots[owner].stormglass, 0u);
    EXPECT_TRUE(session.claimed.empty());
}

TEST(StormbreakAttribution, ReplayInvalidatesPreReplayKillAttribution)
{
    // Mirror the pveKillers/ledger lifecycle across a replay: a kill token minted under the
    // finished match is stale once Reset bumps the generation, so it pays nothing into the
    // fresh match — even after the owner is re-registered under the new generation.
    auto const bots = FullBots();
    uint32 const owner = ResolveOwnerSlot(12, Unset, PlayerId, bots); // slot 2
    ASSERT_EQ(owner, 2u);

    Session session = MakeRegisteredSession();
    Token const preReplay = TokenOf(session, 700);

    Reset(session); // replay: generation bumps, slots clear
    for (uint32 slot = 0; slot < SlotCount; ++slot)
        Occupy(session, slot);

    EXPECT_EQ(Claim(session, preReplay, owner, Reward{ 30, 25 }), ClaimStatus::StaleGeneration);
    EXPECT_EQ(session.slots[owner].model.xp, 0u);

    // The same id claims cleanly under the fresh generation — the id space is freed, not burned.
    EXPECT_EQ(Claim(session, TokenOf(session, 700), owner, Reward{ 30, 25 }), ClaimStatus::Granted);
    EXPECT_EQ(session.slots[owner].model.level, 2u);
}
