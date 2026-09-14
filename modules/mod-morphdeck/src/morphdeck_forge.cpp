/*
 * MorphDeck AzerothCore module — Phase 5 v0 spell crafting runtime.
 *
 * Thin adapter over the pure recipe contract in morphdeck_forge.h:
 *   * Forge Warden (900114) gossip lists every recipe with the player's live
 *     fragment count; picking one crafts it (consume fragments, learnSpell,
 *     persist) or unmakes it (refund fragments, removeSpell, forget).
 *   * Login re-applies persisted recipes so crafted spells survive anything
 *     that strips learned spells (race/class validation, migrations).
 *   * Every craft/unmake lands one CRAFT_SPELL / UNMAKE_SPELL row in the GM
 *     firehose via MorphDeck::Events.
 *
 * Fragments are the only currency; the forge never touches gold, XP or
 * inventory. Recipes are versioned (Forge::Version) — a future cost change
 * refunds at the version recorded on the row, not today's cost.
 */

#include "Chat.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "morphdeck_events.h"
#include "morphdeck_forge.h"
#include "morphdeck_state.h"

#include <string>

using namespace MorphDeck;

namespace
{
    // Gossip actions: 100+recipeId = craft, 200+recipeId = unmake.
    constexpr uint32 ActionCraftBase = 100;
    constexpr uint32 ActionUnmakeBase = 200;

    bool IsCrafted(ObjectGuid::LowType guid, uint32 recipeId)
    {
        return CharacterDatabase.Query(
            "SELECT 1 FROM character_morphdeck_recipes WHERE guid = {} AND recipe_id = {}", guid, recipeId) != nullptr;
    }

    void Say(Player* player, std::string const& text)
    {
        ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccffForge|r: {}", text);
    }

    bool Craft(Player* player, Forge::Recipe const& r)
    {
        ObjectGuid::LowType guid = player->GetGUID().GetCounter();
        uint32 have = GetFragmentQuantity(guid, r.fragmentId);
        Forge::CraftVerdict v = Forge::EvaluateCraft(&r, IsCrafted(guid, r.recipeId), have);
        if (v != Forge::CraftVerdict::Ok)
        {
            Say(player, Acore::StringFormat("{} ({}: {} / {}).", Forge::VerdictText(v), r.name, have, r.fragmentCost));
            return false;
        }

        // Consume, persist, grant — one transaction so a crash can't eat fragments without a spell.
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        trans->Append(Acore::StringFormat(
            "UPDATE character_morphdeck_fragments SET quantity = quantity - {} WHERE guid = {} AND fragment_id = {} AND quantity >= {}",
            r.fragmentCost, guid, r.fragmentId, r.fragmentCost));
        trans->Append(Acore::StringFormat(
            "INSERT INTO character_morphdeck_recipes (guid, recipe_id, spell_id, fragment_id, fragment_cost, version) VALUES ({}, {}, {}, {}, {}, {})",
            guid, r.recipeId, r.spellId, r.fragmentId, r.fragmentCost, Forge::Version));
        CharacterDatabase.CommitTransaction(trans);

        if (!player->HasSpell(r.spellId))
            player->learnSpell(r.spellId, false);

        Say(player, Acore::StringFormat("{} — |cffffd100{}|r is yours. Find it in your spellbook (P) and drag it to the bar.", r.flavor, r.name));
        Events::Emit("CRAFT_SPELL", player, nullptr, 0, Acore::StringFormat("{{\"recipe\":{},\"spell\":{},\"cost\":{}}}", r.recipeId, r.spellId, r.fragmentCost));
        return true;
    }

