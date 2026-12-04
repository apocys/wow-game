/* MorphDeck — pure spell-crafting (forge) contract, Phase 5 v0.
 *
 * Header-only and dependency-free (only `Define.h`, same pattern as
 * morphdeck_creatures.h / morphdeck_milestones.h) so the recipe table is a
 * unit-testable frozen contract without linking core.
 *
 * Product rule (MORPHDECK_MMO_PROGRESS §"No arbitrary runtime spell compiler"):
 * crafting combines approved fragments into VERSIONED, server-validated
 * recipes backed by NATIVE WoW spells. The forge never invents spell data —
 * each recipe maps N fragments to one Spell.dbc id already shipped in every
 * 3.3.5 client, so cooldowns, targeting, tooltips and the action bar are
 * core-owned and the client needs no patch.
 *
 * Launch recipes (v1). Spell ids evidenced against BOTH the server Spell.dbc
 * and the client Spell.dbc (they differ: the client ships a trimmed file).
 *   Wind Curl   → 5708 "Swoop"           (a curling wind-strike; melee, instant)
 *   Ember Wisp  → 701  "Firebolt"        (a spat ember; ranged, instant)
 *   Root Tangle → 8921 "Moonfire"        (nature bite over time)
 *   Wind Sigh   → 17   "Power Word: Shield" (a held breath that shields)
 * Names/lore are ours; mechanics are stock.
 *
 * Two hard constraints, both learned live (2026-09-14, C.2 gate):
 *   - EquippedItemClass must be -1/0. Raptor Strike (2973) requires a main-hand
 *     weapon (EquippedItemClass=2) and a Mote has none -> every cast fails with
 *     SPELL_FAILED_EQUIPPED_ITEM_CLASS_MAINHAND (30). Swoop/Firebolt are creature
 *     abilities with no gear requirement.
 *   - Prefer ids with NO SkillLineAbility row (Swoop, Firebolt) so the spell is
 *     immune to ValidateSkillLearnedBySpells regardless of realm config.
 *
 * A Mote has no class, so recipes deliberately cross class lines. The core's
 * `ValidateSkillLearnedBySpells` (worldserver.conf, default 1) would delete
 * any such spell at login; the MorphDeck realm runs it at 0 (see
 * conf/mod_morphdeck.conf.dist and the module README). The only "unbound"
 * ids in Spell.dbc are effect-36 trainer stubs that cannot be cast — do not
 * swap to them.
 *
 * Refund rule: unmaking a crafted spell at the forge returns every fragment
 * the recipe consumed (full refund, no tax) and removes the spell.
 */
#ifndef MORPHDECK_FORGE_H
#define MORPHDECK_FORGE_H

#include "Define.h"

#include <array>

namespace MorphDeck::Forge
{
constexpr uint32 Version = 1; // bump when a recipe's cost or spell changes

struct Recipe
{
    uint32 recipeId;       // stable id, persisted in character_morphdeck_recipes
    char const* name;      // player-facing
    uint32 fragmentId;     // character_morphdeck_fragments id consumed
    uint32 fragmentCost;   // quantity consumed (and refunded on unmake)
    uint32 spellId;        // native Spell.dbc id granted
    char const* flavor;    // one line of forge text
};

constexpr std::array<Recipe, 4> Table
{{
    { 1, "Wind Curl",   900101, 1, 5708, "the wind you kept from Purrli curls into your hand" },
    { 2, "Ember Wisp",  900201, 1,  701, "a fox's ember, folded small enough to throw" },
    { 3, "Root Tangle", 900213, 2, 8921, "bear-root, patient — it bites and keeps biting" },
    { 4, "Wind Sigh",   900212, 2,   17, "a wolf's held breath, worn like a second skin" },
}};

constexpr Recipe const* Find(uint32 recipeId)
{
    for (Recipe const& r : Table)
        if (r.recipeId == recipeId)
            return &r;
    return nullptr;
}

constexpr Recipe const* FindBySpell(uint32 spellId)
{
    for (Recipe const& r : Table)
        if (r.spellId == spellId)
            return &r;
    return nullptr;
}

enum class CraftVerdict : uint8
{
    Ok,
    UnknownRecipe,
    AlreadyCrafted,
    NotEnoughFragments,
};

// Pure decision: can `have` fragments craft `recipe` given it is/isn't already owned?
constexpr CraftVerdict EvaluateCraft(Recipe const* recipe, bool alreadyCrafted, uint32 have)
{
    if (!recipe)
        return CraftVerdict::UnknownRecipe;
    if (alreadyCrafted)
        return CraftVerdict::AlreadyCrafted;
    if (have < recipe->fragmentCost)
        return CraftVerdict::NotEnoughFragments;
    return CraftVerdict::Ok;
}

constexpr char const* VerdictText(CraftVerdict v)
{
    switch (v)
    {
        case CraftVerdict::Ok:                 return "the forge answers";
        case CraftVerdict::UnknownRecipe:      return "the forge does not know that shape";
        case CraftVerdict::AlreadyCrafted:     return "you already carry that";
        case CraftVerdict::NotEnoughFragments: return "not enough essence — absorb more";
    }
    return "";
}
} // namespace MorphDeck::Forge

// Runtime seam (morphdeck_forge.cpp): Forge Warden gossip lists recipes with
// live fragment counts; Craft consumes fragments + learnSpell + persists;
// Unmake refunds + removeSpell; login re-applies persisted recipes so a wipe
// of learned spells (race/class validation, migration) never loses a craft.
class Player;
namespace MorphDeck::Forge
{
    void ReapplyOnLogin(Player* player);
}

#endif // MORPHDECK_FORGE_H
