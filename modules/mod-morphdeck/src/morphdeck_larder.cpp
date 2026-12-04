/*
 * MorphDeck AzerothCore module — Hollow Larder runtime (C.3 / P6.1–P6.3).
 *
 * Thin adapter over morphdeck_larder.h. Everything that decides lives in the
 * header; this file gathers facts, keeps per-instance counters, opens doors
 * and hands out credit.
 *
 * Entry: the Larder Keeper (900155) at the Cradle teleports the player (and
 * its party, if grouped and nearby) into a fresh Deadmines instance in the
 * private LarderPhase. Vanilla Deadmines rows (phase 1) never render.
 * Exit: same gossip inside, or the instance's own portal.
 *
 * Absorb-order gimmick: MorphDeck::TryAbsorb calls Larder::OnAbsorb after a
 * successful preservation. The room advances only if the entry matches the
 * next expected size; on RoomCleared the room's ward-lock door opens.
 *
 * Boss: Broodmother Bunbelle is immune to players while any Fading Kit is
 * alive. Kits are absorb-only: a kit that DIES respawns after 20 s (erased,
 * not rescued — "rescue, not loot"). The third preserved kit lifts her
 * immunity; she is absorbable at Weakened like any alpha — kill credit for
 * 900030 is the absorb-only proxy 900159, never her death.
 *
 * Multi-player: a party shares the instance (native), quest credit goes
 * through RewardPlayerAndGroupAtEvent (native), the card belongs to the
 * absorber, and every party member in the map receives the Pollen Puff bonus
 * when the Broodmother is preserved (P6.3 party reward).
 */
#include "Chat.h"
#include "Creature.h"
#include "GameObject.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "morphdeck_creatures.h"
#include "morphdeck_larder.h"
#include "morphdeck_state.h"

#include <unordered_map>

namespace
{
    struct InstanceState
    {
        std::array<MorphDeck::Larder::RoomProgress, MorphDeck::Larder::RoomCount> rooms{};
        MorphDeck::Larder::BossState boss{};
    };

    // Keyed by InstanceId; a fresh instance starts clean, a destroyed one is forgotten.
    std::unordered_map<uint32, InstanceState> g_instances;

    InstanceState& StateFor(WorldObject const* obj)
    {
        return g_instances[obj->GetInstanceId()];
    }

    bool InLarder(WorldObject const* obj)
    {
        return obj && obj->GetMapId() == MorphDeck::Larder::MapId
            && (obj->GetPhaseMask() & MorphDeck::Larder::LarderPhase);
    }

    void Say(Player* player, char const* line)
    {
        ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccffMote|r: {}", line);
    }

    void OpenDoor(Map* map, uint32 goEntry)
    {
        for (auto const& [spawnId, go] : map->GetGameObjectBySpawnIdStore())
        {
            if (go->GetEntry() != goEntry)
                continue;
            go->SetLootState(GO_ACTIVATED);
            go->SetGoState(GO_STATE_ACTIVE);
        }
    }

    void SetBroodmotherImmunity(Map* map, bool immune)
    {
        for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
        {
            if (creature->GetEntry() != MorphDeck::Larder::NpcBroodmother)
                continue;
            creature->SetImmuneToPC(immune);
            if (immune)
                creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            else
                creature->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        }
    }

    // Everyone who will travel: the player plus grouped members within 40 yd.
    std::vector<Player*> Travellers(Player* player)
    {
        std::vector<Player*> out{ player };
        if (Group* group = player->GetGroup())
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
                if (Player* member = ref->GetSource())
                    if (member != player && member->IsInWorld() && member->IsWithinDistInMap(player, 40.0f))
                        out.push_back(member);
        return out;
    }

    // Deadmines entrance hall, facing the first tunnel.
    constexpr float EntryX = -16.4f, EntryY = -383.07f, EntryZ = 61.78f, EntryO = 1.86f;
    // Cradle Bloom, next to the Keeper.
    constexpr float HubX = -8944.0f, HubY = -140.0f, HubZ = 82.8f, HubO = 1.5f;
}

namespace MorphDeck::Larder
{
    void OnAbsorb(Player* player, Creature* target)
    {
        if (!player || !target || !InLarder(target))
            return;

        InstanceState& st = StateFor(target);
        uint32 const entry = target->GetEntry();

        if (entry == NpcFadingKit)
        {
            ++st.boss.kitsPreserved;
            player->RewardPlayerAndGroupAtEvent(NpcKitKept, target);
            if (BroodmotherVulnerable(st.boss))
            {
                SetBroodmotherImmunity(target->GetMap(), false);
                Say(player, "the last kit is safe. The Broodmother turns from the nest — she will fight you now, and you may keep her.");
            }
            else
                Say(player, "a kit, kept. She shields the others still.");
            return;
        }

        if (entry == NpcBroodmother)
        {
            st.boss.broodmotherPreserved = true;
            player->RewardPlayerAndGroupAtEvent(NpcLarderVault, target);
            // P6.3 party reward: every party member in the instance draws the rare fragment.
            for (MapReference const& ref : target->GetMap()->GetPlayers())
                if (Player* member = ref.GetSource())
                    if (member == player || (player->GetGroup() && player->GetGroup()->IsMember(member->GetGUID())))
                        for (uint32 i = 0; i < PartyFragmentBonus; ++i)
                            AddFragment(member->GetGUID().GetCounter(), BroodmotherFragmentId, "Pollen Puff");
            Say(player, "Broodmother Bunbelle is preserved — the vault's murals show it plain: the Hunger was FED, course by course. Appeasement was the first wrong answer.");
            return;
        }

        Room const* room = FindRoomByEntry(entry);
        if (!room)
            return;
        switch (OnRoomAbsorb(room, st.rooms[room->index], entry))
        {
            case AbsorbOutcome::Advanced:
                Say(player, "the ward-lock hums — the next portion is larger.");
                break;
            case AbsorbOutcome::RoomCleared:
                OpenDoor(target->GetMap(), room->door);
                // Quest 900028 counts rooms through the absorb-only proxy (900158): one
                // group-wide credit per room, never from a kill.
                player->RewardPlayerAndGroupAtEvent(NpcLarderEcho, target);
                Say(player, "portion complete. The pantry door unseals.");
                break;
            case AbsorbOutcome::OutOfOrder:
                Say(player, "kept — but out of order. The Feast Court served smallest first; the ward-lock does not forget.");
                break;
            default:
                break;
        }
    }
}

