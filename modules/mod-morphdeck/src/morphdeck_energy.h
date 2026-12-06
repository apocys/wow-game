/*
 * MorphDeck AzerothCore module — Wind Curl energy math.
 *
 * Energy regenerates lazily from a timestamp: there is no tick and no periodic save.
 * Pure and constexpr so it is unit-tested without a server (tests/MorphdeckEnergyTest.cpp).
 */

#ifndef MORPHDECK_ENERGY_H
#define MORPHDECK_ENERGY_H

#include "Define.h"
#include <algorithm>

namespace MorphDeck
{
    struct EnergyRules
    {
        uint32 maxEnergy;        // > 0
        uint32 cost;
        uint32 regenPerMinute;   // 0 = no regen
    };

    /// Energy available at `now`, given the value stored at `storedTs` (unix seconds).
    ///  - storedTs == 0: never written, energy starts full.
    ///  - now <= storedTs (clock stepped back): stored value, capped, no regen.
    ///  - otherwise: stored + floor(elapsed * regenPerMinute / 60), capped at maxEnergy.
    constexpr uint32 CurrentEnergy(uint32 stored, uint32 storedTs, uint32 now, EnergyRules const& rules)
    {
        uint64 const maxEnergy = rules.maxEnergy;

        if (!storedTs)
            return rules.maxEnergy;

        uint64 const base = std::min<uint64>(stored, maxEnergy);
        if (now <= storedTs || !rules.regenPerMinute)
            return uint32(base);

        uint64 const elapsed = uint64(now) - uint64(storedTs);
        uint64 const gained = elapsed * uint64(rules.regenPerMinute) / 60;
        return uint32(std::min<uint64>(maxEnergy, base + gained));
    }

    struct SpendResult
    {
        bool ok;
        uint32 energyAfter;
    };

    /// Spends `rules.cost` if available. On failure the energy is unchanged (energyAfter == CurrentEnergy).
    constexpr SpendResult TrySpend(uint32 stored, uint32 storedTs, uint32 now, EnergyRules const& rules)
    {
        uint32 const current = CurrentEnergy(stored, storedTs, now, rules);
        if (current < rules.cost)
            return { false, current };

        return { true, current - rules.cost };
    }
}

#endif // MORPHDECK_ENERGY_H
