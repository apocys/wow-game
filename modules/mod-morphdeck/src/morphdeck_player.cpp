/*
 * MorphDeck AzerothCore module — player lifecycle hooks.
 */

#include "Chat.h"
#include "ConfigValueCache.h"
#include "Player.h"
#include "ScriptMgr.h"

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
        PLAYERHOOK_ON_LOGIN
    }) { }

    void OnPlayerLogin(Player* player) override
    {
        if (!MorphDeck::GetConfig().GetConfigValue<bool>(MorphDeck::Config::Enabled) ||
            !MorphDeck::GetConfig().GetConfigValue<bool>(MorphDeck::Config::LoginMessage))
        {
            return;
        }

        ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccffMorphDeck|r: AzerothCore adaptation module loaded. Use .morphdeck status");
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
