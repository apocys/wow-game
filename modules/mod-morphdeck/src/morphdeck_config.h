/*
 * MorphDeck AzerothCore module — configuration (conf/morphdeck.conf.dist).
 */

#ifndef MORPHDECK_CONFIG_H
#define MORPHDECK_CONFIG_H

#include "ConfigValueCache.h"
#include "morphdeck_energy.h"

namespace MorphDeck
{
    enum class Config
    {
        Enabled,
        LoginMessage,
        GroupBondRange,
        WindCurlMaxEnergy,
        WindCurlEnergyCost,
        WindCurlRegenPerMinute,
        WindCurlAnnounceUse,
        NumConfigs,
    };

    class ConfigData : public ConfigValueCache<Config>
    {
    public:
        ConfigData() : ConfigValueCache(Config::NumConfigs) { }

        void BuildConfigCache() override;

        bool IsEnabled() const { return GetConfigValue<bool>(Config::Enabled); }
        bool LoginMessage() const { return GetConfigValue<bool>(Config::LoginMessage); }
        float GroupBondRange() const { return GetConfigValue<float>(Config::GroupBondRange); }
        bool AnnounceUse() const { return GetConfigValue<bool>(Config::WindCurlAnnounceUse); }
        EnergyRules GetRules() const;
    };

    ConfigData& GetConfig();
}

#endif // MORPHDECK_CONFIG_H
