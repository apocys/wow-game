/*
 * MorphDeck AzerothCore module — localized, crash-safe message formatting and sending.
 *
 * Do not call ChatHandler::PSendModuleSysMessage / PGetParseModuleString: on a missing module_string row
 * the core returns an invalid pointer (ObjectMgr::GetModuleString). Use MorphDeck::Format / Send instead.
 */

#ifndef MORPHDECK_CHAT_H
#define MORPHDECK_CHAT_H

#include "Chat.h"
#include "Player.h"
#include "morphdeck_text.h"
#include <exception>
#include <fmt/format.h>
#include <string>

class WorldSession;

namespace MorphDeck
{
    /// DB text for the session's locale (console: server DBC locale); the compiled-in default when missing.
    std::string RawText(WorldSession const* session, Text id);

    /// Logs (once per text id) that a module_string row could not be formatted.
    void LogFormatError(Text id, char const* what);

    template<typename... Args>
    std::string Format(WorldSession const* session, Text id, Args const&... args)
    {
        std::string const raw = RawText(session, id);
        try
        {
            return fmt::vformat(raw, fmt::make_format_args(args...));
        }
        catch (std::exception const& e)
        {
            LogFormatError(id, e.what());
        }

        try
        {
            return fmt::vformat(DefaultText(id), fmt::make_format_args(args...));
        }
        catch (std::exception const&)
        {
            return DefaultText(id);
        }
    }

    template<typename... Args>
    void Send(ChatHandler* handler, Text id, Args const&... args)
    {
        handler->SendSysMessage(Format(handler->GetSession(), id, args...));
    }

    template<typename... Args>
    void Send(Player* player, Text id, Args const&... args)
    {
        ChatHandler handler(player->GetSession());
        Send(&handler, id, args...);
    }
}

#endif // MORPHDECK_CHAT_H
