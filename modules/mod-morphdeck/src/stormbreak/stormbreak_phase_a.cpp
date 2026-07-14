/* Stormbreak Arena — Phase A feasibility slice (memory-only). */
#include "Chat.h"
#include "CommandScript.h"
#include "Creature.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "WorldSession.h"

#include <chrono>
#include <unordered_map>

using namespace Acore::ChatCommands;
using namespace std::chrono_literals;

namespace Stormbreak
{
constexpr uint32 ArenaMap = 44;
constexpr float ArenaX = 0.0f, ArenaY = 0.0f, ArenaZ = 20.0f, ArenaO = 0.0f;
constexpr uint32 BotEntry = 900100;

struct State
{
    uint32 map;
    float x, y, z, o;
    ObjectGuid bot;
};

static std::unordered_map<ObjectGuid, State> Sessions;

static void Countdown(ObjectGuid guid, uint32 number)
{
    if (Player* player = ObjectAccessor::FindPlayer(guid))
        if (Sessions.contains(guid))
            player->GetSession()->SendAreaTriggerMessage(number ? "Stormbreak — {}" : "FIGHT!", number);
}

static void Cleanup(Player* player, bool restore)
{
    auto it = Sessions.find(player->GetGUID());
    if (it == Sessions.end())
        return;

    State state = it->second;
    if (Creature* bot = ObjectAccessor::GetCreature(*player, state.bot))
        bot->DespawnOrUnsummon();
    Sessions.erase(it);

    if (restore)
        player->TeleportTo(state.map, state.x, state.y, state.z, state.o);
}

class Commands final : public CommandScript
{
public:
    Commands() : CommandScript("StormbreakCommands") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable sub =
        {
            { "enter", HandleEnter, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "leave", HandleLeave, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "status", HandleStatus, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No }
        };
        static ChatCommandTable root = { { "stormbreak", sub } };
        return root;
    }

    static bool HandleEnter(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        if (Sessions.contains(player->GetGUID()))
        {
            handler->PSendSysMessage("Stormbreak: already inside.");
            return true;
        }

        Sessions.emplace(player->GetGUID(), State{ player->GetMapId(), player->GetPositionX(),
            player->GetPositionY(), player->GetPositionZ(), player->GetOrientation(), ObjectGuid::Empty });
        player->TeleportTo(ArenaMap, ArenaX, ArenaY, ArenaZ, ArenaO);

        ObjectGuid guid = player->GetGUID();
        player->m_Events.AddEventAtOffset([guid] { Countdown(guid, 3); }, 1s);
        player->m_Events.AddEventAtOffset([guid] { Countdown(guid, 2); }, 2s);
        player->m_Events.AddEventAtOffset([guid]
        {
            Countdown(guid, 1);
            if (Player* active = ObjectAccessor::FindPlayer(guid))
                if (auto it = Sessions.find(guid); it != Sessions.end())
                    if (Creature* bot = active->SummonCreature(BotEntry, active->GetPositionX() + 5.0f,
                        active->GetPositionY(), active->GetPositionZ(), active->GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN))
                        it->second.bot = bot->GetGUID();
        }, 3s);
        player->m_Events.AddEventAtOffset([guid] { Countdown(guid, 0); }, 4s);
        handler->PSendSysMessage("Stormbreak: entering arena.");
        return true;
    }

    static bool HandleLeave(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        if (!Sessions.contains(player->GetGUID()))
        {
            handler->PSendSysMessage("Stormbreak: not inside.");
            return true;
        }
        Cleanup(player, true);
        handler->PSendSysMessage("Stormbreak: returned.");
        return true;
    }

    static bool HandleStatus(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        handler->PSendSysMessage("Stormbreak: {}.", player && Sessions.contains(player->GetGUID()) ? "inside" : "outside");
        return true;
    }
};

class Logout final : public PlayerScript
{
public:
    Logout() : PlayerScript("StormbreakLogout", { PLAYERHOOK_ON_LOGOUT }) { }
    void OnPlayerLogout(Player* player) override { Cleanup(player, false); }
};
}

void AddStormbreakPhaseAScripts()
{
    new Stormbreak::Commands();
    new Stormbreak::Logout();
}