    bool Unmake(Player* player, Forge::Recipe const& r)
    {
        ObjectGuid::LowType guid = player->GetGUID().GetCounter();
        QueryResult row = CharacterDatabase.Query(
            "SELECT fragment_id, fragment_cost FROM character_morphdeck_recipes WHERE guid = {} AND recipe_id = {}", guid, r.recipeId);
        if (!row)
        {
            Say(player, "you do not carry that shape.");
            return false;
        }
        uint32 fragmentId = (*row)[0].Get<uint32>();
        uint32 refund = (*row)[1].Get<uint32>(); // refund what was paid, at the version paid

        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        trans->Append(Acore::StringFormat(
            "INSERT INTO character_morphdeck_fragments (guid, fragment_id, fragment_name, quantity) VALUES ({}, {}, '{}', {}) "
            "ON DUPLICATE KEY UPDATE quantity = quantity + {}",
            guid, fragmentId, r.name, refund, refund));
        trans->Append(Acore::StringFormat(
            "DELETE FROM character_morphdeck_recipes WHERE guid = {} AND recipe_id = {}", guid, r.recipeId));
        CharacterDatabase.CommitTransaction(trans);

        if (player->HasSpell(r.spellId))
            player->removeSpell(r.spellId, SPEC_MASK_ALL, false);

        Say(player, Acore::StringFormat("|cffffd100{}|r unmade — {} essence returned to you.", r.name, refund));
        Events::Emit("UNMAKE_SPELL", player, nullptr, 0, Acore::StringFormat("{{\"recipe\":{},\"spell\":{},\"refund\":{}}}", r.recipeId, r.spellId, refund));
        return true;
    }
}

class MorphdeckForgeWarden final : public CreatureScript
{
public:
    MorphdeckForgeWarden() : CreatureScript("morphdeck_forge_warden") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        // Quest menu first, or scripted items suppress the "!" (P8.7 lesson).
        if (creature->IsQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        ObjectGuid::LowType guid = player->GetGUID().GetCounter();
        for (Forge::Recipe const& r : Forge::Table)
        {
            if (IsCrafted(guid, r.recipeId))
            {
                AddGossipItemFor(player, GOSSIP_ICON_TRAINER,
                    Acore::StringFormat("Unmake {} (returns {} essence)", r.name, r.fragmentCost),
                    GOSSIP_SENDER_MAIN, ActionUnmakeBase + r.recipeId);
            }
            else
            {
                uint32 have = GetFragmentQuantity(guid, r.fragmentId);
                AddGossipItemFor(player, GOSSIP_ICON_TRAINER,
                    Acore::StringFormat("Forge {}  [{} / {} essence]", r.name, have, r.fragmentCost),
                    GOSSIP_SENDER_MAIN, ActionCraftBase + r.recipeId);
            }
        }
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 sender, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (sender != GOSSIP_SENDER_MAIN)
            return true;

        if (action >= ActionUnmakeBase)
        {
            if (Forge::Recipe const* r = Forge::Find(action - ActionUnmakeBase))
                Unmake(player, *r);
        }
        else if (action >= ActionCraftBase)
        {
            if (Forge::Recipe const* r = Forge::Find(action - ActionCraftBase))
                Craft(player, *r);
        }
        return true;
    }
};

void Forge::ReapplyOnLogin(Player* player)
{
    QueryResult rows = CharacterDatabase.Query(
        "SELECT recipe_id, spell_id FROM character_morphdeck_recipes WHERE guid = {}", player->GetGUID().GetCounter());
    if (!rows)
        return;
    do
    {
        uint32 recipeId = (*rows)[0].Get<uint32>();
        uint32 spellId = (*rows)[1].Get<uint32>();
        // Recipe table drift: a row crafted under an older spell mapping (e.g. Raptor Strike
        // 2973, unusable without a weapon) is migrated to the current id so old characters
        // keep a working spell without re-crafting.
        if (Recipe const* r = Find(recipeId); r && r->spellId != spellId)
        {
            if (player->HasSpell(spellId))
                player->removeSpell(spellId, SPEC_MASK_ALL, false);
            CharacterDatabase.Execute(
                "UPDATE character_morphdeck_recipes SET spell_id = {} WHERE guid = {} AND recipe_id = {}",
                r->spellId, player->GetGUID().GetCounter(), recipeId);
            spellId = r->spellId;
        }
        if (!player->HasSpell(spellId))
            player->learnSpell(spellId, false);
    } while (rows->NextRow());
}

class MorphdeckForgePlayerScript final : public PlayerScript
{
public:
    MorphdeckForgePlayerScript() : PlayerScript("MorphdeckForgePlayerScript", { PLAYERHOOK_ON_LOGIN }) { }
    void OnPlayerLogin(Player* player) override { Forge::ReapplyOnLogin(player); }
};

void AddMorphdeckForgeScripts()
{
    new MorphdeckForgeWarden();
    new MorphdeckForgePlayerScript();
}
