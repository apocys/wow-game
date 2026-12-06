/*
 * MorphDeck AzerothCore module — Warden Bramblewick gossip: deck page and Wind Curl re-issue.
 *
 * The quest (First Thorn) is plain DB content; this script only adds gossip options on top of it.
 * If this script is not compiled in, the core falls back to DB gossip and the quest still works.
 */

#include "Creature.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "morphdeck_chat.h"
#include "morphdeck_config.h"
#include "morphdeck_defs.h"
#include "morphdeck_mgr.h"

namespace
{
    enum WardenAction : uint32
    {
        ACTION_DECK    = 1,
        ACTION_REISSUE = 2,
        ACTION_BACK    = 3,
        ACTION_NOOP    = 4,
    };
}

class npc_morphdeck_warden : public CreatureScript
{
public:
    npc_morphdeck_warden() : CreatureScript("npc_morphdeck_warden") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        using namespace MorphDeck;

        ClearGossipMenuFor(player);

        if (creature->IsQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (GetConfig().IsEnabled())
        {
            WorldSession const* session = player->GetSession();
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, Format(session, TEXT_GOSSIP_DECK), GOSSIP_SENDER_MAIN,
                ACTION_DECK);

            RequireLoad(player);
            PlayerData const* data = GetData(player);
            if (data->loaded && OwnsCard(*data, CARD_PURRLI) && !player->HasItemCount(ITEM_WIND_CURL, 1, true))
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, Format(session, TEXT_GOSSIP_REISSUE), GOSSIP_SENDER_MAIN,
                    ACTION_REISSUE);
        }

        SendGossipMenuFor(player, NPC_TEXT_WARDEN_GREETING, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        using namespace MorphDeck;

        ClearGossipMenuFor(player);

        if (!GetConfig().IsEnabled())
        {
            CloseGossipMenuFor(player);
            return true;
        }

        switch (action)
        {
            case ACTION_REISSUE:
                if (GetData(player)->loaded)
                    EnsureWindCurlItem(player, true);
                else
                    Send(player, TEXT_NOT_LOADED);
                CloseGossipMenuFor(player);
                return true;
            case ACTION_BACK:
                return OnGossipHello(player, creature);
            case ACTION_DECK:
            case ACTION_NOOP:
            default:
                return SendDeckPage(player, creature);
        }
    }

private:
    static bool SendDeckPage(Player* player, Creature* creature)
    {
        using namespace MorphDeck;

        if (!GetData(player)->loaded)
        {
            Send(player, TEXT_NOT_LOADED);
            CloseGossipMenuFor(player);
            return true;
        }

        // Header + 12 cards + back = 14 rows, within GOSSIP_MAX_MENU_ITEMS (32).
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, FormatDeckHeader(player), GOSSIP_SENDER_MAIN, ACTION_NOOP);
        for (DeckLine const& line : FormatDeckLines(player))
            AddGossipItemFor(player, line.owned ? GOSSIP_ICON_BATTLE : GOSSIP_ICON_DOT, line.text, GOSSIP_SENDER_MAIN,
                ACTION_NOOP);

        AddGossipItemFor(player, GOSSIP_ICON_CHAT, Format(player->GetSession(), TEXT_GOSSIP_BACK), GOSSIP_SENDER_MAIN,
            ACTION_BACK);
        SendGossipMenuFor(player, NPC_TEXT_WARDEN_DECK, creature->GetGUID());
        return true;
    }
};

void AddMorphdeckWardenScripts()
{
    new npc_morphdeck_warden();
}
