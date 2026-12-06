/*
 * MorphDeck AzerothCore module — SQL. See morphdeck_db.h for the rules every function here follows.
 *
 * Core prepared statements are not used: their enums are compiled into the core, so registering one would
 * turn this module into a core patch (SPEC-00 §4.1). Instead all SQL is in this file with integer-only
 * parameters.
 */

#include "morphdeck_db.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "QueryCallback.h"
#include "QueryResult.h"
#include "Transaction.h"
#include <string>

namespace MorphDeck::DB
{
    namespace
    {
        std::string LoadQuery(Guid guid)
        {
            return Acore::StringFormat(
                "SELECT CAST(3 AS UNSIGNED), CAST(0 AS UNSIGNED), CAST(0 AS UNSIGNED) "
                "UNION ALL SELECT CAST(0 AS UNSIGNED), CAST(wind_curl_energy AS UNSIGNED), "
                "CAST(wind_curl_energy_ts AS UNSIGNED) "
                "FROM character_morphdeck_state WHERE guid = {} "
                "UNION ALL SELECT CAST(1 AS UNSIGNED), CAST(card_id AS UNSIGNED), CAST(0 AS UNSIGNED) "
                "FROM character_morphdeck_cards WHERE guid = {} "
                "UNION ALL SELECT CAST(2 AS UNSIGNED), CAST(fragment_id AS UNSIGNED), CAST(quantity AS UNSIGNED) "
                "FROM character_morphdeck_fragments WHERE guid = {}",
                guid, guid, guid);
        }

        void AppendGrant(CharacterDatabaseTransaction trans, Guid guid, uint32 cardId, uint32 creatureEntry,
            uint32 fragmentId)
        {
            // INSERT IGNORE against the primary keys: concurrent or repeated grants yield exactly one row, no error.
            trans->Append("INSERT IGNORE INTO character_morphdeck_state (guid) VALUES ({})", guid);
            trans->Append("INSERT IGNORE INTO character_morphdeck_cards (guid, card_id, creature_entry) "
                "VALUES ({}, {}, {})", guid, cardId, creatureEntry);
            if (fragmentId)
                trans->Append("INSERT IGNORE INTO character_morphdeck_fragments (guid, fragment_id, quantity) "
                    "VALUES ({}, {}, 1)", guid, fragmentId);
        }

        void AppendReset(CharacterDatabaseTransaction trans, Guid guid)
        {
            trans->Append("DELETE FROM character_morphdeck_cards WHERE guid = {}", guid);
            trans->Append("DELETE FROM character_morphdeck_fragments WHERE guid = {}", guid);
            trans->Append("INSERT IGNORE INTO character_morphdeck_state (guid) VALUES ({})", guid);
            trans->Append("UPDATE character_morphdeck_state SET wind_curl_energy = 100, wind_curl_energy_ts = 0 "
                "WHERE guid = {}", guid);
        }
    }

    Snapshot ReadSnapshot(QueryResult result)
    {
        Snapshot snapshot;
        if (!result)
            return snapshot;

        do
        {
            Field* fields = result->Fetch();
            uint32 const kind = uint32(fields[0].Get<uint64>());
            uint32 const value1 = uint32(fields[1].Get<uint64>());
            uint32 const value2 = uint32(fields[2].Get<uint64>());

            switch (kind)
            {
                case LOAD_ROW_STATE:
                    snapshot.hasState = true;
                    snapshot.energy = value1;
                    snapshot.energyTs = value2;
                    break;
                case LOAD_ROW_CARD:
                    snapshot.cards.insert(value1);
                    break;
                case LOAD_ROW_FRAGMENT:
                    snapshot.fragments[value1] = value2;
                    break;
                case LOAD_ROW_MARKER:
                    snapshot.valid = true;
                    break;
                default:
                    break;
            }
        } while (result->NextRow());

        return snapshot;
    }

    void CheckWorkerThreads()
    {
        int32 const workers = sConfigMgr->GetOption<int32>("CharacterDatabase.WorkerThreads", 1, false);
        if (workers > 1)
            LOG_WARN("module.morphdeck", "CharacterDatabase.WorkerThreads = {}: async character writes may run out "
                "of order, so a GM reset can race a bond made just before it. MorphDeck expects 1.", workers);
    }

    void EnsureState(Guid guid)
    {
        CharacterDatabase.Execute("INSERT IGNORE INTO character_morphdeck_state (guid) VALUES ({})", guid);
    }

    QueryCallback AsyncLoad(Guid guid)
    {
        return CharacterDatabase.AsyncQuery(LoadQuery(guid));
    }

    void GrantCard(Guid guid, uint32 cardId, uint32 creatureEntry, uint32 fragmentId)
    {
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        AppendGrant(trans, guid, cardId, creatureEntry, fragmentId);
        CharacterDatabase.CommitTransaction(trans);
    }

    TransactionCallback CommitGrant(Guid guid, uint32 cardId, uint32 creatureEntry, uint32 fragmentId)
    {
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        AppendGrant(trans, guid, cardId, creatureEntry, fragmentId);
        return CharacterDatabase.AsyncCommitTransaction(trans);
    }

    TransactionCallback CommitReset(Guid guid)
    {
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        AppendReset(trans, guid);
        return CharacterDatabase.AsyncCommitTransaction(trans);
    }

    void SaveEnergy(Guid guid, uint32 energy, uint32 energyTs)
    {
        CharacterDatabase.Execute("UPDATE character_morphdeck_state "
            "SET wind_curl_energy = {}, wind_curl_energy_ts = {} WHERE guid = {}", energy, energyTs, guid);
    }

    void AppendDeleteCharacter(CharacterDatabaseTransaction trans, Guid guid)
    {
        trans->Append("DELETE FROM character_morphdeck_cards WHERE guid = {}", guid);
        trans->Append("DELETE FROM character_morphdeck_fragments WHERE guid = {}", guid);
        trans->Append("DELETE FROM character_morphdeck_state WHERE guid = {}", guid);
    }
}
