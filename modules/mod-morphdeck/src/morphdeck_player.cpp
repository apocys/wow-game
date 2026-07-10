/*
 * MorphDeck AzerothCore module — player lifecycle hooks.
 */

#include "Chat.h"
#include "ConfigValueCache.h"
#include "Creature.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "morphdeck_state.h"

namespace MorphDeck
{
    enum class Config
    {
        Enabled,
        LoginMessage,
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
        PLAYERHOOK_ON_CREATURE_KILL
    }) { }

    void OnPlayerLogin(Player* player) override
    {
        if (!MorphDeck::GetConfig().GetConfigValue<bool>(MorphDeck::Config::Enabled))
            return;

        MorphDeck::EnsurePlayerState(player);

        if (MorphDeck::GetConfig().GetConfigValue<bool>(MorphDeck::Config::LoginMessage))
            ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccffMorphDeck|r: module loaded. Use .morphdeck status");
    }

    void OnPlayerCreatureKill(Player* killer, Creature* killed) override
    {
        if (!killer || !killed || !MorphDeck::GetConfig().GetConfigValue<bool>(MorphDeck::Config::Enabled))
            return;

        if (killed->GetEntry() != MorphDeck::CREATURE_PURRLI_ENTRY)
            return;

        if (MorphDeck::GrantPurrli(killer))
        {
            ChatHandler(killer->GetSession()).PSendSysMessage("|cff66ccffMorphDeck|r: Purrli bonded. Deck 1/12. Wind Curl fragment unlocked.");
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
        WORLDHOOK_ON_BEFORE_CONFIG_LOAD
    }) { }

    void OnBeforeConfigLoad(bool reload) override
    {
        MorphDeck::GetConfig().Initialize(reload);
    }
};

void AddMorphdeckPlayerScripts()
{
    new MorphdeckPlayerScript();
    new MorphdeckWorldScript();
}
