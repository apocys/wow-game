/*
 * MorphDeck AzerothCore module — every SQL statement the module runs.
 *
 * Rules (docs/prod-readiness/SPEC-00-conventions-and-ids.md §4):
 *  - no other module file touches CharacterDatabase / WorldDatabase;
 *  - every formatted parameter is an integer, so injection is impossible by construction;
 *  - everything runs on the character DB's single async queue: gameplay writes, the login load, and the writes
 *    and reads behind GM/console commands. With the default CharacterDatabase.WorkerThreads = 1 that queue is
 *    FIFO, so operations on a character apply in the order they were issued (a bond, then a reset, then a
 *    grant) and a command's read sees every write queued before it. The module warns if WorkerThreads > 1.
 *  - no synchronous queries or direct commits: they use a separate connection and would bypass that order.
 *  - command writes return a TransactionCallback, so the command replies only once the commit succeeded.
 */

#ifndef MORPHDECK_DB_H
#define MORPHDECK_DB_H

#include "DatabaseEnvFwd.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <unordered_map>
#include <unordered_set>

class QueryCallback;
class TransactionCallback;

namespace MorphDeck::DB
{
    using Guid = ObjectGuid::LowType;

    /// Row kinds returned by the load query (first column).
    enum LoadRowKind : uint32
    {
        LOAD_ROW_STATE = 0,     // value1 = wind_curl_energy, value2 = wind_curl_energy_ts
        LOAD_ROW_CARD = 1,      // value1 = card_id
        LOAD_ROW_FRAGMENT = 2,  // value1 = fragment_id, value2 = quantity
        LOAD_ROW_MARKER = 3,    // always present in a successful read
    };

    struct Snapshot
    {
        /// False if the read failed: the core returns the same null result for a failed query as for zero rows,
        /// so the load query always returns a marker row and only a snapshot that saw it is trustworthy.
        bool valid = false;
        bool hasState = false;
        uint32 energy = 0;
        uint32 energyTs = 0;
        std::unordered_set<uint32> cards;
        std::unordered_map<uint32, uint32> fragments;
    };

    /// Folds a load-query result into a snapshot. Safe on a null result.
    Snapshot ReadSnapshot(QueryResult result);

    /// Warns if the character DB async queue is not FIFO (more than one worker).
    void CheckWorkerThreads();

    void EnsureState(Guid guid);
    QueryCallback AsyncLoad(Guid guid);

    /// Gameplay grant (fire and forget).
    void GrantCard(Guid guid, uint32 cardId, uint32 creatureEntry, uint32 fragmentId);
    /// Command grant / reset: the callback reports whether the transaction committed.
    TransactionCallback CommitGrant(Guid guid, uint32 cardId, uint32 creatureEntry, uint32 fragmentId);
    TransactionCallback CommitReset(Guid guid);

    void SaveEnergy(Guid guid, uint32 energy, uint32 energyTs);
    void AppendDeleteCharacter(CharacterDatabaseTransaction trans, Guid guid);
}

#endif // MORPHDECK_DB_H
