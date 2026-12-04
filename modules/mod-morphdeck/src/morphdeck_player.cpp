/*
 * MorphDeck AzerothCore module — player lifecycle hooks.
 */

#include "Chat.h"
#include "ConfigValueCache.h"
#include "Creature.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "morphdeck_creatures.h"
#include "morphdeck_events.h"
#include "morphdeck_milestones.h"
#include "morphdeck_state.h"

#include <chrono>
#include <iterator>

namespace MorphDeck
{
    enum class Config
    {
        Enabled,
        LoginMessage,
        EventRetentionDays,
        NumConfigs,
    };

    class ConfigData : public ConfigValueCache<Config>
    {
    public:
        ConfigData() : ConfigValueCache(Config::NumConfigs) { }

        void BuildConfigCache() override
        {
            SetConfigValue<bool>(Config::Enabled, "MorphDeck.Enable", true);
            SetConfigValue<bool>(Config::LoginMessage, "MorphDeck.LoginMessage", true);
            // GM-0.4: firehose retention window (days); prune runs at startup.
            SetConfigValue<uint32>(Config::EventRetentionDays, "MorphDeck.Events.RetentionDays", 30);
        }
    };

    ConfigData& GetConfig()
    {
        static ConfigData config;
        return config;
    }
}

class MorphdeckPlayerScript : public PlayerScript
{
public:
    MorphdeckPlayerScript() : PlayerScript("MorphdeckPlayerScript", {
        PLAYERHOOK_ON_LOGIN,
        PLAYERHOOK_ON_LOGOUT,
        PLAYERHOOK_ON_CREATURE_KILL
    }) { }

    // D4: staged intro narration, played once per character on first login.
    // Uses player->m_Events (dies with the player, safe on logout) and
    // re-resolves the player by GUID at each beat.
    static void SendIntroBeat(ObjectGuid guid, uint8 beat)
    {
        Player* player = ObjectAccessor::FindPlayer(guid);
        if (!player || !player->IsInWorld())
            return;

        static char const* kBeats[] = {
            "|cffffd100The world narrows to a single point of hunger.|r",
            "|cffffd100You are a Mote — the smallest possible will, wrapped in borrowed slime.|r",
            "|cffffd100Every creature you overcome leaves an echo: a card, a shape your body can remember.|r",
            "|cffffd100The Stormbreak Warden watches from the ruins ahead. Prove your hunger to begin.|r",
        };
        if (beat >= std::size(kBeats))
            return;

        ChatHandler(player->GetSession()).PSendSysMessage("{}", kBeats[beat]);
    }

    static void ScheduleIntro(Player* player)
    {
        ObjectGuid const guid = player->GetGUID();
        // First beat after 4s (past the loading screen), then every 5s.
        for (uint8 beat = 0; beat < 4; ++beat)
            player->m_Events.AddEventAtOffset(
                [guid, beat] { SendIntroBeat(guid, beat); },
                std::chrono::milliseconds(4000 + 5000 * beat));
    }

    void OnPlayerLogin(Player* player) override
    {
        if (!MorphDeck::GetConfig().GetConfigValue<bool>(MorphDeck::Config::Enabled))
            return;

        MorphDeck::EnsurePlayerState(player);
        MorphDeck::Events::Login(player);

        // P8.7: retroactive milestone catch-up — decks that crossed a
        // threshold before this feature shipped get their titles/unlocks
        // on the next login (exactly-once inside Evaluate).
        MorphDeck::Milestones::Evaluate(player);

        if (MorphDeck::GetConfig().GetConfigValue<bool>(MorphDeck::Config::LoginMessage))
            ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccffMorphDeck|r: module loaded. Use .morphdeck status");

        ObjectGuid::LowType const lowGuid = player->GetGUID().GetCounter();
        if (!MorphDeck::HasSeenIntro(lowGuid))
        {
            MorphDeck::MarkIntroSeen(lowGuid);
            ScheduleIntro(player);
        }
    }

    void OnPlayerLogout(Player* player) override
    {
        if (player && MorphDeck::GetConfig().GetConfigValue<bool>(MorphDeck::Config::Enabled))
            MorphDeck::Events::Logout(player);
    }

    void OnPlayerCreatureKill(Player* killer, Creature* killed) override
    {
        if (!killer || !killed || !MorphDeck::GetConfig().GetConfigValue<bool>(MorphDeck::Config::Enabled))
            return;

        // GM-0: every roster-creature kill enters the firehose — the GM
        // reads kill-vs-absorb ratios from these rows.
        if (MorphDeck::Creatures::IsRosterEntry(killed->GetEntry()))
            MorphDeck::Events::CreatureKill(killer, killed, killed->GetEntry());

        if (killed->GetEntry() != MorphDeck::CREATURE_PURRLI_ENTRY)
            return;

        if (MorphDeck::GrantPurrli(killer))
        {
            ChatHandler(killer->GetSession()).PSendSysMessage("|cff66ccffMorphDeck|r: Purrli bonded. Deck 1/12. Wind Curl fragment unlocked.");
            MorphDeck::Milestones::Evaluate(killer);
        }
        else
        {
            ChatHandler(killer->GetSession()).PSendSysMessage("|cff66ccffMorphDeck|r: Purrli resonance already recorded.");
        }
    }
};

class MorphdeckWorldScript : public WorldScript
{
public:
    MorphdeckWorldScript() : WorldScript("MorphdeckWorldScript", {
        WORLDHOOK_ON_BEFORE_CONFIG_LOAD,
        WORLDHOOK_ON_STARTUP
    }) { }

    void OnBeforeConfigLoad(bool reload) override
    {
        MorphDeck::GetConfig().Initialize(reload);
    }

    // GM-0.4: prune firehose rows past the retention window once per boot.
    void OnStartup() override
    {
        if (MorphDeck::GetConfig().GetConfigValue<bool>(MorphDeck::Config::Enabled))
            MorphDeck::Events::Prune(
                MorphDeck::GetConfig().GetConfigValue<uint32>(MorphDeck::Config::EventRetentionDays));
    }
};

void AddMorphdeckPlayerScripts()
{
    new MorphdeckPlayerScript();
    new MorphdeckWorldScript();
}
