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

#include "stormbreak_ledger.h"
#include "gtest/gtest.h"

#include <limits>

using namespace Stormbreak::Ledger;

namespace
{
constexpr uint32 U32Max = std::numeric_limits<uint32>::max();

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

// --- Owner validation ---

TEST(StormbreakLedgerOwner, RegistrationMarksValidOwners)
{
    Session session;
    EXPECT_FALSE(IsValidOwner(session, PlayerSlot)); // nothing registered yet
    EXPECT_TRUE(Occupy(session, PlayerSlot));
    EXPECT_FALSE(Occupy(session, PlayerSlot)); // already registered
    EXPECT_TRUE(IsValidOwner(session, PlayerSlot));
    EXPECT_FALSE(IsValidOwner(session, 3u)); // registered player only
}

TEST(StormbreakLedgerOwner, OutOfRangeSlotIsNeverValidOrRegistrable)
{
    Session session;
    EXPECT_FALSE(Occupy(session, InvalidSlot));
    EXPECT_FALSE(Occupy(session, SlotCount + 4));
    EXPECT_FALSE(IsValidOwner(session, InvalidSlot));
    EXPECT_FALSE(IsValidOwner(session, SlotCount + 4));
}

TEST(StormbreakLedgerClaim, InvalidOwnerRejectedWithNoMutation)
{
    Session session = MakeRegisteredSession();

    // Unregistered-but-in-range owner (make a session where slot 2 is not occupied).
    Session partial;
    Occupy(partial, PlayerSlot);
    EXPECT_EQ(Claim(partial, TokenOf(partial, 1), 2u, Reward{ 10, 5 }), ClaimStatus::InvalidOwner);
    EXPECT_EQ(partial.slots[2].model.xp, 0u);
    EXPECT_EQ(partial.slots[2].stormglass, 0u);
    EXPECT_TRUE(partial.claimed.empty()); // rejected before the token was recorded

    // Out-of-range owner on a fully-registered session.
    EXPECT_EQ(Claim(session, TokenOf(session, 1), InvalidSlot, Reward{ 10, 5 }), ClaimStatus::InvalidOwner);
    EXPECT_TRUE(session.claimed.empty());
    for (Slot const& slot : session.slots)
    {
        EXPECT_EQ(slot.model.xp, 0u);
        EXPECT_EQ(slot.stormglass, 0u);
    }

    // The same id may still be claimed by a valid owner afterwards — a rejected
    // claim never consumes the token.
    EXPECT_EQ(Claim(session, TokenOf(session, 1), PlayerSlot, Reward{ 10, 5 }), ClaimStatus::Granted);
    EXPECT_EQ(session.slots[PlayerSlot].model.xp, 10u);
}

// --- All valid slots ---

TEST(StormbreakLedgerClaim, EverySlotCanBeCreditedIndependently)
{
    Session session = MakeRegisteredSession();
    for (uint32 slot = 0; slot < SlotCount; ++slot)
        EXPECT_EQ(Claim(session, TokenOf(session, 100 + slot), slot, Reward{ 10, 5 }), ClaimStatus::Granted);

    for (uint32 slot = 0; slot < SlotCount; ++slot)
    {
        EXPECT_EQ(session.slots[slot].model.xp, 10u);
        EXPECT_EQ(session.slots[slot].stormglass, 5u);
    }
    EXPECT_EQ(session.claimed.size(), SlotCount);
}

// --- Exact-once / duplicate token ---

TEST(StormbreakLedgerClaim, DuplicateTokenNeverPaysTwice)
{
    Session session = MakeRegisteredSession();
    EXPECT_EQ(Claim(session, TokenOf(session, 42), PlayerSlot, Reward{ 10, 5 }), ClaimStatus::Granted);

    // Same id, same owner.
    EXPECT_EQ(Claim(session, TokenOf(session, 42), PlayerSlot, Reward{ 10, 5 }), ClaimStatus::DuplicateToken);
    // Same id, a different valid owner — still refused; a reward event pays out once.
    EXPECT_EQ(Claim(session, TokenOf(session, 42), 3u, Reward{ 10, 5 }), ClaimStatus::DuplicateToken);

    EXPECT_EQ(session.slots[PlayerSlot].model.xp, 10u);
    EXPECT_EQ(session.slots[PlayerSlot].stormglass, 5u);
    EXPECT_EQ(session.slots[3].model.xp, 0u);
    EXPECT_EQ(session.slots[3].stormglass, 0u);
}

TEST(StormbreakLedgerClaim, RepeatedClaimsOfSameTokenGrantOnlyOnce)
{
    Session session = MakeRegisteredSession();
    uint32 granted = 0;
    for (int attempt = 0; attempt < 8; ++attempt)
        if (Claim(session, TokenOf(session, 7), PlayerSlot, Reward{ 3, 2 }) == ClaimStatus::Granted)
            ++granted;

    EXPECT_EQ(granted, 1u);
    EXPECT_EQ(session.slots[PlayerSlot].model.xp, 3u);
    EXPECT_EQ(session.slots[PlayerSlot].stormglass, 2u);
}

// --- Interleaved claims across owners ---

TEST(StormbreakLedgerClaim, InterleavedOwnerClaimsStayIsolatedAndExactOnce)
{
    Session session = MakeRegisteredSession();
    // Player (slot 0) and one rival (slot 1) claim distinct tokens, interleaved, with
    // a duplicate mixed in. Deterministic single-threaded ordering.
    EXPECT_EQ(Claim(session, TokenOf(session, 1), PlayerSlot, Reward{ 10, 5 }), ClaimStatus::Granted);
    EXPECT_EQ(Claim(session, TokenOf(session, 2), 1u, Reward{ 30, 25 }), ClaimStatus::Granted);
    EXPECT_EQ(Claim(session, TokenOf(session, 1), PlayerSlot, Reward{ 10, 5 }), ClaimStatus::DuplicateToken);
    EXPECT_EQ(Claim(session, TokenOf(session, 3), PlayerSlot, Reward{ 10, 5 }), ClaimStatus::Granted);
    EXPECT_EQ(Claim(session, TokenOf(session, 2), 1u, Reward{ 30, 25 }), ClaimStatus::DuplicateToken);

    EXPECT_EQ(session.slots[PlayerSlot].model.xp, 20u); // two grants of 10
    EXPECT_EQ(session.slots[PlayerSlot].stormglass, 10u);
    EXPECT_EQ(session.slots[1].model.xp, 30u); // one grant of 30
    EXPECT_EQ(session.slots[1].stormglass, 25u);
}

// --- AI (bot owner) growth ---

TEST(StormbreakLedgerClaim, ValidBotOwnerGainsModelXpAndLevels)
{
    Session session = MakeRegisteredSession();
    // A rival bot (slot 4) accumulates enough XP across kills to level up, driving the
    // same pure progression math as the player.
    EXPECT_EQ(Claim(session, TokenOf(session, 10), 4u, Reward{ 30, 25 }), ClaimStatus::Granted);
    EXPECT_EQ(session.slots[4].model.level, 2u); // 30 xp clears the level-2 bar (25)
    EXPECT_EQ(session.slots[4].model.maxHp, Stormbreak::Progression::BaseMaxHp + Stormbreak::Progression::HpPerLevel);
    EXPECT_EQ(session.slots[4].stormglass, 25u);

    EXPECT_EQ(Claim(session, TokenOf(session, 11), 4u, Reward{ 160, 25 }), ClaimStatus::Granted);
    EXPECT_EQ(session.slots[4].model.level, Stormbreak::Progression::LevelCap); // caps out
    EXPECT_EQ(session.slots[4].stormglass, 50u);
    // The player slot never moved — bot growth is isolated.
    EXPECT_EQ(session.slots[PlayerSlot].model.level, 1u);
    EXPECT_EQ(session.slots[PlayerSlot].model.xp, 0u);
}

// --- Generation invalidation / stale token rejection ---

TEST(StormbreakLedgerClaim, StaleGenerationTokenRejected)
{
    Session session = MakeRegisteredSession();
    Token const stale{ session.generation - 1, 5 }; // minted under a prior generation
    EXPECT_EQ(Claim(session, stale, PlayerSlot, Reward{ 10, 5 }), ClaimStatus::StaleGeneration);
    EXPECT_TRUE(session.claimed.empty());
    EXPECT_EQ(session.slots[PlayerSlot].model.xp, 0u);

    Token const future{ session.generation + 1, 5 };
    EXPECT_EQ(Claim(session, future, PlayerSlot, Reward{ 10, 5 }), ClaimStatus::StaleGeneration);
}

TEST(StormbreakLedgerReset, ResetInvalidatesOutstandingTokensAndClearsTallies)
{
    Session session = MakeRegisteredSession();
    Token const preReset = TokenOf(session, 99);
    EXPECT_EQ(Claim(session, preReset, 2u, Reward{ 30, 25 }), ClaimStatus::Granted);
    uint32 const before = session.generation;

    Reset(session);

    EXPECT_EQ(session.generation, before + 1); // generation bumped
    EXPECT_TRUE(session.claimed.empty());
    for (Slot const& slot : session.slots)
    {
        EXPECT_FALSE(slot.occupied); // registration cleared — fully clean
        EXPECT_EQ(slot.model.level, 1u);
        EXPECT_EQ(slot.model.xp, 0u);
        EXPECT_EQ(slot.stormglass, 0u);
    }

    // A token minted before the reset is now stale, even reusing the same id.
    EXPECT_EQ(Claim(session, preReset, 2u, Reward{ 30, 25 }), ClaimStatus::StaleGeneration);

    // After re-registering, the same id claims cleanly under the new generation —
    // proving the id space is freed by the reset, not permanently burned.
    for (uint32 slot = 0; slot < SlotCount; ++slot)
        Occupy(session, slot);
    EXPECT_EQ(Claim(session, TokenOf(session, 99), 2u, Reward{ 30, 25 }), ClaimStatus::Granted);
    EXPECT_EQ(session.slots[2].model.level, 2u);
}

// --- Saturation ---

TEST(StormbreakLedgerClaim, StormglassSaturatesAtCeiling)
{
    Session session = MakeRegisteredSession();
    session.slots[PlayerSlot].stormglass = U32Max - 2;
    EXPECT_EQ(Claim(session, TokenOf(session, 1), PlayerSlot, Reward{ 0, 10 }), ClaimStatus::Granted);
    EXPECT_EQ(session.slots[PlayerSlot].stormglass, U32Max);
}

TEST(StormbreakLedgerClaim, XpSaturatesAtCeilingWhenCapped)
{
    Session session = MakeRegisteredSession();
    session.slots[PlayerSlot].model.level = Stormbreak::Progression::LevelCap;
    session.slots[PlayerSlot].model.xp = U32Max - 2;
    EXPECT_EQ(Claim(session, TokenOf(session, 1), PlayerSlot, Reward{ 10, 0 }), ClaimStatus::Granted);
    EXPECT_EQ(session.slots[PlayerSlot].model.xp, U32Max);
    EXPECT_EQ(session.slots[PlayerSlot].model.level, Stormbreak::Progression::LevelCap);
}
