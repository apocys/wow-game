/*
 * MorphDeck AzerothCore module — per-player state and gameplay logic.
 */

#include "morphdeck_mgr.h"
#include "Chat.h"
#include "GameTime.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QueryCallback.h"
#include "Transaction.h"
#include "WorldSession.h"
#include "morphdeck_chat.h"
#include "morphdeck_config.h"
#include "morphdeck_db.h"
#include "morphdeck_energy.h"
#include <algorithm>
#include <chrono>
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <thread>
#include <unordered_map>

namespace MorphDeck
{
    PlayerData* GetData(Player* player)
    {
        return player->CustomData.GetDefault<PlayerData>(MODULE_NAME);
    }

    bool OwnsCard(PlayerData const& data, uint32 cardId)
    {
        return data.cards.find(cardId) != data.cards.end();
    }

    uint32 FragmentTotal(PlayerData const& data)
    {
        uint32 total = 0;
        for (auto const& [fragmentId, quantity] : data.fragments)
            total += quantity;

        return total;
    }

    uint32 CurrentUnixTime()
    {
        return uint32(GameTime::GetGameTime().count());
    }

    uint32 CurrentEnergy(PlayerData const& data)
    {
        return MorphDeck::CurrentEnergy(data.energy, data.energyTs, CurrentUnixTime(), GetConfig().GetRules());
    }

    void RequireLoad(Player* player)
    {
        PlayerData* data = GetData(player);
        if (data->loadRequested)
            return;

        data->loadRequested = true;
        uint32 const token = data->loadToken;
        ObjectGuid const guid = player->GetGUID();
        ObjectGuid::LowType const lowGuid = guid.GetCounter();

        DB::EnsureState(lowGuid);
        player->GetSession()->GetQueryProcessor().AddCallback(DB::AsyncLoad(lowGuid)
            .WithCallback([guid, token](QueryResult result)
            {
                Player* loadedPlayer = ObjectAccessor::FindConnectedPlayer(guid);
                if (!loadedPlayer)
                    return;

                switch (MergeLoadResult(*GetData(loadedPlayer), token, DB::ReadSnapshot(result)))
                {
                    case LoadOutcome::Applied:
                        break;
                    case LoadOutcome::Stale:
                        // A reset or resync ran after this query was issued: the result predates it.
                        return;
                    case LoadOutcome::Failed:
                        LOG_ERROR("module.morphdeck", "Loading MorphDeck state of {} ({}) failed; retried on next use.",
                            loadedPlayer->GetName(), guid.ToString());
                        return;
                }

                RemoveLegacyPlaceholder(loadedPlayer);
                if (GetConfig().IsEnabled())
                    EnsureWindCurlItem(loadedPlayer, true);
            }));
    }

    namespace
    {
        // Pending command steps, in issue order. Touched only on the world thread: by command handlers (chat
        // commands are PROCESS_THREADUNSAFE and the CLI runs in World::Update) and by WorldScript::OnUpdate /
        // OnShutdown. Steps run strictly in order, so replies follow the order of the commands, including replies
        // that need no database work (they are queued behind pending ones).
        struct PendingStep
        {
            std::optional<QueryCallback> query;
            std::optional<TransactionCallback> commit;
            std::function<void()> immediate;

            bool InvokeIfReady()
            {
                if (query)
                    return query->InvokeIfReady();

                if (commit)
                    return commit->InvokeIfReady();

                immediate();
                return true;
            }
        };

        std::deque<PendingStep>& PendingSteps()
        {
            static std::deque<PendingStep> pending;
            return pending;
        }

        bool s_shuttingDown = false;

        void AddQueryStep(QueryCallback&& callback)
        {
            PendingSteps().push_back({ std::move(callback), std::nullopt, nullptr });
        }

        TransactionCallback& AddCommitStep(TransactionCallback&& callback)
        {
            return *PendingSteps().emplace_back(PendingStep{ std::nullopt, std::move(callback), nullptr }).commit;
        }

        void AddImmediateStep(std::function<void()>&& fn)
        {
            PendingSteps().push_back({ std::nullopt, std::nullopt, std::move(fn) });
        }

        WorldSession* InvokerSession(Invoker const& invoker)
        {
            if (invoker.player.IsEmpty() || s_shuttingDown)
                return nullptr;

            Player* player = ObjectAccessor::FindConnectedPlayer(invoker.player);
            return player ? player->GetSession() : nullptr;
        }

        void ReplyRaw(Invoker const& invoker, std::string const& text)
        {
            if (WorldSession* session = InvokerSession(invoker))
            {
                ChatHandler(session).SendSysMessage(text);
                return;
            }

            LOG_INFO("module.morphdeck", "{}", text);
        }

