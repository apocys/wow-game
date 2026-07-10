/*
 * MorphDeck AzerothCore module — developer commands.
 */

#include "Chat.h"
#include "CommandScript.h"
#include "RBAC.h"

using namespace Acore::ChatCommands;

class MorphdeckCommandScript : public CommandScript
{
public:
    MorphdeckCommandScript() : CommandScript("MorphdeckCommandScript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable morphdeckCommandTable =
        {
            { "status", HandleMorphdeckStatusCommand, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::Yes },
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
        handler->PSendSysMessage("MorphDeck status: module loaded. Next milestone: Purrli -> Deck 1/12 -> Wind Curl.");
        handler->PSendSysMessage("Visual rule: reuse AzerothCore/WoW models/spells first; preserve cute card-creature identity.");
        return true;
    }
};

void AddMorphdeckCommandScripts()
{
    new MorphdeckCommandScript();
}
