/*
 * MorphDeck — versioned client/server message and shared action-bar contract.
 *
 * Pure, dependency-free wire model for Phase 0 compatibility tests. Runtime packet
 * transport may wrap these six words, but must not reinterpret them. Collection,
 * forge, crafted-spell and Stormbreak presentation all use this one namespace and
 * one action-bar route; the server remains authoritative for every state change.
 */
#ifndef MORPHDECK_PROTOCOL_H
#define MORPHDECK_PROTOCOL_H

#include "Define.h"

#include <array>
#include <string>
#include <string_view>

namespace MorphDeck::Protocol
{
constexpr uint32 ProtocolVersion = 1;
constexpr uint32 WireWordCount = 6;
constexpr uint32 ActionBarSlotCount = 12;

enum class Message : uint32
{
    ClientHello = 1,
    ServerHello = 2,
    CollectionQuery = 10,
    CollectionSnapshot = 11,
    ForgePreview = 20,
    ForgeCraft = 21,
    ForgeResult = 22,
    ActionBarBind = 30,
    ActionBarActivate = 31,
    ActionBarState = 32,
    StormbreakQueue = 40,
    StormbreakHud = 41
};

enum class ActionKind : uint32
{
    None = 0,
    CraftedSpell = 1,
    StormbreakAbility = 2
};

struct Envelope
{
    uint32 version = ProtocolVersion;
    Message message = Message::ClientHello;
    uint32 requestId = 0;
    uint32 entityId = 0;
    uint32 slot = 0;
    uint32 value = 0;
};

using Wire = std::array<uint32, WireWordCount>;

constexpr bool IsKnownMessage(Message message)
{
    switch (message)
    {
        case Message::ClientHello:
        case Message::ServerHello:
        case Message::CollectionQuery:
        case Message::CollectionSnapshot:
        case Message::ForgePreview:
        case Message::ForgeCraft:
        case Message::ForgeResult:
        case Message::ActionBarBind:
        case Message::ActionBarActivate:
        case Message::ActionBarState:
        case Message::StormbreakQueue:
        case Message::StormbreakHud:
            return true;
    }
    return false;
}

constexpr bool UsesActionBar(Message message)
{
    return message == Message::ActionBarBind || message == Message::ActionBarActivate ||
        message == Message::ActionBarState;
}

constexpr bool IsValid(Envelope const& envelope)
{
    if (envelope.version != ProtocolVersion || !IsKnownMessage(envelope.message))
        return false;
    return !UsesActionBar(envelope.message) || envelope.slot < ActionBarSlotCount;
}

constexpr Wire Encode(Envelope const& envelope)
{
    return {{ envelope.version, static_cast<uint32>(envelope.message), envelope.requestId,
        envelope.entityId, envelope.slot, envelope.value }};
}

constexpr bool Decode(Wire const& wire, Envelope& envelope)
{
    Envelope decoded;
    decoded.version = wire[0];
    decoded.message = static_cast<Message>(wire[1]);
    decoded.requestId = wire[2];
    decoded.entityId = wire[3];
    decoded.slot = wire[4];
    decoded.value = wire[5];
    if (!IsValid(decoded))
        return false;
    envelope = decoded;
    return true;
}

constexpr Envelope ActionBarBinding(uint32 requestId, uint32 actionId, uint32 slot, ActionKind kind)
{
    return { ProtocolVersion, Message::ActionBarBind, requestId, actionId, slot,
        static_cast<uint32>(kind) };
}

constexpr Envelope ActionBarActivation(uint32 requestId, uint32 slot, ActionKind kind)
{
    return { ProtocolVersion, Message::ActionBarActivate, requestId, 0u, slot,
        static_cast<uint32>(kind) };
}

// Replay guard (P1.2): activation requestIds must be strictly increasing within a
// session. A duplicate or stale frame (client retry, transport replay) is dropped
// by the consumer instead of double-casting. requestId 0 is never accepted — the
// client starts at 1 — so a zeroed frame cannot slip past a fresh session.
constexpr bool IsNewerRequest(uint32 requestId, uint32 lastSeen)
{
    return requestId > lastSeen;
}

// ── Text framing (P1.2) ──────────────────────────────────────────────────────
// The runtime transport for player action-bar activation is a PRIVATE addon
// self-whisper (CMSG_MESSAGECHAT, CHAT_MSG_WHISPER, LANG_ADDON, target = self):
// the six wire words are framed as "MDP:w0:w1:w2:w3:w4:w5". The private-chat
// hook consumes the frame before any packet is echoed, so wire lines are never
// visible to any player. The ':' delimiter (not '|') keeps frames inert even if
// one ever crossed a path that treats '|' as a hyperlink escape. This is a pure
// re-encoding of `Wire` — DecodeText defers every semantic check (version,
// vocabulary, slot bound) to the one existing Decode/IsValid gate, so the text
// form can never accept an envelope the binary form would reject.
constexpr std::string_view WireTextMarker = "MDP";
constexpr char WireTextDelimiter = ':';

inline bool IsWireText(std::string_view text)
{
    return text.size() > WireTextMarker.size() &&
        text.substr(0, WireTextMarker.size()) == WireTextMarker &&
        text[WireTextMarker.size()] == WireTextDelimiter;
}

inline std::string EncodeText(Envelope const& envelope)
{
    Wire const wire = Encode(envelope);
    std::string text{ WireTextMarker };
    for (uint32 const word : wire)
    {
        text += WireTextDelimiter;
        text += std::to_string(word);
    }
    return text;
}

inline bool DecodeText(std::string_view text, Envelope& envelope)
{
    if (!IsWireText(text))
        return false;
    Wire wire{};
    std::size_t pos = WireTextMarker.size();
    for (uint32 i = 0; i < WireWordCount; ++i)
    {
        if (pos >= text.size() || text[pos] != WireTextDelimiter)
            return false;
        ++pos;
        std::size_t end = pos;
        uint64 value = 0;
        while (end < text.size() && text[end] >= '0' && text[end] <= '9')
        {
            value = value * 10u + static_cast<uint64>(text[end] - '0');
            if (value > 0xFFFFFFFFull)
                return false; // word overflow — not a valid wire line
            ++end;
        }
        if (end == pos)
            return false; // empty / non-numeric word
        wire[i] = static_cast<uint32>(value);
        pos = end;
    }
    if (pos != text.size())
        return false; // trailing garbage — not a valid wire line
    return Decode(wire, envelope);
}

// ── Private-chat hook decision (P1.2) ────────────────────────────────────
// The COMPLETE decision rule of the server's action-bar chat hook, pure and
// unit-testable. The PlayerScript is a thin adapter: it feeds the hook inputs in
// and executes the verdict (suppress / record / dispatch) out. The transport is
// ONLY the private addon self-whisper — anything else carrying wire text is
// consumed (transport must never echo) but can never activate.

// Transport surface constants — mirror core SharedDefines (CHAT_MSG_WHISPER,
// LANG_ADDON). The consumer static_asserts them against the real enums so any
// core-side drift breaks the build, not the contract.
constexpr uint32 WhisperChatType = 0x07;       // CHAT_MSG_WHISPER
constexpr uint32 AddonLanguage = 0xFFFFFFFF;   // LANG_ADDON

struct ActionBarFrame
{
    bool consume = false;   // suppress the chat line entirely (it is transport, not speech)
    bool activate = false;  // dispatch the shared ActivateAbilitySlot(slot) seam
    bool remember = false;  // record requestId as the session's replay-guard watermark
    uint32 slot = 0;
    uint32 requestId = 0;
};

inline ActionBarFrame ClassifyActionBarFrame(uint32 chatType, uint32 language,
    bool selfWhisper, std::string_view msg, bool inSession, uint32 lastSeen)
{
    ActionBarFrame result;
    if (!IsWireText(msg))
        return result; // not ours — normal chat proceeds untouched

    result.consume = true; // wire text NEVER echoes, no matter what follows

    // Transport enforcement: only a LANG_ADDON whisper a player sends to itself
    // is the activation surface. A SAY/party/guild line, a non-addon whisper, or
    // a frame whispered AT someone else (spoof attempt) is consumed and dead.
    if (chatType != WhisperChatType || language != AddonLanguage || !selfWhisper)
        return result;

    Envelope envelope;
    if (!DecodeText(msg, envelope))
        return result; // malformed — consumed, no dispatch

    if (envelope.message != Message::ActionBarActivate ||
        envelope.value != static_cast<uint32>(ActionKind::StormbreakAbility))
        return result; // valid protocol, but not a Stormbreak activation

    // Replay guard: within a session only a strictly newer requestId may cast.
    // Out-of-session frames skip the watermark (nothing to remember) and land on
    // the dispatch seam's own first guard — "Stormbreak: not inside." — which
    // touches no combat state.
    if (inSession && !IsNewerRequest(envelope.requestId, lastSeen))
        return result; // duplicate / stale — dropped before any combat code

    result.activate = true;
    result.remember = inSession;
    result.slot = envelope.slot;
    result.requestId = envelope.requestId;
    return result;
}
} // namespace MorphDeck::Protocol

#endif // MORPHDECK_PROTOCOL_H