        template <typename... Args>
        void Reply(Invoker const& invoker, Text id, Args const&... args)
        {
            ReplyRaw(invoker, Format(InvokerSession(invoker), id, args...));
        }

        /// Replies now if nothing is pending, else behind the pending steps.
        void ReplyInOrder(Invoker const& invoker, std::string text)
        {
            if (PendingSteps().empty())
            {
                ReplyRaw(invoker, text);
                return;
            }

            AddImmediateStep([invoker, text = std::move(text)]() { ReplyRaw(invoker, text); });
        }

        /// Forget an online player's in-memory state and reload it from the database. The load is queued behind
        /// every write issued so far, so it reflects what actually committed; grants made meanwhile are merged in.
        void Resync(ObjectGuid target)
        {
            Player* player = ObjectAccessor::FindConnectedPlayer(target);
            if (!player)
                return;

            BeginResync(*GetData(player));
            RequireLoad(player);
        }

        void ReplyNotConfirmed(Invoker const& invoker, char const* what, std::string const& targetName,
            ObjectGuid target, bool committed, bool readOk)
        {
            LOG_ERROR("module.morphdeck", "{} by {} for {} ({}) not confirmed: commit {}, verification read {}.", what,
                invoker.name, targetName, target.ToString(), committed ? "ok" : "FAILED", readOk ? "ok" : "FAILED");
            ReplyRaw(invoker, Acore::StringFormat("MorphDeck: the {} for {} could not be confirmed in the database. "
                "If the character is online its deck was reloaded from the database. Check with .morphdeck status "
                "and retry if needed (retrying is safe). See the server log.", what, targetName));
            Resync(target);
        }

        void ApplyGrant(PlayerData& data, CardDef const& def)
        {
            data.cards.insert(def.cardId);
            if (def.fragmentId)
                data.fragments[def.fragmentId] = std::max<uint32>(data.fragments[def.fragmentId], 1);
        }

        /// Command writes queued but not yet verified, per character. World thread only. While a character has
        /// any, its in-memory state may include a write that will fail, so status reads the database (ordered
        /// behind those writes) instead of memory.
        std::unordered_map<ObjectGuid, uint32>& UnverifiedWrites()
        {
            static std::unordered_map<ObjectGuid, uint32> writes;
            return writes;
        }

        void BeginUnverifiedWrite(ObjectGuid target)
        {
            ++UnverifiedWrites()[target];
        }

        void EndUnverifiedWrite(ObjectGuid target)
        {
            auto itr = UnverifiedWrites().find(target);
            if (itr != UnverifiedWrites().end() && --itr->second == 0)
                UnverifiedWrites().erase(itr);
        }

        bool HasUnverifiedWrites(ObjectGuid target)
        {
            return UnverifiedWrites().count(target) > 0;
        }

        /// State shared by the steps of one command.
        struct CommandState
        {
            std::optional<bool> ownedBefore;    // offline grant only
            bool committed = false;
        };
    }

    Invoker InvokerFor(ChatHandler* handler)
    {
        if (handler->IsConsole())
            return { ObjectGuid::Empty, "console" };

        Player* player = handler->GetSession()->GetPlayer();
        return { player ? player->GetGUID() : ObjectGuid::Empty, handler->GetSession()->GetPlayerName() };
    }

    void ReplyInOrder(ChatHandler* handler, std::string text)
    {
        ReplyInOrder(InvokerFor(handler), std::move(text));
    }

    BondResult GrantCard(Player* player, CardDef const& def)
    {
        RequireLoad(player);

        PlayerData* data = GetData(player);
        if (OwnsCard(*data, def.cardId))
            return BondResult::AlreadyOwned;

        // Does not require `loaded`: the in-memory set plus INSERT IGNORE make an early grant safe.
        ApplyGrant(*data, def);
        DB::GrantCard(player->GetGUID().GetCounter(), def.cardId, def.creatureEntry, def.fragmentId);
        LOG_INFO("module.morphdeck", "Card {} ({}) bonded by {} ({}).", def.cardId, def.name, player->GetName(),
            player->GetGUID().ToString());

        // The caller announces the bond, then issues the Wind Curl item (EnsureWindCurlItem), in that order.
        return BondResult::Granted;
    }

