/*
 * MorphDeck AzerothCore module — collection milestones runtime (P8.7).
 *
 * Thin adapter over the pure table in morphdeck_milestones.h:
 *   * Called on login (retroactive catch-up) and after every first-time card
 *     grant (TryAbsorb / Purrli bonding).
 *   * Crossing a threshold grants the milestone title (CharTitles.dbc reuse,
 *     no client patch) and flags the marker quest rewarded — the visible
 *     unlock quests (2026_07_26_05_morphdeck_collection_milestones.sql) gate
 *     on the marker via native PrevQuestID, so the NPCs "gain" new quests
 *     the moment the milestone lands.
 *   * Exactly-once: IsQuestRewarded on the marker is the idempotency guard;
 *     SetRewardedQuest persists through the core character save path.
 */

#include "Chat.h"
#include "DBCStores.h"
#include "Player.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "morphdeck_creatures.h"
#include "morphdeck_milestones.h"
#include "morphdeck_state.h"

namespace MorphDeck::Milestones
{
    void Evaluate(Player* player)
    {
        if (!player)
            return;

        uint32 const cards =
            LoadSummary(player->GetGUID().GetCounter()).cardCount;

        bool unlocked = false;
        for (Def const& def : Table)
        {
            if (!Reached(def, cards) || player->IsQuestRewarded(def.markerQuestId))
                continue;

            player->SetRewardedQuest(def.markerQuestId);
            if (CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(def.titleId))
                player->SetTitle(title);

            ChatHandler(player->GetSession()).PSendSysMessage(
                "|cffffd100{} shapes preserved. The sky names you \"{}\" — "
                "wear it with pride.|r", def.cards, def.titleName);
            ChatHandler(player->GetSession()).PSendSysMessage(
                "|cff66ccffMote|r: {} has new words for you.", def.questGiver);
            unlocked = true;
        }

        // Refresh questgiver markers so the unlock quest's "!" appears
        // without requiring a relog or zone change (the multiple-query
        // handler just re-sends statuses for everything in visibility).
        if (unlocked)
        {
            WorldPacket empty;
            player->GetSession()->HandleQuestgiverStatusMultipleQuery(empty);
        }
    }
}