// Broodmother: immune until the kits are preserved; a kit that dies respawns.
class MorphdeckLarderCreatureScript final : public AllCreatureScript
{
public:
    MorphdeckLarderCreatureScript() : AllCreatureScript("MorphdeckLarderCreatureScript") { }

    void OnCreatureAddWorld(Creature* creature) override
    {
        if (!InLarder(creature))
            return;
        if (creature->GetEntry() == MorphDeck::Larder::NpcBroodmother)
        {
            bool const vulnerable = MorphDeck::Larder::BroodmotherVulnerable(StateFor(creature).boss);
            creature->SetImmuneToPC(!vulnerable);
            if (!vulnerable)
                creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        }
    }
};

class MorphdeckLarderUnitScript final : public UnitScript
{
public:
    MorphdeckLarderUnitScript() : UnitScript("MorphdeckLarderUnitScript", true, { UNITHOOK_ON_UNIT_DEATH }) { }

    void OnUnitDeath(Unit* unit, Unit* killer) override
    {
        Creature* creature = unit ? unit->ToCreature() : nullptr;
        if (!creature || !InLarder(creature))
            return;
        if (creature->GetEntry() == MorphDeck::Larder::NpcFadingKit && !MorphDeck::Larder::KitDeathCounts())
        {
            creature->SetRespawnDelay(20);
            if (Player* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr)
                Say(player, "the kit is erased, not kept. Weaken it — then Absorb. It will come back to the nest.");
        }
    }
};

// Larder Keeper: the door in and out.
class MorphdeckLarderKeeper final : public CreatureScript
{
public:
    MorphdeckLarderKeeper() : CreatureScript("npc_morphdeck_larder_keeper") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->IsQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());
        if (InLarder(player))
            AddGossipItemFor(player, GOSSIP_ICON_TAXI, "Leave the Larder.", GOSSIP_SENDER_MAIN, 2);
        else
            AddGossipItemFor(player, GOSSIP_ICON_TAXI, "Enter the Hollow Larder.", GOSSIP_SENDER_MAIN, 1);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == 1)
        {
            for (Player* p : Travellers(player))
            {
                p->SetPhaseMask(MorphDeck::Larder::LarderPhase, true);
                p->TeleportTo(MorphDeck::Larder::MapId, EntryX, EntryY, EntryZ, EntryO);
            }
        }
        else if (action == 2)
        {
            player->SetPhaseMask(PHASEMASK_NORMAL, true);
            player->TeleportTo(0, HubX, HubY, HubZ, HubO);
        }
        return true;
    }
};

// Phase hygiene: the Larder phase must never leak into the open world, and a
// player entering the Larder map by any other road (summon, portal) gets it.
class MorphdeckLarderPlayerScript final : public PlayerScript
{
public:
    MorphdeckLarderPlayerScript() : PlayerScript("MorphdeckLarderPlayerScript", { PLAYERHOOK_ON_MAP_CHANGED }) { }

    void OnPlayerMapChanged(Player* player) override
    {
        if (player->GetMapId() == MorphDeck::Larder::MapId)
        {
            if (!(player->GetPhaseMask() & MorphDeck::Larder::LarderPhase))
                player->SetPhaseMask(MorphDeck::Larder::LarderPhase, true);
        }
        else if (player->GetPhaseMask() & MorphDeck::Larder::LarderPhase)
            player->SetPhaseMask(PHASEMASK_NORMAL, true);
    }
};

class MorphdeckLarderMapScript final : public AllMapScript
{
public:
    MorphdeckLarderMapScript() : AllMapScript("MorphdeckLarderMapScript", { ALLMAPHOOK_ON_DESTROY_INSTANCE }) { }

    void OnDestroyInstance(MapInstanced* /*mapInstanced*/, Map* map) override
    {
        if (map && map->GetId() == MorphDeck::Larder::MapId)
            g_instances.erase(map->GetInstanceId());
    }
};

void AddMorphdeckLarderScripts()
{
    new MorphdeckLarderCreatureScript();
    new MorphdeckLarderUnitScript();
    new MorphdeckLarderKeeper();
    new MorphdeckLarderPlayerScript();
    new MorphdeckLarderMapScript();
}
