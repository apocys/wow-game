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
} // namespace MorphDeck::Protocol

#endif // MORPHDECK_PROTOCOL_H
