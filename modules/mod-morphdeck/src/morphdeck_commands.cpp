/*
 * MorphDeck AzerothCore module — chat/console commands. Thin: logic lives in morphdeck_mgr.
 *
 * | Command                         | Account level     |
 * |---------------------------------|-------------------|
 * | .morphdeck                      | SEC_PLAYER        |
 * | .morphdeck status [name]        | SEC_PLAYER        |
 * | .morphdeck deck                 | SEC_PLAYER        |
 * | .morphdeck grant <card> [name]  | SEC_GAMEMASTER    |
 * | .morphdeck reset [name]         | SEC_ADMINISTRATOR |
 *
 * The world `command` table rows (2026_12_06_02 / 2026_12_08_01) carry the same levels; the core lets the DB
 * value override the compiled one, so keep both in sync.
 * A name argument to `status` is only honoured for GMs and the console; players always see their own deck.
 * Grant, reset and offline status run on the character DB's FIFO async queue (see morphdeck_db.h). Each write is
 * verified by a read queued behind it; the reply follows that read on a later world tick, in command order. A
 * failed or unconfirmed write is reported to the invoker and makes an online target reload from the database.
 */

#include "Chat.h"
#include "CommandScript.h"
#include "Log.h"
#include "Player.h"
#include "Util.h"
#include "WorldSession.h"
#include "morphdeck_chat.h"
#include "morphdeck_config.h"
#include "morphdeck_defs.h"
#include "morphdeck_mgr.h"

using namespace Acore::ChatCommands;

namespace
{
    /// Resolves the target: explicit name, else self in-game. Console without a name is an error.
    bool ResolveTarget(ChatHandler* handler, Optional<PlayerIdentifier>& target)
    {
        if (target)
            return true;

        if (handler->IsConsole())
        {
            MorphDeck::ReplyInOrder(handler, MorphDeck::Format(nullptr, MorphDeck::TEXT_USAGE_NAME));
            handler->SetSentErrorMessage(true);
            return false;
        }

        target = PlayerIdentifier::FromSelf(handler);
        return target.has_value();
    }

    MorphDeck::CardDef const* FindGrantableCard(std::string_view name)
    {
        for (MorphDeck::CardDef const& def : MorphDeck::CARD_DEFS)
            if (def.creatureEntry && StringEqualI(def.name, name))
                return &def;

        return nullptr;
    }
}

class MorphdeckCommandScript : public CommandScript
{
public:
    MorphdeckCommandScript() : CommandScript("MorphdeckCommandScript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable morphdeckCommandTable =
        {
            { "status", HandleStatusCommand, SEC_PLAYER,        Console::Yes },
            { "deck",   HandleDeckCommand,   SEC_PLAYER,        Console::No  },
            { "grant",  HandleGrantCommand,  SEC_GAMEMASTER,    Console::Yes },
            { "reset",  HandleResetCommand,  SEC_ADMINISTRATOR, Console::Yes },
            { "",       HandleSelfCommand,   SEC_PLAYER,        Console::Yes }
        };

        static ChatCommandTable commandTable =
        {
            { "morphdeck", morphdeckCommandTable }
        };

        return commandTable;
    }

    static bool HandleStatusCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        using namespace MorphDeck;

        if (!GetConfig().IsEnabled())
        {
            Send(handler, TEXT_DISABLED);
            return true;
        }

        // Players may only inspect their own deck.
        if (!handler->IsConsole() && !handler->IsAvailable(SEC_GAMEMASTER))
            target.reset();

        if (!ResolveTarget(handler, target))
            return false;

        CommandStatus(InvokerFor(handler), target->GetGUID(), target->GetName());
        return true;
    }

    // Bare `.morphdeck`: the invoker's own status. It takes no argument, so text after it (for example `grant` or
    // `reset` typed by an account below their level, which hides those sub-commands) fails to parse and the core
    // shows the sub-command list, instead of reading the word as a character name.
    static bool HandleSelfCommand(ChatHandler* handler)
    {
        return HandleStatusCommand(handler, std::nullopt);
    }

    static bool HandleDeckCommand(ChatHandler* handler)
    {
        using namespace MorphDeck;

        if (!GetConfig().IsEnabled())
        {
            Send(handler, TEXT_DISABLED);
            return true;
        }

        Player* player = handler->GetPlayer();
        if (!player)
            return false;

        RequireLoad(player);
        if (!GetData(player)->loaded)
        {
            Send(handler, TEXT_NOT_LOADED);
            return true;
        }

        handler->SendSysMessage(FormatDeckHeader(player));
        for (DeckLine const& line : FormatDeckLines(player))
            handler->SendSysMessage(line.text);

        return true;
    }

    static bool HandleGrantCommand(ChatHandler* handler, std::string cardName, Optional<PlayerIdentifier> target)
    {
        using namespace MorphDeck;

        CardDef const* def = FindGrantableCard(cardName);
        if (!def)
        {
            ReplyInOrder(handler, Acore::StringFormat(
                "MorphDeck: unknown or not yet obtainable card '{}'. Grantable: purrli.", cardName));
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (!ResolveTarget(handler, target))
            return false;

        CommandGrant(InvokerFor(handler), target->GetGUID(), target->GetName(), *def);
        return true;
    }

    static bool HandleResetCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        using namespace MorphDeck;

        if (!ResolveTarget(handler, target))
            return false;

        CommandReset(InvokerFor(handler), target->GetGUID(), target->GetName());
        return true;
    }
};

void AddMorphdeckCommandScripts()
{
    new MorphdeckCommandScript();
}
