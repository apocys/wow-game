/*
 * MorphDeck AzerothCore module — developer commands.
 */

#include "CharacterCache.h"
#include "Chat.h"
#include "CommandScript.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Optional.h"
#include "Player.h"
#include "RBAC.h"
#include "morphdeck_creatures.h"
#include "morphdeck_mote.h"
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
            { "purrli", HandleMorphdeckGrantPurrliCommand, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::Yes }
        };

        static ChatCommandTable morphdeckCommandTable =
        {
            { "status", HandleMorphdeckStatusCommand, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::Yes },
            { "form",   HandleMorphdeckFormCommand,   rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "absorb", HandleMorphdeckAbsorbCommand, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "deck",   HandleMorphdeckDeckCommand,   rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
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

    static bool HandleMorphdeckFormCommand(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;

        MorphDeck::ToggleForm(player);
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

    // P4.6: the collection view — discovered cards show name + lore,
    // undiscovered slots stay silhouettes.
    static bool HandleMorphdeckDeckCommand(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;

        MorphDeck::EnsurePlayerState(player);
        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();

        uint32 owned = 0;
        for (MorphDeck::Creatures::CreatureDef const& def : MorphDeck::Creatures::Roster)
        {
            if (MorphDeck::HasCard(guid, def.cardId))
            {
                ++owned;
                handler->PSendSysMessage("|cff66ccff{:2}.|r {} |cff888888({})|r x{} {}",
                    def.cardId, def.name, def.family,
                    MorphDeck::GetFragmentQuantity(guid, def.fragmentId), def.fragmentName);
            }
            else
                handler->PSendSysMessage("|cff444444{:2}. ??? — a silhouette waits in the nursery.|r", def.cardId);
        }
        handler->PSendSysMessage("MorphDeck: {}/{} preserved.", owned, MorphDeck::Creatures::RosterSize);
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
