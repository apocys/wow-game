/*
 * MorphDeck AzerothCore module — Phase 3 Sky Nursery opening chain runtime (staged).
 *
 * Thin adapter over the pure chain model in morphdeck_nursery.h:
 *   * P3.1/P3.2 — the chain itself, its NPCs and dialogue live in world SQL
 *     (2026_07_21_01_morphdeck_sky_nursery_chain.sql); ordering is native
 *     PrevQuestID, so prerequisites and relog persistence are core-owned.
 *   * P3.4 — the Fading Nest (900112) is the single scripted objective: one
 *     gossip action grants per-player KilledMonsterCredit. Core caps credit
 *     at the objective count, so repeated inspects can never over-credit and
 *     party members each inspect for their own independent credit.
 *   * P3.1 staged forge beat — completing The First Forge (900004) grants the
 *     accepted Wind Curl placeholder server-side (temporary server-owned
 *     forge objective until Phase 5 replaces it with real crafting).
 *   * P3.5 — completing The First Fall (900006) delivers the island-falls
 *     beat and the Act 2 hook as readable feedback.
 *
 * No quest state is stored module-side: chain progress is the core quest log,
 * so logout/login persistence and no-skip ordering are native guarantees.
 */

#include "Chat.h"
#include "Creature.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "morphdeck_nursery.h"
#include "morphdeck_state.h"

namespace
{
    constexpr uint32 GossipActionInspect = 1;
    constexpr char const* InspectLabel = "Inspect the fading nest.";
}

// P3.4: the one scripted objective in the staged chain (see header).
class MorphdeckFadingNest final : public CreatureScript
{
public:
    MorphdeckFadingNest() : CreatureScript("morphdeck_fading_nest") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, InspectLabel,
            GOSSIP_SENDER_MAIN, GossipActionInspect);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (sender != GOSSIP_SENDER_MAIN || action != GossipActionInspect)
            return true;

        // Per-player objective credit; core caps it at the required count, so
        // this is idempotent for the quest and harmless without it.
        player->KilledMonsterCredit(MorphDeck::Nursery::NpcFadingNest, creature->GetGUID());
        ChatHandler(player->GetSession()).PSendSysMessage(
            "|cff66ccffMote|r: the nest is not rotting — it is being unwritten. "
            "Where color should be, there is simply less.");
        return true;
    }
};

// Staged forge beat (P3.1) and Act 1 payoff (P3.5).
class MorphdeckNurseryPlayerScript final : public PlayerScript
{
public:
    MorphdeckNurseryPlayerScript() : PlayerScript("MorphdeckNurseryPlayerScript", {
        PLAYERHOOK_ON_PLAYER_COMPLETE_QUEST
    }) { }

    void OnPlayerCompleteQuest(Player* player, Quest const* quest) override
    {
        if (!quest)
            return;

        switch (quest->GetQuestId())
        {
            // Temporary server-owned forge objective: the forge "folds" the
            // absorbed Wind Curl essence into the accepted placeholder spell.
            // Idempotent — Purrli bonding may already have granted it.
            case MorphDeck::Nursery::QuestFirstForge:
                if (!player->HasSpell(MorphDeck::SPELL_WIND_CURL_PLACEHOLDER))
                    player->learnSpell(MorphDeck::SPELL_WIND_CURL_PLACEHOLDER, false);
                ChatHandler(player->GetSession()).PSendSysMessage(
                    "|cff66ccffMote|r: the forge folds your essence — Wind Curl "
                    "answers you now. What you preserve, you can become.");
                break;

            // Act 1 payoff + Act 2 hook. The visible island-fall staging is
            // Phase 7 polish; the narrative beat lands here.
            case MorphDeck::Nursery::QuestFirstFall:
                ChatHandler(player->GetSession()).PSendSysMessage(
                    "|cff66ccffMote|r: far above, an island's color goes out — "
                    "and then the island follows it down. The Hunger finishes "
                    "what it marks. The Warden speaks of a storm to break...");
                break;

            default:
                break;
        }
    }
};

void AddMorphdeckNurseryScripts()
{
    new MorphdeckFadingNest();
    new MorphdeckNurseryPlayerScript();
}