    void CommandGrant(Invoker const& invoker, ObjectGuid target, std::string const& targetName, CardDef const& def)
    {
        ObjectGuid::LowType const lowGuid = target.GetCounter();
        auto state = std::make_shared<CommandState>();

        if (Player* player = ObjectAccessor::FindConnectedPlayer(target))
        {
            RequireLoad(player);
            PlayerData* data = GetData(player);
            if (!data->loaded)
            {
                ReplyInOrder(invoker, Format(InvokerSession(invoker), TEXT_NOT_LOADED));
                return;
            }

            // Memory tells the prior ownership only if no earlier command write is still unverified.
            if (!HasUnverifiedWrites(target))
                state->ownedBefore = OwnsCard(*data, def.cardId);

            // Applied now, so gameplay writes made after this command are queued after its write. The write is
            // issued even if the card is already owned: it is idempotent and repairs a partial earlier grant.
            ApplyGrant(*data, def);
            if (def.cardId == CARD_PURRLI && GetConfig().IsEnabled())
                EnsureWindCurlItem(player, true);
        }
        else
        {
            // Offline: read ownership on the same FIFO queue, right before the write.
            AddQueryStep(DB::AsyncLoad(lowGuid).WithCallback([state, card = &def](QueryResult result)
            {
                DB::Snapshot const snapshot = DB::ReadSnapshot(result);
                if (snapshot.valid)
                    state->ownedBefore = snapshot.cards.count(card->cardId) > 0;
            }));
        }

        BeginUnverifiedWrite(target);
        AddCommitStep(DB::CommitGrant(lowGuid, def.cardId, def.creatureEntry, def.fragmentId))
            .AfterComplete([state](bool success) { state->committed = success; });

        // Postcondition: a read queued behind the write confirms every row of the grant. This also catches a commit
        // the core reported as successful but lost or only partly applied across a reconnect.
        AddQueryStep(DB::AsyncLoad(lowGuid).WithCallback(
            [invoker, target, targetName, card = &def, state](QueryResult result)
            {
                EndUnverifiedWrite(target);
                DB::Snapshot const snapshot = DB::ReadSnapshot(result);
                if (!state->committed || !GrantConfirmed(snapshot, *card))
                {
                    ReplyNotConfirmed(invoker, "grant", targetName, target, state->committed, snapshot.valid);
                    return;
                }

                if (!state->ownedBefore)
                {
                    // Prior ownership unknown (failed pre-read, or an earlier write was unverified).
                    ReplyRaw(invoker, Acore::StringFormat("MorphDeck: {} owns {} (confirmed in the database).",
                        targetName, card->name));
                    LOG_INFO("module.morphdeck", "grant {} by {} for {} ({}): ownership confirmed.", card->name,
                        invoker.name, targetName, target.ToString());
                    return;
                }

                if (*state->ownedBefore)
                {
                    Reply(invoker, TEXT_GRANT_ALREADY, targetName, card->name);
                    LOG_INFO("module.morphdeck", "grant {} by {} for {} ({}): already owned (rows re-verified).",
                        card->name, invoker.name, targetName, target.ToString());
                    return;
                }

                Reply(invoker, TEXT_GRANT_OK, card->name, targetName);
                LOG_INFO("module.morphdeck", "grant {} by {} for {} ({}).", card->name, invoker.name, targetName,
                    target.ToString());
            }));
    }

