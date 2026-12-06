/*
 * MorphDeck AzerothCore module — configuration.
 */

#include "morphdeck_config.h"
#include "Log.h"

namespace MorphDeck
{
    namespace
    {
        constexpr uint32 MAX_ENERGY_LIMIT = 10000; // character_morphdeck_state.wind_curl_energy is SMALLINT UNSIGNED
    }

    void ConfigData::BuildConfigCache()
    {
        SetConfigValue<bool>(Config::Enabled, "MorphDeck.Enable", true);
        SetConfigValue<bool>(Config::LoginMessage, "MorphDeck.LoginMessage", true);
        SetConfigValue<float>(Config::GroupBondRange, "MorphDeck.GroupBondRange", 74.0f, Reloadable::Yes,
            [](float const& value) { return value >= 0.0f && value <= 500.0f; }, ">= 0 and <= 500");
        SetConfigValue<uint32>(Config::WindCurlMaxEnergy, "MorphDeck.WindCurl.MaxEnergy", 100, Reloadable::Yes,
            [](uint32 const& value) { return value >= 1 && value <= MAX_ENERGY_LIMIT; }, ">= 1 and <= 10000");
        SetConfigValue<uint32>(Config::WindCurlEnergyCost, "MorphDeck.WindCurl.EnergyCost", 35);
        SetConfigValue<uint32>(Config::WindCurlRegenPerMinute, "MorphDeck.WindCurl.RegenPerMinute", 20);
        SetConfigValue<bool>(Config::WindCurlAnnounceUse, "MorphDeck.WindCurl.AnnounceUse", true);

        // The cost cannot exceed the maximum, or Wind Curl could never be used.
        uint32 const maxEnergy = GetConfigValue<uint32>(Config::WindCurlMaxEnergy);
        uint32 const cost = GetConfigValue<uint32>(Config::WindCurlEnergyCost);
        if (cost > maxEnergy)
        {
            LOG_WARN("module.morphdeck", "MorphDeck.WindCurl.EnergyCost ({}) exceeds MaxEnergy ({}); clamped to {}.",
                cost, maxEnergy, maxEnergy);
            OverwriteConfigValue<uint32>(Config::WindCurlEnergyCost, maxEnergy);
        }
    }

    EnergyRules ConfigData::GetRules() const
    {
        return {
            GetConfigValue<uint32>(Config::WindCurlMaxEnergy),
            GetConfigValue<uint32>(Config::WindCurlEnergyCost),
            GetConfigValue<uint32>(Config::WindCurlRegenPerMinute)
        };
    }

    ConfigData& GetConfig()
    {
        static ConfigData config;
        return config;
    }
}
