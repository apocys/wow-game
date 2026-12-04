#include "morphdeck_state.h"
#include "DatabaseEnv.h"
#include "Player.h"

namespace MorphDeck
{
    void EnsurePlayerState(Player* player)
    {
        if (!player)
            return;

        EnsurePlayerStateByGuid(player->GetGUID().GetCounter());
    }

    void EnsurePlayerStateByGuid(ObjectGuid::LowType guid)
    {
        CharacterDatabase.Execute(
            "INSERT IGNORE INTO character_morphdeck_state (guid, deck_capacity, wind_curl_energy, mote_level, mote_xp, active_form) "
            "VALUES ({}, 12, 100, 1, 0, 'Mote')",
            guid);
    }

    PlayerSummary LoadSummary(ObjectGuid::LowType guid)
    {
        PlayerSummary summary;

        if (QueryResult state = CharacterDatabase.Query("SELECT wind_curl_energy FROM character_morphdeck_state WHERE guid = {}", guid))
            summary.windCurlEnergy = (*state)[0].Get<uint16>();

        if (QueryResult cards = CharacterDatabase.Query("SELECT COUNT(*) FROM character_morphdeck_cards WHERE guid = {}", guid))
            summary.cardCount = (*cards)[0].Get<uint32>();

        if (QueryResult fragments = CharacterDatabase.Query("SELECT COALESCE(SUM(quantity), 0) FROM character_morphdeck_fragments WHERE guid = {}", guid))
            summary.fragmentCount = (*fragments)[0].Get<uint32>();

        summary.hasPurrli = HasCard(guid, CARD_PURRLI);
        return summary;
    }

    bool HasCard(ObjectGuid::LowType guid, uint32 cardId)
    {
        return bool(CharacterDatabase.Query("SELECT 1 FROM character_morphdeck_cards WHERE guid = {} AND card_id = {} LIMIT 1", guid, cardId));
    }

    bool GrantCardAndFragment(ObjectGuid::LowType guid, uint32 cardId, uint32 creatureEntry, std::string const& cardName, uint32 fragmentId, std::string const& fragmentName)
    {
        if (HasCard(guid, cardId))
            return false;

        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        trans->Append(
            "INSERT INTO character_morphdeck_cards (guid, card_id, creature_entry, card_name) VALUES ({}, {}, {}, '{}')",
            guid, cardId, creatureEntry, cardName);
        trans->Append(
            "INSERT INTO character_morphdeck_fragments (guid, fragment_id, fragment_name, quantity) VALUES ({}, {}, '{}', 1) "
            "ON DUPLICATE KEY UPDATE quantity = quantity + 1",
            guid, fragmentId, fragmentName);
        CharacterDatabase.CommitTransaction(trans);
        return true;
    }

    void AddFragment(ObjectGuid::LowType guid, uint32 fragmentId, std::string const& fragmentName)
    {
        CharacterDatabase.Execute(
            "INSERT INTO character_morphdeck_fragments (guid, fragment_id, fragment_name, quantity) VALUES ({}, {}, '{}', 1) "
            "ON DUPLICATE KEY UPDATE quantity = quantity + 1",
            guid, fragmentId, fragmentName);
    }

    uint32 GetFragmentQuantity(ObjectGuid::LowType guid, uint32 fragmentId)
    {
        if (QueryResult result = CharacterDatabase.Query("SELECT quantity FROM character_morphdeck_fragments WHERE guid = {} AND fragment_id = {}", guid, fragmentId))
            return (*result)[0].Get<uint32>();
        return 0;
    }

    bool GrantPurrliByGuid(ObjectGuid::LowType guid)
    {
        EnsurePlayerStateByGuid(guid);
        return GrantCardAndFragment(guid, CARD_PURRLI, CREATURE_PURRLI_ENTRY, "Purrli", FRAGMENT_WIND_CURL, "Wind Curl");
    }

    bool GrantPurrli(Player* player)
    {
        if (!player)
            return false;

        // Phase 5 v0: the first absorb grants the CARD + FRAGMENT only; the
        // spell is crafted at the forge (morphdeck_forge.cpp). The old Sentry
        // Totem placeholder was deleted at every login by the core's skill
        // validator anyway ("has spell (6495) that teach skill (373)...").
        return GrantPurrliByGuid(player->GetGUID().GetCounter());
    }

    bool HasSeenIntro(ObjectGuid::LowType guid)
    {
        if (QueryResult result = CharacterDatabase.Query("SELECT intro_seen FROM character_morphdeck_state WHERE guid = {}", guid))
            return (*result)[0].Get<uint8>() != 0;
        return false;
    }

    void MarkIntroSeen(ObjectGuid::LowType guid)
    {
        EnsurePlayerStateByGuid(guid);
        CharacterDatabase.Execute("UPDATE character_morphdeck_state SET intro_seen = 1 WHERE guid = {}", guid);
    }

    FormModel::Form LoadActiveForm(ObjectGuid::LowType guid)
    {
        if (QueryResult result = CharacterDatabase.Query("SELECT active_form FROM character_morphdeck_state WHERE guid = {}", guid))
            return FormModel::ParseForm((*result)[0].Get<std::string>());
        return FormModel::Form::Slime;
    }

    void SaveActiveForm(ObjectGuid::LowType guid, FormModel::Form form)
    {
        EnsurePlayerStateByGuid(guid);
        CharacterDatabase.Execute(
            "UPDATE character_morphdeck_state SET active_form = '{}' WHERE guid = {}",
            FormModel::FormToken(form), guid);
    }

    std::string LoadActiveFormToken(ObjectGuid::LowType guid)
    {
        if (QueryResult result = CharacterDatabase.Query("SELECT active_form FROM character_morphdeck_state WHERE guid = {}", guid))
            return (*result)[0].Get<std::string>();
        return std::string(FormModel::SlimeFormToken);
    }

    void SaveActiveFormToken(ObjectGuid::LowType guid, std::string const& token)
    {
        EnsurePlayerStateByGuid(guid);
        CharacterDatabase.Execute(
            "UPDATE character_morphdeck_state SET active_form = '{}' WHERE guid = {}",
            token, guid);
    }
}