    void CommandReset(Invoker const& invoker, ObjectGuid target, std::string const& targetName)
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(target))
        {
            ApplyReset(*GetData(player));

            // Bags only; a copy left in the bank is inert because using it fails the card check.
            if (player->HasItemCount(ITEM_WIND_CURL, 1, false))
                player->DestroyItemCount(ITEM_WIND_CURL, 1, true);
        }

        auto state = std::make_shared<CommandState>();
        BeginUnverifiedWrite(target);
        AddCommitStep(DB::CommitReset(target.GetCounter()))
            .AfterComplete([state](bool success) { state->committed = success; });

        AddQueryStep(DB::AsyncLoad(target.GetCounter()).WithCallback(
            [invoker, target, targetName, state](QueryResult result)
            {
                EndUnverifiedWrite(target);
                DB::Snapshot const snapshot = DB::ReadSnapshot(result);
                if (!state->committed || !ResetConfirmed(snapshot))
                {
                    ReplyNotConfirmed(invoker, "reset", targetName, target, state->committed, snapshot.valid);
                    return;
                }

                Reply(invoker, TEXT_RESET_OK, targetName);
                LOG_INFO("module.morphdeck", "reset by {} for {} ({}).", invoker.name, targetName, target.ToString());
            }));
    }

    void CommandStatus(Invoker const& invoker, ObjectGuid target, std::string const& targetName)
    {
        EnergyRules const rules = GetConfig().GetRules();

        // Online and nothing unverified: memory is authoritative. Otherwise read the database behind those writes.
        Player* player = ObjectAccessor::FindConnectedPlayer(target);
        if (player && !HasUnverifiedWrites(target))
        {
            RequireLoad(player);
            PlayerData const* data = GetData(player);
            if (!data->loaded)
            {
                ReplyInOrder(invoker, Format(InvokerSession(invoker), TEXT_NOT_LOADED));
                return;
            }

            ReplyInOrder(invoker, Format(InvokerSession(invoker), TEXT_STATUS, uint32(data->cards.size()),
                DECK_CAPACITY, FragmentTotal(*data), CurrentEnergy(*data), rules.maxEnergy));
            return;
        }

        AddQueryStep(DB::AsyncLoad(target.GetCounter()).WithCallback([invoker, target, targetName](QueryResult result)
        {
            DB::Snapshot const snapshot = DB::ReadSnapshot(result);
            if (!snapshot.valid)
            {
                LOG_ERROR("module.morphdeck", "status by {} for {} ({}): read failed.", invoker.name, targetName,
                    target.ToString());
                ReplyRaw(invoker, Acore::StringFormat("MorphDeck: could not read the deck of {}. See the server log.",
                    targetName));
                return;
            }

            uint32 fragmentTotal = 0;
            for (auto const& [fragmentId, quantity] : snapshot.fragments)
                fragmentTotal += quantity;

            EnergyRules const currentRules = GetConfig().GetRules();
            uint32 const storedTs = snapshot.hasState ? snapshot.energyTs : 0;
            uint32 const energy = MorphDeck::CurrentEnergy(snapshot.energy, storedTs, CurrentUnixTime(),
                currentRules);
            Reply(invoker, TEXT_STATUS, uint32(snapshot.cards.size()), DECK_CAPACITY, fragmentTotal, energy,
                currentRules.maxEnergy);
        }));
    }

    void ProcessCommandCallbacks()
    {
        std::deque<PendingStep>& pending = PendingSteps();
        while (!pending.empty() && pending.front().InvokeIfReady())
            pending.pop_front();
    }

    void DrainCommandCallbacks()
    {
        // Orderly shutdown: the world loop has stopped but the DB pools still run. Deliver outstanding outcomes to
        // the log (players are gone), waiting a bounded time for queued operations to finish.
        s_shuttingDown = true;
        auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!PendingSteps().empty() && std::chrono::steady_clock::now() < deadline)
        {
            ProcessCommandCallbacks();
            if (!PendingSteps().empty())
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }

        if (!PendingSteps().empty())
            LOG_ERROR("module.morphdeck", "Shutdown: {} MorphDeck command step(s) still pending; their outcome is "
                "unknown. Check affected characters with .morphdeck status.", PendingSteps().size());
    }

    bool EnsureWindCurlItem(Player* player, bool announce)
    {
        PlayerData* data = GetData(player);
        if (!OwnsCard(*data, CARD_PURRLI))
            return false;

        if (player->HasItemCount(ITEM_WIND_CURL, 1, true))
            return true;

        if (!player->AddItem(ITEM_WIND_CURL, 1))
        {
            Send(player, TEXT_BAGS_FULL);
            return false;
        }

        if (announce)
            Send(player, TEXT_ITEM_GIVEN);

        LOG_INFO("module.morphdeck", "Wind Curl item issued to {} ({}).", player->GetName(),
            player->GetGUID().ToString());
        return true;
    }

    void RemoveLegacyPlaceholder(Player* player)
    {
        // Pre-M0 builds taught Sentry Totem to every Purrli bonder. Shamans keep it: it is a real shaman spell
        // and there is no record of who learned it legitimately.
        if (player->getClass() == CLASS_SHAMAN)
            return;

        if (!OwnsCard(*GetData(player), CARD_PURRLI) || !player->HasSpell(SPELL_LEGACY_PLACEHOLDER))
            return;

        player->removeSpell(SPELL_LEGACY_PLACEHOLDER, SPEC_MASK_ALL, false);
        LOG_INFO("module.morphdeck", "Removed legacy placeholder spell {} from {} ({}).", SPELL_LEGACY_PLACEHOLDER,
            player->GetName(), player->GetGUID().ToString());
    }

    std::string FormatDeckHeader(Player* player)
    {
        PlayerData const* data = GetData(player);
        return Format(player->GetSession(), TEXT_DECK_HEADER, uint32(data->cards.size()), DECK_CAPACITY,
            CurrentEnergy(*data), GetConfig().GetRules().maxEnergy);
    }

    std::vector<DeckLine> FormatDeckLines(Player* player)
    {
        PlayerData const* data = GetData(player);
        WorldSession const* session = player->GetSession();

        std::vector<DeckLine> lines;
        lines.reserve(DECK_CAPACITY);
        uint32 index = 0;
        for (CardDef const& def : CARD_DEFS)
        {
            ++index;
            if (OwnsCard(*data, def.cardId))
                lines.push_back({ Format(session, TEXT_DECK_OWNED, index, def.name, def.fragmentName), true });
            else
                lines.push_back({ Format(session, TEXT_DECK_UNKNOWN, index), false });
        }

        return lines;
    }
}
