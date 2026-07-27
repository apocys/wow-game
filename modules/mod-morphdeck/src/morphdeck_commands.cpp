/*
 * MorphDeck AzerothCore module — developer commands.
 */

#include "CharacterCache.h"
#include "Chat.h"
#include "CommandScript.h"
#include "DatabaseEnv.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Optional.h"
#include "Player.h"
#include "RBAC.h"
#include "morphdeck_creatures.h"
#include "morphdeck_mote.h"
#include "morphdeck_state.h"

#include <algorithm>

using namespace Acore::ChatCommands;

class MorphdeckCommandScript : public CommandScript
{
public:
    MorphdeckCommandScript() : CommandScript("MorphdeckCommandScript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable morphdeckGrantCommandTable =
        {
            { "purrli", HandleMorphdeckGrantPurrliCommand, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::Yes }
        };

        static ChatCommandTable morphdeckNestCommandTable =
        {
            { "set-state", HandleMorphdeckNestSetStateCommand, rbac::RBAC_PERM_COMMAND_GM, Console::Yes }
        };

        static ChatCommandTable morphdeckCommandTable =
        {
            { "status", HandleMorphdeckStatusCommand, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::Yes },
            { "form",   HandleMorphdeckFormCommand,   rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "absorb", HandleMorphdeckAbsorbCommand, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "deck",   HandleMorphdeckDeckCommand,   rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "sync",   HandleMorphdeckSyncCommand,   rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "events", HandleMorphdeckEventsCommand, rbac::RBAC_PERM_COMMAND_GM, Console::Yes },
            { "census", HandleMorphdeckCensusCommand, rbac::RBAC_PERM_COMMAND_GM, Console::Yes },
            { "nest",   morphdeckNestCommandTable },
            { "grant",  morphdeckGrantCommandTable },
            { "",       HandleMorphdeckStatusCommand, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::Yes }
        };

        static ChatCommandTable commandTable =
        {
            { "morphdeck", morphdeckCommandTable }
        };

        return commandTable;
    }

    static bool HandleMorphdeckStatusCommand(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
        {
            handler->PSendSysMessage("MorphDeck status: module loaded. Use in-game .morphdeck status for character deck state.");
            handler->PSendSysMessage("Next milestone: spawn/kill Purrli entry {} -> Deck 1/12 -> Wind Curl.", MorphDeck::CREATURE_PURRLI_ENTRY);
            return true;
        }

        MorphDeck::EnsurePlayerState(player);
        MorphDeck::PlayerSummary summary = MorphDeck::LoadSummary(player->GetGUID().GetCounter());
        handler->PSendSysMessage("MorphDeck: Deck {}/12, fragments {}, Wind Curl energy {}, Purrli {}.",
            summary.cardCount,
            summary.fragmentCount,
            summary.windCurlEnergy,
            summary.hasPurrli ? "owned" : "missing");
        handler->PSendSysMessage("Visual rule: reuse AzerothCore/WoW models/spells first; preserve cute card-creature identity.");
        return true;
    }

    static bool HandleMorphdeckFormCommand(ChatHandler* handler, Optional<std::string> what)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;

