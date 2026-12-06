/*
 * MorphDeck AzerothCore module — player and world hooks. Thin: logic lives in morphdeck_mgr.
 */

#include "Creature.h"
#include "Group.h"
#include "Item.h"
#include "Log.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "morphdeck_chat.h"
#include "morphdeck_config.h"
#include "morphdeck_db.h"
#include "morphdeck_energy.h"
#include "morphdeck_mgr.h"
#include <vector>

namespace
{
    void BondOne(Player* recipient, MorphDeck::CardDef const& def, bool notifyRepeat)
    {
        using namespace MorphDeck;

        switch (GrantCard(recipient, def))
        {
            case BondResult::Granted:
            {
                PlayerData const* data = GetData(recipient);
                Send(recipient, TEXT_BOND_NEW, def.name, uint32(data->cards.size()), DECK_CAPACITY, def.fragmentName);
                if (def.cardId == CARD_PURRLI)
                    EnsureWindCurlItem(recipient, true);
                break;
            }
            case BondResult::AlreadyOwned:
                if (notifyRepeat)
                    Send(recipient, TEXT_BOND_REPEAT, def.name);
                break;
            default:
                break;
        }
    }

    /// Bond credit follows the creature's tap, like XP and loot, whoever landed the killing blow (a player, a
    /// pet, another player or an NPC such as a guard). The tap holder bonds; tapping group members in range bond
    /// too. A killer who is part of the tap gets the repeat notice instead of the recorded loot recipient.
    void HandleDeath(Creature* killed, Unit* killer)
    {
        using namespace MorphDeck;

        if (!GetConfig().IsEnabled())
            return;

        // The core cleared the tap if the kill gives no reward (e.g. not enough player damage).
        if (!killed->hasLootRecipient())
            return;

        CardDef const* def = FindCardByCreature(killed->GetEntry());
        if (!def)
            return;

        Player* killerPlayer = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        Player* credited = (killerPlayer && killed->isTappedBy(killerPlayer)) ? killerPlayer
            : killed->GetLootRecipient();
        if (credited && (!credited->IsInWorld() || credited->GetMap() != killed->GetMap()))
            credited = nullptr;

        if (credited)
            BondOne(credited, *def, true);

        float const range = GetConfig().GroupBondRange();
        Group* group = killed->GetLootRecipientGroup();
        if (!group || range <= 0.0f)
            return;

        // Collect first, then grant: granting must not happen while iterating the group list.
        std::vector<Player*> members;
        for (GroupReference* itr = group->GetFirstMember(); itr != nullptr; itr = itr->next())
        {
            Player* member = itr->GetSource();
            if (!member || member == credited || !member->IsInWorld())
                continue;

            if (member->GetMap() != killed->GetMap() || !member->IsWithinDistInMap(killed, range))
                continue;

            members.push_back(member);
        }

        // Repeat notices only go to the credited player, so farming in a group does not spam everyone.
        for (Player* member : members)
            BondOne(member, *def, false);
    }

    void FailWindCurlCast(Player* player, uint8 castCount)
    {
        // The client has greyed the item and waits for a cast result; send one so it is released.
        // SPELL_FAILED_DONT_REPORT avoids a misleading client error ("Not enough rage"); the module chat line
        // explains the failure instead.
        if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(MorphDeck::SPELL_WIND_CURL_EFFECT))
            Spell::SendCastResult(player, spellInfo, castCount, SPELL_FAILED_DONT_REPORT);
    }
}

class MorphdeckPlayerScript : public PlayerScript
{
public:
    MorphdeckPlayerScript() : PlayerScript("MorphdeckPlayerScript", {
        PLAYERHOOK_ON_LOGIN,
        PLAYERHOOK_ON_DELETE_FROM_DB,
        PLAYERHOOK_CAN_CAST_ITEM_USE_SPELL
    }) { }

    void OnPlayerLogin(Player* player) override
    {
        if (!MorphDeck::GetConfig().IsEnabled())
            return;

        MorphDeck::RequireLoad(player);

        if (MorphDeck::GetConfig().LoginMessage())
            MorphDeck::Send(player, MorphDeck::TEXT_LOGIN);
    }

    void OnPlayerDeleteFromDB(CharacterDatabaseTransaction trans, uint32 guid) override
    {
        // Cleanup must not depend on the feature flag.
        MorphDeck::DB::AppendDeleteCharacter(trans, guid);
    }

