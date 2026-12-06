/*
 * MorphDeck AzerothCore module — module_string lookup with compiled-in fallback.
 */

#include "morphdeck_chat.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "WorldSession.h"
#include <mutex>
#include <unordered_set>

namespace MorphDeck
{
    std::string RawText(WorldSession const* session, Text id)
    {
        // Use the ModuleString overload: the locale overload returns an invalid pointer for a missing row.
        if (ModuleString const* row = sObjectMgr->GetModuleString(MODULE_NAME, id))
        {
            LocaleConstant const locale = session
                ? session->GetSessionDbLocaleIndex()
                : LocaleConstant(sObjectMgr->GetDBCLocaleIndex());

            if (size_t(locale) < row->Content.size() && !row->Content[locale].empty())
                return row->Content[locale];

            if (!row->Content.empty() && !row->Content[DEFAULT_LOCALE].empty())
                return row->Content[DEFAULT_LOCALE];
        }

        return DefaultText(id);
    }

    void LogFormatError(Text id, char const* what)
    {
        // Map threads may format concurrently; keep the "log once" set consistent.
        static std::mutex lock;
        static std::unordered_set<uint32> reported;

        std::lock_guard<std::mutex> guard(lock);
        if (reported.insert(id).second)
            LOG_ERROR("module.morphdeck", "module_string {} id {} cannot be formatted ({}); using the default text.",
                MODULE_NAME, uint32(id), what);
    }
}
