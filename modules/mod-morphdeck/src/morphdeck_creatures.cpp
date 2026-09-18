/*
 * MorphDeck AzerothCore module — Phase 4 creatures + Weaken/Absorb runtime.
 *
 * Thin adapter over the pure contracts in morphdeck_creatures.h (roster) and
 * morphdeck_absorb.h (weaken/absorb rules):
 *
 *   * P4.2/P4.3 — the 12 creatures themselves live in world SQL
 *     (2026_07_22_00_morphdeck_p4_roster.sql); AI/aggro/leash/respawn are
 *     native creature_template behavior, matching the reuse-first rule.
 *   * P4.4 — a UnitScript marks roster creatures Weakened when player damage
 *     drives them into the threshold; death/evade/combat-exit clear the mark.
 *     `.morphdeck absorb` evaluates the pure verdict on observed server
 *     state and answers every failure with readable feedback.
 *   * P4.5 — grants are layered exactly-once: success despawns the spawn
 *     (replays lose their target), the card PK makes cards per-character
 *     unique, fragments saturate at the anti-farm cap, and death hooks grant
 *     nothing (normal damage alone can never produce a card).
 *   * Party rule — quest/kill credit is group-wide via native
 *     RewardPlayerAndGroupAtEvent; the card/fragment belongs to the one
 *     player who absorbs. Tap eligibility is core loot ownership.
 *   * P4.6 — `.morphdeck deck` renders the collection: discovered names +
 *     lore, silhouette placeholders ("???") for the undiscovered.
 */

#include "Chat.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "morphdeck_absorb.h"
#include "morphdeck_act1.h"
#include "morphdeck_creatures.h"
#include "morphdeck_larder.h"
#include "morphdeck_events.h"
#include "morphdeck_milestones.h"
#include "morphdeck_state.h"

#include <mutex>
#include <unordered_map>

namespace
{
    // Weakened marks, keyed by creature GUID → mark timestamp (game ms).
    // Map updates may run on worker threads, so guard the map. Entries are
    // erased on death/evade/combat-exit and checked against the freshness
    // window on read, so stale marks cannot grant.
    std::mutex WeakenedLock;
    std::unordered_map<ObjectGuid, uint32> WeakenedMarks;

    void MarkWeakened(ObjectGuid guid)
    {
        std::lock_guard<std::mutex> guard(WeakenedLock);
        WeakenedMarks[guid] = GameTime::GetGameTimeMS().count();
    }

    void ClearWeakened(ObjectGuid guid)
    {
        std::lock_guard<std::mutex> guard(WeakenedLock);
        WeakenedMarks.erase(guid);
    }

    bool IsWeakenedFresh(ObjectGuid guid)
    {
        std::lock_guard<std::mutex> guard(WeakenedLock);
        auto it = WeakenedMarks.find(guid);
        if (it == WeakenedMarks.end())
            return false;
        return MorphDeck::Absorb::MarkFresh(it->second, GameTime::GetGameTimeMS().count());
    }

    char const* VerdictText(MorphDeck::Absorb::Verdict verdict)
    {
        using MorphDeck::Absorb::Verdict;
        switch (verdict)
        {
            case Verdict::NoTarget:
                return "there is nothing there to preserve.";
            case Verdict::NotRosterCreature:
                return "that creature's essence does not answer you.";
            case Verdict::TargetDead:
                return "too late — death erases; only the living can be preserved.";
            case Verdict::TargetNotYours:
                return "another's struggle binds that creature. It is not yours to take.";
            case Verdict::NotWeakened:
                return "it still resists. Weaken it first — but do not kill it.";
            case Verdict::CasterDead:
                return "you cannot preserve anything while you are unwritten yourself.";
            case Verdict::FragmentsSaturated:
                return "you carry all of that essence you can hold.";
            case Verdict::FamilyFaded:
                return "its family's nest has gone dark. Nothing flows from the faded — restore the nest first.";
            default:
                return "";
        }
    }
}

// P4.4: mark/clear the Weakened state from observed combat events.
class MorphdeckWeakenUnitScript final : public UnitScript
{
public:
    MorphdeckWeakenUnitScript() : UnitScript("MorphdeckWeakenUnitScript", true, {
        UNITHOOK_ON_DAMAGE,
        UNITHOOK_ON_UNIT_DEATH,
        UNITHOOK_ON_UNIT_ENTER_EVADE_MODE,
        UNITHOOK_ON_UNIT_EXIT_COMBAT
    }) { }

    void OnDamage(Unit* attacker, Unit* victim, uint32& damage) override
    {
        if (!attacker || !victim)
            return;

        Creature* creature = victim->ToCreature();
        if (!creature || !MorphDeck::Creatures::IsRosterEntry(MorphDeck::Larder::AbsorbAlias(creature->GetEntry())))
            return;

        uint64 const health = creature->GetHealth();
        uint64 const maxHealth = creature->GetMaxHealth();
        if (!maxHealth)
            return;

        uint64 const remaining = health > damage ? health - damage : 0;
        uint32 const projectedPct = static_cast<uint32>(remaining * 100 / maxHealth);

        if (MorphDeck::Absorb::MarksWeakened(
                true,
                attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != nullptr,
                projectedPct))
            MarkWeakened(creature->GetGUID());
    }

