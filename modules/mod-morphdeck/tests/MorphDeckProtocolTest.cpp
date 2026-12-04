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

// --- P1.2 hook-level decision rule: ClassifyActionBarFrame is the COMPLETE logic
// of the server's private-chat ActionBar hook (the PlayerScript only executes the
// verdict), so these tests pin the hook's behaviour itself. ---

namespace
{
    std::string ValidActivation(uint32 requestId, uint32 slot = 0u)
    {
        return EncodeText(ActionBarActivation(requestId, slot, ActionKind::StormbreakAbility));
    }
} // namespace

TEST(MorphDeckProtocol, HookActivatesOnlyForAddonSelfWhisper)
{
    std::string const frame = ValidActivation(1u, 1u);

    // The one accepted transport: LANG_ADDON whisper to self, in session.
    auto ok = ClassifyActionBarFrame(WhisperChatType, AddonLanguage, true, frame, true, 0u);
    EXPECT_TRUE(ok.consume);
    EXPECT_TRUE(ok.activate);
    EXPECT_TRUE(ok.remember);
    EXPECT_EQ(ok.slot, 1u);
    EXPECT_EQ(ok.requestId, 1u);

    // Non-addon language whisper to self: consumed, can NOT activate.
    auto wrongLang = ClassifyActionBarFrame(WhisperChatType, 0u, true, frame, true, 0u);
    EXPECT_TRUE(wrongLang.consume);
    EXPECT_FALSE(wrongLang.activate);

    // Addon whisper aimed at ANOTHER player (spoof): consumed, can NOT activate.
    auto notSelf = ClassifyActionBarFrame(WhisperChatType, AddonLanguage, false, frame, true, 0u);
    EXPECT_TRUE(notSelf.consume);
    EXPECT_FALSE(notSelf.activate);

    // Non-whisper chat types carrying wire text (SAY=0, PARTY, GUILD...): consumed, dead.
    for (uint32 chatType : { 0x00u, 0x01u, 0x04u, 0x33u })
    {
        auto wrongType = ClassifyActionBarFrame(chatType, AddonLanguage, true, frame, true, 0u);
        EXPECT_TRUE(wrongType.consume);
        EXPECT_FALSE(wrongType.activate);
    }
}

TEST(MorphDeckProtocol, HookConsumesMalformedWithoutDispatchAndIgnoresNormalChat)
{
    // Malformed / semantically invalid wire lines on the correct transport:
    // consumed (never echoed) but never dispatched.
    for (char const* bad : {
        "MDP:",                    // no words
        "MDP:1:31:1:0:0",          // five words
        "MDP:1:31:1:0:0:2:9",      // seven words
        "MDP:1:31:x:0:0:2",        // non-numeric word
        "MDP:1:31:1:0:0:4294967296:2", // word overflow
        "MDP:2:31:1:0:0:2",        // version drift
        "MDP:1:999:1:0:0:2",       // unknown message
        "MDP:1:31:1:0:0:2 trailing" })
    {
        auto v = ClassifyActionBarFrame(WhisperChatType, AddonLanguage, true, bad, true, 0u);
        EXPECT_TRUE(v.consume) << bad;
        EXPECT_FALSE(v.activate) << bad;
        EXPECT_FALSE(v.remember) << bad;
    }

    // A valid protocol line that is NOT a Stormbreak activation: consumed, no dispatch.
    std::string const bind = EncodeText(ActionBarBinding(1u, 900001u, 0u, ActionKind::CraftedSpell));
    auto notActivate = ClassifyActionBarFrame(WhisperChatType, AddonLanguage, true, bind, true, 0u);
    EXPECT_TRUE(notActivate.consume);
    EXPECT_FALSE(notActivate.activate);

    // Ordinary speech is not ours at all — never consumed, never dispatched.
    for (char const* normal : { "hello there", "MDPX not a frame", "", " MDP:1:31:1:0:0:2" })
    {
        auto v = ClassifyActionBarFrame(WhisperChatType, AddonLanguage, true, normal, true, 0u);
        EXPECT_FALSE(v.consume) << normal;
        EXPECT_FALSE(v.activate) << normal;
    }
}

TEST(MorphDeckProtocol, HookReplayCannotRecastAndOutOfMatchRemembersNothing)
{
    // First frame casts and advances the watermark to 5.
    auto first = ClassifyActionBarFrame(WhisperChatType, AddonLanguage, true, ValidActivation(5u), true, 0u);
    EXPECT_TRUE(first.activate);
    EXPECT_TRUE(first.remember);
    EXPECT_EQ(first.requestId, 5u);

    // The identical frame replayed against the advanced watermark: consumed, NO recast.
    auto replay = ClassifyActionBarFrame(WhisperChatType, AddonLanguage, true, ValidActivation(5u), true, 5u);
    EXPECT_TRUE(replay.consume);
    EXPECT_FALSE(replay.activate);
    EXPECT_FALSE(replay.remember);

    // Stale (older) frame: same fate.
    auto stale = ClassifyActionBarFrame(WhisperChatType, AddonLanguage, true, ValidActivation(3u), true, 5u);
    EXPECT_FALSE(stale.activate);

    // requestId 0 can never slip past even a fresh session watermark.
    auto zero = ClassifyActionBarFrame(WhisperChatType, AddonLanguage, true, ValidActivation(0u), true, 0u);
    EXPECT_FALSE(zero.activate);

    // Out of match: the frame still dispatches (landing on the seam's own
    // "Stormbreak: not inside." guard — no combat state exists to change) but
    // remembers NO watermark: there is no session to poison, and the guard is
    // what the player hears.
    auto outside = ClassifyActionBarFrame(WhisperChatType, AddonLanguage, true, ValidActivation(9u), false, 0u);
    EXPECT_TRUE(outside.consume);
    EXPECT_TRUE(outside.activate);
    EXPECT_FALSE(outside.remember);
}
