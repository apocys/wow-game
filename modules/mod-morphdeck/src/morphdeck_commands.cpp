/*
 * MorphDeck AzerothCore module — developer commands.
 */

#include "Chat.h"
#include "CommandScript.h"
#include "Player.h"
#include "RBAC.h"
#include "morphdeck_state.h"

using namespace Acore::ChatCommands;

class MorphdeckCommandScript : public CommandScript
{
public:
    MorphdeckCommandScript() : CommandScript("MorphdeckCommandScript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable morphdeckGrantCommandTable =
        {
            { "purrli", HandleMorphdeckGrantPurrliCommand, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No }
        };

        static ChatCommandTable morphdeckCommandTable =
        {
            { "status", HandleMorphdeckStatusCommand, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::Yes },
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

    static bool HandleMorphdeckGrantPurrliCommand(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
        {
            handler->PSendSysMessage("MorphDeck: .morphdeck grant purrli must be used in-game for now.");
            return false;
        }

        if (MorphDeck::GrantPurrli(player))
            handler->PSendSysMessage("MorphDeck: Purrli granted. Deck 1/12. Wind Curl fragment unlocked.");
        else
            handler->PSendSysMessage("MorphDeck: Purrli already owned.");

        return true;
    }
};

void AddMorphdeckCommandScripts()
{
    new MorphdeckCommandScript();
}
