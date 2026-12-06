/*
 * MorphDeck AzerothCore module — per-player state and gameplay logic (bond, grant, reset, energy, item).
 *
 * State lives on the Player object (Player::CustomData), never in a shared container, so hooks running on
 * map-update threads only ever touch the player they were called for.
 */

#ifndef MORPHDECK_MGR_H
#define MORPHDECK_MGR_H

#include "DataMap.h"
#include "ObjectGuid.h"
#include "morphdeck_db.h"
#include "morphdeck_defs.h"
#include <algorithm>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class ChatHandler;
class Player;

namespace MorphDeck
{
    struct PlayerData : public DataMap::Base
    {
        bool loaded = false;
        bool loadRequested = false;                     // a load query has been issued for this login
        uint32 loadToken = 0;                           // bumped by reset: stale load results are dropped
        std::unordered_set<uint32> cards;
        std::unordered_map<uint32, uint32> fragments;   // fragmentId -> quantity
        uint32 energy = 0;                              // stored value; see morphdeck_energy.h
        uint32 energyTs = 0;                            // 0 = never written (energy is full)
    };

    enum class LoadOutcome
    {
        Applied,    // state merged, data.loaded = true
        Stale,      // a reset or resync ran after the load was issued: result dropped
        Failed,     // the read failed: nothing applied, loadRequested cleared so the next entry point retries
    };

    /// Folds a finished load into the in-memory state. Never clears: a grant made before the load completed is
    /// kept (after a resync memory starts empty, so this yields the database state plus later grants). Pure,
    /// unit-tested.
    inline LoadOutcome MergeLoadResult(PlayerData& data, uint32 token, DB::Snapshot const& snapshot)
    {
        if (data.loadToken != token)
            return LoadOutcome::Stale;

        if (!snapshot.valid)
        {
            data.loadRequested = false;
            return LoadOutcome::Failed;
        }

        if (snapshot.hasState && !data.energyTs)
        {
            data.energy = snapshot.energy;
            data.energyTs = snapshot.energyTs;
        }

        data.cards.insert(snapshot.cards.begin(), snapshot.cards.end());
        for (auto const& [fragmentId, quantity] : snapshot.fragments)
            data.fragments[fragmentId] = std::max(data.fragments[fragmentId], quantity);

        data.loaded = true;
        return LoadOutcome::Applied;
    }

    /// Postcondition of a command grant: every row the grant transaction writes is present. A reconnect inside the
    /// transaction can leave only part of it (the core retries the interrupted statement in autocommit mode), so
    /// checking the card alone is not enough. Pure, unit-tested.
    inline bool GrantConfirmed(DB::Snapshot const& snapshot, CardDef const& def)
    {
        if (!snapshot.valid || !snapshot.hasState || !snapshot.cards.count(def.cardId))
            return false;

        if (!def.fragmentId)
            return true;

        auto const itr = snapshot.fragments.find(def.fragmentId);
        return itr != snapshot.fragments.end() && itr->second > 0;
    }

    /// Postcondition of a reset: state row present with the written values, no cards, no fragments. Pure,
    /// unit-tested. (DB::CommitReset writes wind_curl_energy = 100, wind_curl_energy_ts = 0.)
    inline bool ResetConfirmed(DB::Snapshot const& snapshot)
    {
        return snapshot.valid && snapshot.hasState && snapshot.cards.empty() && snapshot.fragments.empty()
            && snapshot.energy == 100 && snapshot.energyTs == 0;
    }

    /// In-memory side of a resync (after a command write that failed or could not be confirmed): forget
    /// everything and reload from the database. Drops any load in flight; the caller issues a new one.
    inline void BeginResync(PlayerData& data)
    {
        data.cards.clear();
        data.fragments.clear();
        data.energy = 0;
        data.energyTs = 0;
        ++data.loadToken;
        data.loadRequested = false;
        data.loaded = false;
    }

    /// In-memory side of a reset: empty deck, full energy, authoritative (no load needed, in-flight load dropped).
    inline void ApplyReset(PlayerData& data)
    {
        data.cards.clear();
        data.fragments.clear();
        data.energy = 0;
        data.energyTs = 0;
        ++data.loadToken;
        data.loadRequested = true;
        data.loaded = true;
    }

    enum class BondResult
    {
        Granted,
        AlreadyOwned,
        UnknownCreature,
    };

    PlayerData* GetData(Player* player);
    bool OwnsCard(PlayerData const& data, uint32 cardId);
    uint32 FragmentTotal(PlayerData const& data);
    uint32 CurrentUnixTime();
    uint32 CurrentEnergy(PlayerData const& data);

    /// Issues the async load once per login. Called at login, and lazily by every entry point, so a player
    /// who logged in while the module was disabled is loaded after `.reload config` enables it.
    void RequireLoad(Player* player);

    /// Gameplay grant: updates the player at once and queues the write (bond, reissue paths).
    BondResult GrantCard(Player* player, CardDef const& def);

    /// Who issued a GM/console command. Replies go to that player's chat if still online, else to the log
    /// (the console shows module.morphdeck log lines).
    struct Invoker
    {
        ObjectGuid player;      // empty for the console
        std::string name;
    };

    Invoker InvokerFor(ChatHandler* handler);

    /// Command operations. Online targets: in-memory state changes at once, so gameplay writes made after the
    /// command are queued after its write. Every write is followed by a verification read on the same FIFO queue;
    /// the reply is sent only after that read, and a failure or unconfirmed write is reported and makes an online
    /// target reload from the database. Replies are delivered in command order.
    void CommandGrant(Invoker const& invoker, ObjectGuid target, std::string const& targetName, CardDef const& def);
    void CommandReset(Invoker const& invoker, ObjectGuid target, std::string const& targetName);
    void CommandStatus(Invoker const& invoker, ObjectGuid target, std::string const& targetName);

    /// Sends a command reply in order with pending command replies. The ordering covers replies produced by this
    /// module; errors the core's argument parser sends before a handler runs (e.g. an unknown character name) are
    /// delivered by the core directly.
    void ReplyInOrder(ChatHandler* handler, std::string text);

    /// Runs completed command steps. World thread only (WorldScript::OnUpdate), like the commands.
    void ProcessCommandCallbacks();
    /// WorldScript::OnShutdown: delivers outstanding command outcomes to the log before the DB pools close.
    void DrainCommandCallbacks();

    /// Gives the Wind Curl item to a Purrli owner who lacks it. True if the player has it after the call.
    bool EnsureWindCurlItem(Player* player, bool announce);
    void RemoveLegacyPlaceholder(Player* player);

    /// Deck page shared by `.morphdeck deck` and the Warden gossip. Unowned cards never reveal their name.
    struct DeckLine
    {
        std::string text;
        bool owned;
    };

    std::string FormatDeckHeader(Player* player);
    std::vector<DeckLine> FormatDeckLines(Player* player);
}

#endif // MORPHDECK_MGR_H