    bool OnPlayerCanCastItemUseSpell(Player* player, Item* item, SpellCastTargets const& /*targets*/,
        uint8 castCount, uint32 /*glyphIndex*/) override
    {
        using namespace MorphDeck;

        // Every item use in the game passes through here: keep the early-out first and cheap.
        if (!item || item->GetEntry() != ITEM_WIND_CURL)
            return true;

        if (!GetConfig().IsEnabled())
        {
            Send(player, TEXT_DISABLED);
            FailWindCurlCast(player, castCount);
            return false;
        }

        RequireLoad(player);
        PlayerData const* data = GetData(player);
        if (!data->loaded)
        {
            Send(player, TEXT_NOT_LOADED);
            FailWindCurlCast(player, castCount);
            return false;
        }

        // Stale item after a reset: fail silently.
        if (!OwnsCard(*data, CARD_PURRLI))
        {
            FailWindCurlCast(player, castCount);
            return false;
        }

        EnergyRules const rules = GetConfig().GetRules();
        uint32 const current = CurrentEnergy(*data);
        if (current < rules.cost)
        {
            Send(player, TEXT_ENERGY_LOW, current, rules.cost);
            FailWindCurlCast(player, castCount);
            return false;
        }

        // Do not spend here: the cast can still fail in the core (mounted, stunned, on cooldown, ...).
        return true;
    }
};

/// Every unit death in the world: Unit::Kill calls this after rewards, for any killer (player, pet, NPC).
class MorphdeckUnitScript : public UnitScript
{
public:
    MorphdeckUnitScript() : UnitScript("MorphdeckUnitScript", true, {
        UNITHOOK_ON_UNIT_DEATH
    }) { }

    void OnUnitDeath(Unit* unit, Unit* killer) override
    {
        // Keep the early-out first and cheap.
        Creature* killed = unit ? unit->ToCreature() : nullptr;
        if (!killed || !MorphDeck::FindCardByCreature(killed->GetEntry()))
            return;

        HandleDeath(killed, killer);
    }
};

/// Energy is debited here, at the end of Spell::cast, which the core only reaches for a cast that passed every
/// check and selected its targets. PLAYERHOOK_ON_SPELL_CAST fires earlier, before the final CheckCast, so a cast
/// rejected there would have been charged.
class MorphdeckSpellScript : public AllSpellScript
{
public:
    MorphdeckSpellScript() : AllSpellScript("MorphdeckSpellScript", {
        ALLSPELLHOOK_ON_CAST
    }) { }

    void OnSpellCast(Spell* spell, Unit* caster, SpellInfo const* spellInfo, bool /*skipCheck*/) override
    {
        using namespace MorphDeck;

        // Every successful cast in the world passes through here: keep the early-out first and cheap.
        if (!spellInfo || spellInfo->Id != SPELL_WIND_CURL_EFFECT || !caster || !spell->m_castItemGUID)
            return;

        Player* player = caster->ToPlayer();
        if (!player)
            return;

        Item* item = player->GetItemByGuid(spell->m_castItemGUID);
        if (!item || item->GetEntry() != ITEM_WIND_CURL)
            return;

        PlayerData* data = GetData(player);
        EnergyRules const rules = GetConfig().GetRules();
        uint32 const now = CurrentUnixTime();
        SpendResult const result = TrySpend(data->energy, data->energyTs, now, rules);
        if (!result.ok)
        {
            // Only reachable if energy changed between the gate and the cast (e.g. a config reload).
            LOG_DEBUG("module.morphdeck", "Wind Curl cast by {} without enough energy; not charged.",
                player->GetGUID().ToString());
            return;
        }

        data->energy = result.energyAfter;
        data->energyTs = now;
        DB::SaveEnergy(player->GetGUID().GetCounter(), result.energyAfter, now);

        if (GetConfig().AnnounceUse())
            Send(player, TEXT_ENERGY_SPENT, result.energyAfter, rules.maxEnergy);
    }
};

class MorphdeckWorldScript : public WorldScript
{
public:
    MorphdeckWorldScript() : WorldScript("MorphdeckWorldScript", {
        WORLDHOOK_ON_BEFORE_CONFIG_LOAD,
        WORLDHOOK_ON_UPDATE,
        WORLDHOOK_ON_SHUTDOWN
    }) { }

    void OnShutdown() override
    {
        MorphDeck::DrainCommandCallbacks();
    }

    void OnUpdate(uint32 /*diff*/) override
    {
        MorphDeck::ProcessCommandCallbacks();
    }

    void OnBeforeConfigLoad(bool reload) override
    {
        MorphDeck::GetConfig().Initialize(reload);
        MorphDeck::DB::CheckWorkerThreads();
    }
};

void AddMorphdeckPlayerScripts()
{
    new MorphdeckPlayerScript();
    new MorphdeckUnitScript();
    new MorphdeckSpellScript();
    new MorphdeckWorldScript();
}
