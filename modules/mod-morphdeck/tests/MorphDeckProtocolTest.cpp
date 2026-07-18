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

TEST(MorphDeckProtocol, TextFramingRoundTripsActionBarActivation)
{
    Envelope const sent = ActionBarActivation(9u, 1u, ActionKind::StormbreakAbility);
    std::string const line = EncodeText(sent);
    EXPECT_EQ(line, "MDP:1:31:9:0:1:2");
    EXPECT_TRUE(IsWireText(line));

    Envelope received;
    ASSERT_TRUE(DecodeText(line, received));
    EXPECT_EQ(received.version, ProtocolVersion);
    EXPECT_EQ(received.message, Message::ActionBarActivate);
    EXPECT_EQ(received.requestId, 9u);
    EXPECT_EQ(received.entityId, 0u);
    EXPECT_EQ(received.slot, 1u);
    EXPECT_EQ(received.value, static_cast<uint32>(ActionKind::StormbreakAbility));
}

TEST(MorphDeckProtocol, TextFramingRejectsMalformedAndSemanticallyInvalidLines)
{
    Envelope received;

    // Not wire text at all — ordinary chat must pass through untouched.
    EXPECT_FALSE(IsWireText("hello there"));
    EXPECT_FALSE(DecodeText("hello there", received));
    EXPECT_FALSE(DecodeText("MDP", received));
    EXPECT_FALSE(DecodeText("MDPX:1:31:9:0:1:2", received));

    // Structural rejections: missing words, empty word, non-numeric word,
    // trailing garbage, word overflow, wrong ('|') delimiter.
    EXPECT_FALSE(DecodeText("MDP:1:31:9:0:1", received));
    EXPECT_FALSE(DecodeText("MDP:1:31::0:1:2", received));
    EXPECT_FALSE(DecodeText("MDP:1:31:x:0:1:2", received));
    EXPECT_FALSE(DecodeText("MDP:1:31:9:0:1:2:junk", received));
    EXPECT_FALSE(DecodeText("MDP:1:31:9:0:1:2 ", received));
    EXPECT_FALSE(DecodeText("MDP:1:31:99999999999:0:1:2", received));
    EXPECT_FALSE(DecodeText("MDP|1|31|9|0|1|2", received));

    // Semantic rejections defer to the SAME Decode/IsValid gate as the binary form:
    // version drift, unknown message, out-of-range action-bar slot.
    EXPECT_FALSE(DecodeText("MDP:2:31:9:0:1:2", received));
    EXPECT_FALSE(DecodeText("MDP:1:999:9:0:1:2", received));
    EXPECT_FALSE(DecodeText("MDP:1:31:9:0:12:2", received));
}

TEST(MorphDeckProtocol, ReplayGuardAcceptsOnlyStrictlyNewerRequests)
{
    // Fresh session: lastSeen = 0, client starts at 1.
    EXPECT_TRUE(IsNewerRequest(1u, 0u));
    // A zeroed / replayed frame can never slip past a fresh session.
    EXPECT_FALSE(IsNewerRequest(0u, 0u));
    // Duplicates and stale replays are dropped.
    EXPECT_FALSE(IsNewerRequest(5u, 5u));
    EXPECT_FALSE(IsNewerRequest(4u, 5u));
    // Any strictly newer id (gaps allowed — dropped frames) is accepted.
    EXPECT_TRUE(IsNewerRequest(6u, 5u));
    EXPECT_TRUE(IsNewerRequest(100u, 5u));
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
