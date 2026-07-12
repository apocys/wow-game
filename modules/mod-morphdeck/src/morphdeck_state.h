#pragma once

#include "Define.h"
#include "ObjectGuid.h"
#include <string>

class Player;

namespace MorphDeck
{
    constexpr uint32 CARD_PURRLI = 1;
    constexpr uint32 CREATURE_PURRLI_ENTRY = 900001;
    constexpr uint32 FRAGMENT_WIND_CURL = 900101;
    constexpr uint32 SPELL_WIND_CURL_PLACEHOLDER = 6495; // Sentry Totem: harmless visible placeholder until custom spell data lands.

    struct PlayerSummary
    {
        uint32 cardCount = 0;
        uint32 fragmentCount = 0;
        uint16 windCurlEnergy = 100;
        bool hasPurrli = false;
    };

    void EnsurePlayerState(Player* player);
    void EnsurePlayerStateByGuid(ObjectGuid::LowType guid);
    PlayerSummary LoadSummary(ObjectGuid::LowType guid);
    bool HasCard(ObjectGuid::LowType guid, uint32 cardId);
    bool GrantCardAndFragment(ObjectGuid::LowType guid, uint32 cardId, uint32 creatureEntry, std::string const& cardName, uint32 fragmentId, std::string const& fragmentName);
    bool GrantPurrli(Player* player);
    bool GrantPurrliByGuid(ObjectGuid::LowType guid);
}
