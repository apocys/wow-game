/*
 * MorphDeck AzerothCore module — GM-0 event firehose emitter.
 *
 * Single write path into character_morphdeck_events (see morphdeck_events.h
 * for the event contract). Async fire-and-forget Execute keeps the emitter
 * off the hot combat path; the table is append-only and never read by
 * gameplay code — only by the GM observation exporter (host-side).
 */

#include "morphdeck_events.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Player.h"

#include <cstdio>

namespace
{
    // Compact JSON payload builder for controlled key/uint pairs.
    std::string PayloadUInt(char const* key, uint32 value)
    {
        char buffer[64];
        std::snprintf(buffer, sizeof(buffer), "{\"%s\":%u}", key, value);
        return buffer;
    }
}

namespace MorphDeck::Events
{
    void Emit(char const* eventType, Player* player, Creature* creature,
              uint32 creatureEntry, std::string const& payload)
    {
        uint32 playerGuid = 0;
        uint32 map = 0;
        uint32 zone = 0;
        float x = 0.f, y = 0.f, z = 0.f;

        if (player)
        {
            playerGuid = player->GetGUID().GetCounter();
            map = player->GetMapId();
            zone = player->GetZoneId();
            x = player->GetPositionX();
            y = player->GetPositionY();
            z = player->GetPositionZ();
        }
        else if (creature)
        {
            map = creature->GetMapId();
            zone = creature->GetZoneId();
            x = creature->GetPositionX();
            y = creature->GetPositionY();
            z = creature->GetPositionZ();
        }

        CharacterDatabase.Execute(
            "INSERT INTO character_morphdeck_events "
            "(v, event_type, player_guid, creature_entry, map, zone, x, y, z, payload) "
            "VALUES (1, '{}', {}, {}, {}, {}, {}, {}, {}, '{}')",
            eventType, playerGuid, creatureEntry, map, zone, x, y, z, payload);
    }

    void AbsorbSuccess(Player* player, Creature* target, uint32 entry, bool firstCard, uint32 cardId)
    {
        Emit("ABSORB_SUCCESS", player, target, entry, PayloadUInt("card", cardId));
        if (firstCard)
            Emit("CARD_GAINED", player, target, entry, PayloadUInt("card", cardId));
    }

    void AbsorbFail(Creature* target, uint32 entry)
    {
        Emit("ABSORB_FAIL", nullptr, target, entry, "{}");
    }

    void CreatureKill(Player* killer, Creature* killed, uint32 entry)
    {
        Emit("CREATURE_KILL", killer, killed, entry, "{}");
    }

    void FormShift(Player* player, std::string const& formToken)
    {
        // formToken comes from the validated form model ("Mote"/"Human"/
        // "Card:<id>"), never from raw player text.
        Emit("FORM_SHIFT", player, nullptr, 0, "{\"form\":\"" + formToken + "\"}");
    }

    void Login(Player* player)
    {
        Emit("PLAYER_LOGIN", player, nullptr, 0, "{}");
    }

    void Logout(Player* player)
    {
        Emit("PLAYER_LOGOUT", player, nullptr, 0, "{}");
    }

    void Prune(uint32 days)
    {
        CharacterDatabase.Execute(
            "DELETE FROM character_morphdeck_events WHERE ts < NOW() - INTERVAL {} DAY AND event_type != 'PRUNE'",
            days);
        Emit("PRUNE", nullptr, nullptr, 0, PayloadUInt("days", days));
    }
}
