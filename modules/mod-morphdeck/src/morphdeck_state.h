#pragma once

#include "Define.h"
#include "ObjectGuid.h"
#include "morphdeck_form.h"
#include <string>

class Player;

namespace MorphDeck
{
    constexpr uint32 CARD_PURRLI = 1;
    constexpr uint32 CREATURE_PURRLI_ENTRY = 900001;
    constexpr uint32 FRAGMENT_WIND_CURL = 900101;
    constexpr uint32 SPELL_WIND_CURL_PLACEHOLDER = 6495; // Sentry Totem: harmless visible placeholder until custom spell data lands.

    // Phase 2 — Mote identity (see morphdeck_form.h for the pure form rules).
    constexpr uint32 QUEST_WARDENS_TEST = 900001;              // module quest range; granted/ended by Warden 900111.
    constexpr uint32 SPELL_HUMAN_SHAPE_PLACEHOLDER = 28880;    // Gift of the Naaru: harmless, class/race-agnostic spellbook marker (same placeholder pattern as Wind Curl).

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

    // Phase 4 — fragment-only grant (species already preserved) and the
    // saturation read backing the anti-farm cap (morphdeck_absorb.h).
    void AddFragment(ObjectGuid::LowType guid, uint32 fragmentId, std::string const& fragmentName);
    uint32 GetFragmentQuantity(ObjectGuid::LowType guid, uint32 fragmentId);
    bool GrantPurrli(Player* player);
    bool GrantPurrliByGuid(ObjectGuid::LowType guid);

    // Phase 2 — persisted active form (character_morphdeck_state.active_form).
    // Only the FLAG round-trips through the DB; display ids are always derived
    // from it at apply time (morphdeck_form.h ReapplyDecision).
    FormModel::Form LoadActiveForm(ObjectGuid::LowType guid);
    void SaveActiveForm(ObjectGuid::LowType guid, FormModel::Form form);
}
