/* Stormbreak Arena — pure contestant-progression math.
 *
 * Header-only, dependency-free (only `Define.h` for the `uint32` alias) so the
 * exact same arithmetic can be exercised from the unit tests without linking any
 * core game object. These are session-scoped model numbers, not the player's
 * persisted level/health, and none of the live Unit health lives here.
 */
#ifndef STORMBREAK_PROGRESSION_H
#define STORMBREAK_PROGRESSION_H

#include "Define.h"

#include <array>
#include <limits>

namespace Stormbreak::Progression
{
constexpr uint32 LevelCap = 5;
// Cumulative XP required to have reached each level, indexed by (level - 1).
// XpThresholds[level] is therefore the bar to advance from `level` to `level + 1`.
constexpr std::array<uint32, LevelCap> XpThresholds = {{ 0, 25, 60, 105, 160 }};
constexpr uint32 BaseMaxHp = 100;
constexpr uint32 HpPerLevel = 12;

// Saturating unsigned add — the counter can never wrap past the 32-bit ceiling.
constexpr uint32 SaturatingAdd(uint32 value, uint32 amount)
{
    return value > std::numeric_limits<uint32>::max() - amount
        ? std::numeric_limits<uint32>::max() : value + amount;
}

// Generic capped heal: raise `current` by `amount` but never above `max`.
// Shared by the progression model's per-level HP growth and the live mote heal
// applied to real Unit health, so both saturate identically.
constexpr uint32 CappedHeal(uint32 current, uint32 max, uint32 amount)
{
    uint32 const raised = SaturatingAdd(current, amount);
    return raised < max ? raised : max;
}

// Model contestant numbers. Session-scoped; distinct from the player's real Unit.
struct Model
{
    uint32 level = 1;
    uint32 xp = 0;
    uint32 hp = BaseMaxHp;
    uint32 maxHp = BaseMaxHp;
};

// True while the accumulated XP is enough to reach the next level.
constexpr bool CanAdvance(Model const& model)
{
    return model.level < LevelCap && model.xp >= XpThresholds[model.level];
}

// Resolve a single level-up: grow the ceiling, then heal by the same amount
// capped to the new ceiling (a full-health model tops off to the new max).
constexpr void AdvanceOnce(Model& model)
{
    ++model.level;
    model.maxHp += HpPerLevel;
    model.hp = CappedHeal(model.hp, model.maxHp, HpPerLevel);
}

// Grant XP and resolve every level-up it unlocks. Pure mirror of the live
// GrantExperience state transition (which additionally emits player records).
constexpr void Advance(Model& model, uint32 amount)
{
    model.xp = SaturatingAdd(model.xp, amount);
    while (CanAdvance(model))
        AdvanceOnce(model);
}
}

#endif // STORMBREAK_PROGRESSION_H