    // Death-before-absorb: the mark dies with the creature — death hooks
    // grant nothing (P4.5). GM-0: a fresh mark at death means a capturable
    // creature was erased instead of preserved — ABSORB_FAIL.
    void OnUnitDeath(Unit* unit, Unit* /*killer*/) override
    {
        Creature* creature = unit ? unit->ToCreature() : nullptr;
        if (!creature)
            return;

        if (MorphDeck::Creatures::IsRosterEntry(MorphDeck::Larder::AbsorbAlias(creature->GetEntry()))
            && IsWeakenedFresh(creature->GetGUID()))
            MorphDeck::Events::AbsorbFail(creature, creature->GetEntry());

        ClearWeakened(creature->GetGUID());
    }

    void OnUnitEnterEvadeMode(Unit* unit, uint8 /*evadeReason*/) override
    {
        if (unit && unit->ToCreature())
            ClearWeakened(unit->GetGUID());
    }

    void OnUnitExitCombat(Unit* unit) override
    {
        if (unit && unit->ToCreature())
            ClearWeakened(unit->GetGUID());
    }
};

namespace MorphDeck::Larder
{
    void OnAbsorb(Player* player, Creature* target);
}

namespace MorphDeck
{
    // The explicit Absorb action (P4.4/P4.5). Single decision point:
    // observe server state, evaluate the pure verdict, then act on it.
    bool TryAbsorb(Player* player, Creature* target)
    {
        if (!player)
            return false;

        ChatHandler handler(player->GetSession());

        // Larder variants (Broodmother, Fading Kit) preserve as Bunbelle.
        Creatures::CreatureDef const* def = target
            ? Creatures::FindByEntry(Larder::AbsorbAlias(target->GetEntry()))
            : nullptr;

        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();

        Absorb::Request request;
        request.hasTarget = target != nullptr;
        request.isRosterEntry = def != nullptr;
        request.casterAlive = player->IsAlive();
        if (target)
        {
            request.targetAlive = target->IsAlive();
            request.tapEligible = !target->hasLootRecipient() || target->isTappedBy(player);
            request.weakenedFresh = IsWeakenedFresh(target->GetGUID());
        }
        if (def)
        {
            EnsurePlayerState(player);
            request.ownsCard = HasCard(guid, def->cardId);
            request.fragmentsSaturated =
                GetFragmentQuantity(guid, def->fragmentId) >= Absorb::FragmentCapPerSpecies;
            // GM-4.3 scarcity: a dead nest stops the family's essence
            // worldwide. Nest membership is entry-keyed (morphdeck_nests
            // registry), so relocated spawns still obey their family fate.
            if (QueryResult nest = CharacterDatabase.Query(
                    "SELECT state FROM morphdeck_nests WHERE FIND_IN_SET({}, entries)",
                    def->entry))
                request.familyFaded =
                    nest->Fetch()[0].Get<std::string>() == "dead";
        }

        Absorb::Verdict const verdict = Absorb::Evaluate(request);
        if (!Absorb::Grants(verdict))
        {
            handler.PSendSysMessage("|cff66ccffMote|r: {}", VerdictText(verdict));
            return false;
        }

        // Grant first, then despawn: if the process dies between the two, a
        // replay finds no weakened mark (cleared below) and no target after
        // respawn tap rules — never a second grant (card PK + fragment cap
        // still hold regardless).
        if (verdict == Absorb::Verdict::GrantCard)
        {
            GrantCardAndFragment(guid, def->cardId, def->entry, def->name, def->fragmentId, def->fragmentName);
            handler.PSendSysMessage(
                "|cff66ccffMote|r: {} is preserved — its shape, its warmth, its {}. Deck {}/{}.",
                def->name, def->fragmentName,
                LoadSummary(guid).cardCount, Creatures::RosterSize);
            handler.PSendSysMessage("|cff888888{}|r", def->lore);

            // P8.7: crossing a collection threshold grants a title and
            // unlocks milestone quests (exactly-once inside Evaluate).
            Milestones::Evaluate(player);
        }
        else
        {
            AddFragment(guid, def->fragmentId, def->fragmentName);
            handler.PSendSysMessage(
                "|cff66ccffMote|r: {} already lives in your deck; you draw another {}.",
                def->name, def->fragmentName);
        }

        // Group-wide quest/kill credit through the native party-credit path;
        // the card/fragment stays with the absorbing player alone.
        player->RewardPlayerAndGroupAtEvent(def->entry, target);

        // Act 1 "What You Keep" (900008): a successful absorb ALSO fires the
        // absorb-only proxy credit (900151, template-only, never spawned) —
        // kill credit can never satisfy that objective, absorb always does.
        player->RewardPlayerAndGroupAtEvent(Act1::NpcEssenceProxy, target);

        // GM-0: the firehose sees every preservation (and first-time card).
        Events::AbsorbSuccess(player, target, def->entry,
            verdict == Absorb::Verdict::GrantCard, def->cardId);

        // C.3 Hollow Larder: room order, kits, Broodmother — no-op outside the Larder.
        Larder::OnAbsorb(player, target);

        ClearWeakened(target->GetGUID());
        target->DespawnOrUnsummon();
        return Absorb::Grants(verdict);
    }
}

void AddMorphdeckCreatureScripts()
{
    new MorphdeckWeakenUnitScript();
}
