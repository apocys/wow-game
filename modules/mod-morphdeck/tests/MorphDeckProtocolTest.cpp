/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information.
 * Distributed under GPL-2.0-or-later.
 */

#include "morphdeck_protocol.h"
#include "gtest/gtest.h"

using namespace MorphDeck::Protocol;

TEST(MorphDeckProtocol, VersionAndVocabularyArePinned)
{
    EXPECT_EQ(ProtocolVersion, 1u);
    EXPECT_EQ(WireWordCount, 6u);
    EXPECT_EQ(ActionBarSlotCount, 12u);
    EXPECT_TRUE(IsKnownMessage(Message::CollectionQuery));
    EXPECT_TRUE(IsKnownMessage(Message::ForgeCraft));
    EXPECT_TRUE(IsKnownMessage(Message::StormbreakHud));
    EXPECT_FALSE(IsKnownMessage(static_cast<Message>(999u)));
}

TEST(MorphDeckProtocol, DummyRoundTripPreservesSharedActionBarBinding)
{
    Envelope const sent = ActionBarBinding(77u, 900001u, 5u, ActionKind::CraftedSpell);
    Wire const wire = Encode(sent);
    Envelope received;

    ASSERT_TRUE(Decode(wire, received));
    EXPECT_EQ(received.version, ProtocolVersion);
    EXPECT_EQ(received.message, Message::ActionBarBind);
    EXPECT_EQ(received.requestId, 77u);
    EXPECT_EQ(received.entityId, 900001u);
    EXPECT_EQ(received.slot, 5u);
    EXPECT_EQ(received.value, static_cast<uint32>(ActionKind::CraftedSpell));
}

TEST(MorphDeckProtocol, StormbreakUsesSameActionBarRoute)
{
    Envelope const sent = ActionBarBinding(78u, 4u, 1u, ActionKind::StormbreakAbility);
    Envelope received;
    ASSERT_TRUE(Decode(Encode(sent), received));
    EXPECT_EQ(received.message, Message::ActionBarBind);
    EXPECT_EQ(received.value, static_cast<uint32>(ActionKind::StormbreakAbility));
}

TEST(MorphDeckProtocol, RejectsVersionDriftUnknownMessagesAndInvalidSlots)
{
    Envelope received;

    Wire wrongVersion = Encode(ActionBarBinding(1u, 2u, 0u, ActionKind::CraftedSpell));
    wrongVersion[0] = ProtocolVersion + 1u;
    EXPECT_FALSE(Decode(wrongVersion, received));

    Wire unknownMessage = Encode(ActionBarBinding(1u, 2u, 0u, ActionKind::CraftedSpell));
    unknownMessage[1] = 999u;
    EXPECT_FALSE(Decode(unknownMessage, received));

    Wire invalidSlot = Encode(ActionBarBinding(1u, 2u, ActionBarSlotCount, ActionKind::CraftedSpell));
    EXPECT_FALSE(Decode(invalidSlot, received));
}
