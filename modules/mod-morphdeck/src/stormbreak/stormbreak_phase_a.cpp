/* Stormbreak Arena — Phase A feasibility slice (memory-only). */
#include "Chat.h"
#include "CommandScript.h"
#include "Creature.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "WorldSession.h"

#include <chrono>
#include <cmath>
#include <unordered_map>

using namespace Acore::ChatCommands;
using namespace std::chrono_literals;

namespace Stormbreak
{
constexpr uint32 ArenaMap = 44;
constexpr float ArenaX = 0.0f, ArenaY = 0.0f, ArenaZ = 20.0f, ArenaO = 0.0f;
constexpr uint32 BotEntry = 900100;
constexpr float InitialRadius = 30.0f;
constexpr float ShrunkRadius = 20.0f;
constexpr uint32 GaleArcDamage = 24;
constexpr float GaleArcRange = 8.0f;
constexpr float GaleArcKnockback = 4.0f;
constexpr uint32 BoundaryDamage = 200;

struct State
{
    uint32 map;
    float x, y, z, o;
    ObjectGuid bot;
    float radius = 0.0f;
    std::chrono::steady_clock::time_point lastAbility{};
};

static std::unordered_map<ObjectGuid, State> Sessions;

static void Countdown(ObjectGuid guid, uint32 number)
{
    if (Player* player = ObjectAccessor::FindPlayer(guid))
        if (Sessions.contains(guid))
        {
            if (number)
                player->GetSession()->SendAreaTriggerMessage("Stormbreak — {}", number);
            else
                player->GetSession()->SendAreaTriggerMessage("FIGHT!");
        }
}

static void BoundaryTick(ObjectGuid guid)
{
    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.radius <= 0.0f)
        return;

    float dx = player->GetPositionX() - ArenaX;
    float dy = player->GetPositionY() - ArenaY;
    if (dx * dx + dy * dy > it->second.radius * it->second.radius)
    {
        player->GetSession()->SendAreaTriggerMessage("The storm burns!");
        player->EnvironmentalDamage(DAMAGE_FIRE, BoundaryDamage);
    }
    player->m_Events.AddEventAtOffset([guid] { BoundaryTick(guid); }, 2s);
}

static void ShrinkOnce(ObjectGuid guid)
{
    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end())
        return;
    it->second.radius = ShrunkRadius;
    player->GetSession()->SendAreaTriggerMessage("The storm shrinks!");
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
            { "status", HandleStatus, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "ability", HandleAbility, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No }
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
            player->GetPositionY(), player->GetPositionZ(), player->GetOrientation(), ObjectGuid::Empty,
            0.0f, {} });
        player->TeleportTo(ArenaMap, ArenaX, ArenaY, ArenaZ, ArenaO);

        ObjectGuid guid = player->GetGUID();
        player->m_Events.AddEventAtOffset([guid] { Countdown(guid, 3); }, 1s);
        player->m_Events.AddEventAtOffset([guid] { Countdown(guid, 2); }, 2s);
        player->m_Events.AddEventAtOffset([guid] { Countdown(guid, 1); }, 3s);
        player->m_Events.AddEventAtOffset([guid]
        {
            Countdown(guid, 0);
            if (auto it = Sessions.find(guid); it != Sessions.end())
            {
                it->second.radius = InitialRadius;
                if (Player* active = ObjectAccessor::FindPlayer(guid))
                {
                    if (Creature* bot = active->SummonCreature(BotEntry, active->GetPositionX() + 5.0f,
                        active->GetPositionY(), active->GetPositionZ(), active->GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN))
                        it->second.bot = bot->GetGUID();
                    active->m_Events.AddEventAtOffset([guid] { BoundaryTick(guid); }, 2s);
                    active->m_Events.AddEventAtOffset([guid] { ShrinkOnce(guid); }, 15s);
                }
            }
        }, 4s);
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

    static bool HandleAbility(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        auto it = Sessions.find(player->GetGUID());
        if (it == Sessions.end())
        {
            handler->PSendSysMessage("Stormbreak: not inside.");
            return true;
        }
        if (it->second.radius <= 0.0f)
        {
            handler->PSendSysMessage("Stormbreak: fight has not started.");
            return true;
        }

        auto now = std::chrono::steady_clock::now();
        if (now - it->second.lastAbility < 5s)
        {
            handler->PSendSysMessage("Stormbreak: Gale Arc on cooldown.");
            return true;
        }
        Creature* bot = ObjectAccessor::GetCreature(*player, it->second.bot);
        if (!bot || !bot->IsAlive())
        {
            handler->PSendSysMessage("Stormbreak: no rival.");
            return true;
        }

        float distance = player->GetDistance(bot);
        if (distance > GaleArcRange)
        {
            handler->PSendSysMessage("Stormbreak: Gale Arc out of range ({:.0f}/{:.0f} yd).", distance, GaleArcRange);
            return true;
        }

        it->second.lastAbility = now;
        Unit::DealDamage(player, bot, GaleArcDamage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE);
        float angle = player->GetAngle(bot);
        bot->GetMotionMaster()->MovePoint(0, bot->GetPositionX() + GaleArcKnockback * std::cos(angle),
            bot->GetPositionY() + GaleArcKnockback * std::sin(angle), bot->GetPositionZ());
        handler->PSendSysMessage("Stormbreak: Gale Arc hit for {}! Rival knocked back.", GaleArcDamage);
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