        // Bare `.morphdeck form` keeps the Phase 2 Slime<->Human toggle;
        // `.morphdeck form <name>` is the P8 creature-form shift.
        if (!what || what->empty())
            MorphDeck::ToggleForm(player);
        else
            MorphDeck::ShiftForm(player, *what);
        return true;
    }

    // P4.4/P4.5: the explicit Absorb action against the selected creature.
    static bool HandleMorphdeckAbsorbCommand(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;

        MorphDeck::TryAbsorb(player, handler->getSelectedCreature());
        return true;
    }

    // P4.6/P8: the collection view — discovered cards show name + lore,
    // undiscovered slots stay silhouettes. Paginated (20 slots per page):
    // `.morphdeck deck [page]`; owned cards across all pages are summarized.
    static bool HandleMorphdeckDeckCommand(ChatHandler* handler, Optional<uint32> pageArg)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;

        MorphDeck::EnsurePlayerState(player);
        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();

        constexpr uint32 slotsPerPage = 20;
        uint32 const pageCount = (MorphDeck::Creatures::RosterSize + slotsPerPage - 1) / slotsPerPage;
        uint32 const page = std::clamp<uint32>(pageArg.value_or(1), 1, pageCount);
        uint32 const first = (page - 1) * slotsPerPage + 1; // card ids are 1-based
        uint32 const last = first + slotsPerPage - 1;

        uint32 owned = 0;
        for (MorphDeck::Creatures::CreatureDef const& def : MorphDeck::Creatures::Roster)
        {
            bool const has = MorphDeck::HasCard(guid, def.cardId);
            if (has)
                ++owned;
            if (def.cardId < first || def.cardId > last)
                continue;
            if (has)
                handler->PSendSysMessage("|cff66ccff{:3}.|r {} |cff888888({})|r x{} {}",
                    def.cardId, def.name, def.family,
                    MorphDeck::GetFragmentQuantity(guid, def.fragmentId), def.fragmentName);
            else
                handler->PSendSysMessage("|cff444444{:3}. ??? — a silhouette waits in the wild.|r", def.cardId);
        }
        handler->PSendSysMessage("MorphDeck: {}/{} preserved — page {}/{} (.morphdeck deck <page>).",
            owned, MorphDeck::Creatures::RosterSize, page, pageCount);
        return true;
    }

    // P9: machine-readable deck sync for the WoWee client's Deck Collection
    // panel. Emits compact `MDC|...` system-message lines the client filters
    // out of chat and parses (same pattern as the Stormbreak SBREC feed):
    //   MDC|v=1|BEGIN|total=138
    //   MDC|v=1|CARD|id=1|frag=3|form=1     (one line per OWNED card)
    //   MDC|v=1|NEST|family=Fox|state=dead  (GM-5.2: one line per nest whose
    //                                        state != healthy; tombstones)
    //   MDC|v=1|END|owned=12
    // Undiscovered cards are never listed — the client shows silhouettes.
    static bool HandleMorphdeckSyncCommand(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;

        MorphDeck::EnsurePlayerState(player);
        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();

        std::string const formToken = MorphDeck::LoadActiveFormToken(guid);

        handler->PSendSysMessage("MDC|v=1|BEGIN|total={}", MorphDeck::Creatures::RosterSize);
        uint32 owned = 0;
        for (MorphDeck::Creatures::CreatureDef const& def : MorphDeck::Creatures::Roster)
        {
            if (!MorphDeck::HasCard(guid, def.cardId))
                continue;
            ++owned;
            bool const isForm = (formToken == "Card:" + std::to_string(def.cardId));
            handler->PSendSysMessage("MDC|v=1|CARD|id={}|frag={}|form={}",
                def.cardId, MorphDeck::GetFragmentQuantity(guid, def.fragmentId), isForm ? 1 : 0);
        }

        // GM-5.2 deck tombstones: non-healthy nests ride the same feed so the
        // panel can grey out (fading) or tombstone (dead) family cards on the
        // next sync — no client restart, no chat noise (MDC lines are
        // filtered client-side like every other MDC record).
        if (QueryResult nests = CharacterDatabase.Query(
                "SELECT family, state FROM morphdeck_nests WHERE state != 'healthy' ORDER BY nest_id"))
        {
            do
            {
                Field* fields = nests->Fetch();
                handler->PSendSysMessage("MDC|v=1|NEST|family={}|state={}",
                    fields[0].Get<std::string>(), fields[1].Get<std::string>());
            } while (nests->NextRow());
        }

        handler->PSendSysMessage("MDC|v=1|END|owned={}", owned);
        return true;
    }

    // GM-0.3 proof/inspection surface: dump the newest firehose rows.
    // GM/console only — players never see the event stream.
    static bool HandleMorphdeckEventsCommand(ChatHandler* handler, Optional<uint32> countArg)
    {
        uint32 const count = std::min<uint32>(countArg.value_or(10), 50);
        QueryResult result = CharacterDatabase.Query(
            "SELECT id, ts, event_type, player_guid, creature_entry, map, zone, payload "
            "FROM character_morphdeck_events ORDER BY id DESC LIMIT {}", count);

        if (!result)
        {
            handler->PSendSysMessage("MorphDeck events: firehose is empty.");
            return true;
        }

        handler->PSendSysMessage("MorphDeck events (newest first):");
        do
        {
            Field* fields = result->Fetch();
            handler->PSendSysMessage("#{} [{}] {} player={} entry={} map={} zone={} {}",
                fields[0].Get<uint64>(), fields[1].Get<std::string>(),
                fields[2].Get<std::string>(), fields[3].Get<uint32>(),
                fields[4].Get<uint32>(), fields[5].Get<uint16>(),
                fields[6].Get<uint32>(), fields[7].Get<std::string>());
        } while (result->NextRow());
        return true;
    }

    // GM-2.5 census: per-nest expected entries vs. live spawns, emitted as
    // MDC|v=1|NEST|... lines (QA + future client map layer). GM/console only.
    static bool HandleMorphdeckCensusCommand(ChatHandler* handler)
    {
        QueryResult nests = CharacterDatabase.Query(
            "SELECT nest_id, family, state, entries FROM morphdeck_nests ORDER BY nest_id");
        if (!nests)
        {
            handler->PSendSysMessage("MorphDeck census: no nests registered.");
            return true;
        }

        do
        {
            Field* fields = nests->Fetch();
            std::string const nestId = fields[0].Get<std::string>();
            std::string const family = fields[1].Get<std::string>();
            std::string const state = fields[2].Get<std::string>();
            std::string const entries = fields[3].Get<std::string>();

            uint32 expected = entries.empty() ? 0
                : 1 + static_cast<uint32>(std::count(entries.begin(), entries.end(), ','));
            uint32 live = 0;
            if (!entries.empty())
                if (QueryResult count = WorldDatabase.Query(
                        "SELECT COUNT(*) FROM creature WHERE id IN ({})", entries))
                    live = count->Fetch()[0].Get<uint64>();

            handler->PSendSysMessage("MDC|v=1|NEST|id={}|family={}|state={}|expected={}|live={}",
                nestId, family, state, expected, live);
        } while (nests->NextRow());
        return true;
    }

    // GM-1/GM-2 actuator surface: flip a nest's lifecycle state. The change
    // is logged to the event firehose so the GM journal can cite it.
    static bool HandleMorphdeckNestSetStateCommand(ChatHandler* handler,
        std::string nestId, std::string state)
    {
        if (state != "healthy" && state != "fading" && state != "dead")
        {
            handler->PSendSysMessage("MorphDeck nest: state must be healthy|fading|dead.");
            return false;
        }

        QueryResult exists = CharacterDatabase.Query(
            "SELECT state FROM morphdeck_nests WHERE nest_id = '{}'", nestId);
        if (!exists)
        {
            handler->PSendSysMessage("MorphDeck nest: '{}' not found.", nestId);
            return false;
        }

        std::string const previous = exists->Fetch()[0].Get<std::string>();
        CharacterDatabase.Execute(
            "UPDATE morphdeck_nests SET state = '{}', state_since = NOW() "
            "WHERE nest_id = '{}'", state, nestId);
        CharacterDatabase.Execute(
            "INSERT INTO character_morphdeck_events (event_type, payload) VALUES "
            "('NEST_STATE', '{{\"nest\":\"{}\",\"from\":\"{}\",\"to\":\"{}\"}}')",
            nestId, previous, state);
        handler->PSendSysMessage("MorphDeck nest: {} {} -> {}.", nestId, previous, state);
        return true;
    }

    static bool HandleMorphdeckGrantPurrliCommand(ChatHandler* handler, Optional<std::string> charName)
    {
        Player* player = handler->GetPlayer();

        // In-game, no name argument: grant to self (original behaviour, includes spell learn).
        if (player && !charName)
        {
            if (MorphDeck::GrantPurrli(player))
                handler->PSendSysMessage("MorphDeck: Purrli granted. Deck 1/12. Wind Curl fragment unlocked.");
            else
                handler->PSendSysMessage("MorphDeck: Purrli already owned.");
            return true;
        }

        // Console/SOAP (or in-game with explicit name): resolve character by name.
        if (!charName)
        {
            handler->PSendSysMessage("MorphDeck: usage from console: morphdeck grant purrli <charName>");
            return false;
        }

        std::string name = *charName;
        if (!normalizePlayerName(name))
        {
            handler->PSendSysMessage("MorphDeck: invalid character name '{}'.", name);
            return false;
        }

        ObjectGuid guid = sCharacterCache->GetCharacterGuidByName(name);
        if (!guid)
        {
            handler->PSendSysMessage("MorphDeck: character '{}' not found.", name);
            return false;
        }

        // Prefer the full Player path when the character is online (spell learn side effect).
        if (Player* target = ObjectAccessor::FindPlayerByName(name))
        {
            if (MorphDeck::GrantPurrli(target))
                handler->PSendSysMessage("MorphDeck: Purrli granted to {} (online). Deck 1/12. Wind Curl fragment unlocked.", name);
            else
                handler->PSendSysMessage("MorphDeck: {} already owns Purrli.", name);
            return true;
        }

        if (MorphDeck::GrantPurrliByGuid(guid.GetCounter()))
            handler->PSendSysMessage("MorphDeck: Purrli granted to {} (guid {}). Deck 1/12. Wind Curl fragment unlocked.", name, guid.GetCounter());
        else
            handler->PSendSysMessage("MorphDeck: {} already owns Purrli.", name);

        return true;
    }
};

void AddMorphdeckCommandScripts()
{
    new MorphdeckCommandScript();
}
