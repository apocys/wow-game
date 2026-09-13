/*
 * MorphDeck AzerothCore module — Phase 2 Mote identity runtime (Slime Form / Human Shape).
 *
 * Thin adapter over the pure form rules in morphdeck_form.h:
 *   * P2.2 — first login on the MorphDeck realm: starter spawn + Slime Form.
 *   * P2.3 — server-owned Human Shape learned as a spellbook marker.
 *   * P2.4 — granted by the Warden's Test quest (QUEST_WARDENS_TEST).
 *   * P2.5 — death/resurrect/zoning/relog reapply the persisted FLAG only.
 *   * P2.6 — `.morphdeck form` toggle with readable verdict feedback.
 *
 * The server is authoritative end-to-end: the client's only input is the
 * toggle request itself; every decision (EvaluateToggle) runs on observed
 * server state and the persisted unlock (GetQuestRewardStatus on the
 * core-persisted character_queststatus_rewarded row). Raw display ids are
 * never stored — the DB carries the
 * form token alone and the display is derived at every apply site.
 */

#include "Chat.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "morphdeck_creatures.h"
#include "morphdeck_events.h"
#include "morphdeck_form.h"
#include "morphdeck_mote.h"
#include "morphdeck_state.h"

#include <algorithm>
#include <cctype>
#include <chrono>

namespace
{
    // The double-evidenced Northshire starter point (same ground proof as the
    // Purrli demo spawn and the Stormbreak Warden gatekeeper).
    constexpr uint32 StarterMap = 0;
    constexpr float StarterX = -8949.95f;
    constexpr float StarterY = -132.49f;
    constexpr float StarterZ = 83.53f;
    constexpr float StarterO = 0.0f;

    // Loading-screen grace: the client needs up to ~30s on first launch to
    // stream terrain/models; during that window the player is standing in the
    // world server-side but sees nothing and cannot fight back. Make them
    // untargetable by NPCs until the grace expires or they act (move/attack).
    constexpr std::chrono::seconds LoadGraceDuration{30};

    void BeginLoadGrace(Player* player)
    {
        if (!player)
            return;

        player->SetImmuneToNPC(true);
        player->CombatStop();
        player->GetThreatMgr().RemoveMeFromThreatLists();

        ObjectGuid const guid = player->GetGUID();
        player->m_Events.AddEventAtOffset([guid]
        {
            Player* p = ObjectAccessor::FindPlayer(guid);
            if (p && p->IsInWorld())
                p->SetImmuneToNPC(false);
        }, LoadGraceDuration);
    }

    char const* VerdictText(MorphDeck::FormModel::ToggleVerdict verdict)
    {
        using MorphDeck::FormModel::ToggleVerdict;
        switch (verdict)
        {
            case ToggleVerdict::DeadLocked:
                return "you are dead — your form returns when you do.";
            case ToggleVerdict::CombatLocked:
                return "not while fighting.";
            case ToggleVerdict::MountLocked:
                return "dismount first.";
            case ToggleVerdict::NotUnlocked:
                return "you have not earned Human Shape yet. Seek the Warden's Test.";
            default:
                return "";
        }
    }

    void ApplyDisplay(Player* player, MorphDeck::FormModel::Form form)
    {
        MorphDeck::FormModel::DisplayAction const action = MorphDeck::FormModel::ReapplyDecision(form);
        if (action.morph)
            player->SetDisplayId(MorphDeck::FormModel::SlimeDisplayId, MorphDeck::FormModel::SlimeDisplayScale);
        else if (action.demorph)
            player->DeMorph();
    }

    // Card-token aware apply: an owned "Card:<id>" token morphs into the
    // roster creature's display; anything unowned/unknown collapses to the
    // parsed legacy form (Slime for garbage — FormModel::ParseForm's stance).
    void ApplyPersistedToken(Player* player, std::string const& token)
    {
        if (uint32 const cardId = MorphDeck::FormModel::ParseCreatureFormToken(token))
        {
            MorphDeck::Creatures::CreatureDef const* def = MorphDeck::Creatures::FindByCardId(cardId);
            if (def && MorphDeck::HasCard(player->GetGUID().GetCounter(), cardId))
            {
                player->SetDisplayId(def->displayId, def->scale);
                return;
            }
        }
        ApplyDisplay(player, MorphDeck::FormModel::ParseForm(token));
    }

    bool FormLocksBlock(Player* player, ChatHandler& handler)
    {
        using MorphDeck::FormModel::ToggleVerdict;
        ToggleVerdict verdict = ToggleVerdict::Allowed;
        if (!player->IsAlive())
            verdict = ToggleVerdict::DeadLocked;
        else if (player->IsInCombat())
            verdict = ToggleVerdict::CombatLocked;
        else if (player->IsMounted())
            verdict = ToggleVerdict::MountLocked;

        if (verdict == ToggleVerdict::Allowed)
            return false;
        handler.PSendSysMessage("|cff66ccffMote|r: {}", VerdictText(verdict));
        return true;
    }

    std::string Lowered(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }
}

namespace MorphDeck
{
    void ApplyPersistedForm(Player* player)
    {
        if (!player)
            return;

        // MorphDeck realm is factionless: every Mote walks the world under the
        // human faction template (1) so starter-hub guards never attack fresh
        // Horde characters (an undead at Northshire died on first login
        // otherwise). Reapplied here because this runs on first login, login,
        // resurrect and map change — the same coverage as the form itself.
        player->SetFaction(1);

        ApplyPersistedToken(player, LoadActiveFormToken(player->GetGUID().GetCounter()));
    }

    bool ToggleForm(Player* player)
    {
        if (!player)
            return false;

        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
        FormModel::Form const current = LoadActiveForm(guid);
        FormModel::ToggleDecision const decision = FormModel::EvaluateToggle(
            current,
            player->GetQuestRewardStatus(QUEST_WARDENS_TEST),
            player->IsAlive(),
            player->IsInCombat(),
            player->IsMounted());

        ChatHandler handler(player->GetSession());
        if (!decision.Allowed())
        {
            handler.PSendSysMessage("|cff66ccffMote|r: {}", VerdictText(decision.verdict));
            return false;
        }

        SaveActiveForm(guid, decision.target);
        ApplyDisplay(player, decision.target);
        Events::FormShift(player,
            decision.target == FormModel::Form::Human ? "Human" : "Mote");
        handler.PSendSysMessage("|cff66ccffMote|r: {}",
            decision.target == FormModel::Form::Human
                ? "you gather yourself into Human Shape."
                : "you relax back into slime.");
        return true;
    }

    bool ShiftForm(Player* player, std::string const& what)
    {
        if (!player)
            return false;

        ChatHandler handler(player->GetSession());
        if (FormLocksBlock(player, handler))
            return false;

        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
        std::string const wanted = Lowered(what);

        // Base identities first: slime always allowed, human via its unlock.
        if (wanted == "slime" || wanted == "mote")
        {
            SaveActiveForm(guid, FormModel::Form::Slime);
            ApplyDisplay(player, FormModel::Form::Slime);
            Events::FormShift(player, "Mote");
            handler.PSendSysMessage("|cff66ccffMote|r: you relax back into slime.");
            return true;
        }
        if (wanted == "human")
        {
            if (!player->GetQuestRewardStatus(QUEST_WARDENS_TEST))
            {
                handler.PSendSysMessage("|cff66ccffMote|r: you have not earned Human Shape yet. Seek the Warden's Test.");
                return false;
            }
            SaveActiveForm(guid, FormModel::Form::Human);
            ApplyDisplay(player, FormModel::Form::Human);
            Events::FormShift(player, "Human");
            handler.PSendSysMessage("|cff66ccffMote|r: you gather yourself into Human Shape.");
            return true;
        }

        // Creature form: match an absorbed card by name (case-insensitive).
        Creatures::CreatureDef const* match = nullptr;
        for (Creatures::CreatureDef const& def : Creatures::Roster)
            if (Lowered(def.name) == wanted)
            {
                match = &def;
                break;
            }

        if (!match)
        {
            handler.PSendSysMessage("|cff66ccffMote|r: no creature called '{}' in any deck. Try .morphdeck deck.", what);
            return false;
        }
        if (!HasCard(guid, match->cardId))
        {
            handler.PSendSysMessage("|cff66ccffMote|r: you have not preserved {} yet — only kept shapes can be worn.", match->name);
            return false;
        }

        SaveActiveFormToken(guid, std::string(FormModel::CreatureFormPrefix) + std::to_string(match->cardId));
        player->SetDisplayId(match->displayId, match->scale);
        Events::FormShift(player, std::string(FormModel::CreatureFormPrefix) + std::to_string(match->cardId));
        handler.PSendSysMessage("|cff66ccffMote|r: you pour yourself into {}'s shape. ({})", match->name, match->family);
        return true;
    }
}

class MorphdeckMotePlayerScript : public PlayerScript
{
public:
    MorphdeckMotePlayerScript() : PlayerScript("MorphdeckMotePlayerScript", {
        PLAYERHOOK_ON_FIRST_LOGIN,
        PLAYERHOOK_ON_LOGIN,
        PLAYERHOOK_ON_PLAYER_RESURRECT,
        PLAYERHOOK_ON_MAP_CHANGED,
        PLAYERHOOK_ON_PLAYER_COMPLETE_QUEST
    }) { }

    // P2.2: every fresh character on the MorphDeck realm is Mote — starter
    // spawn plus Slime Form, no character-creation UI change.
    void OnPlayerFirstLogin(Player* player) override
    {
        MorphDeck::EnsurePlayerState(player);
        MorphDeck::SaveActiveForm(player->GetGUID().GetCounter(), MorphDeck::FormModel::Form::Slime);
        player->TeleportTo(StarterMap, StarterX, StarterY, StarterZ, StarterO);
        MorphDeck::ApplyPersistedForm(player);
        BeginLoadGrace(player);
        ChatHandler(player->GetSession()).PSendSysMessage(
            "|cff66ccffMote|r: you awaken as a slip of hungry slime. The Warden waits nearby.");
    }

    // P2.5/P2.6 persistence: relog restores the persisted form.
    void OnPlayerLogin(Player* player) override
    {
        MorphDeck::ApplyPersistedForm(player);
        BeginLoadGrace(player);

        // Client Mote panel learns "Shape unlocked" and the current form from
        // these lines (it has no other channel); restate them on every login so
        // a relog never shows "Shape locked" to a player who earned it.
        if (player->GetQuestRewardStatus(MorphDeck::QUEST_WARDENS_TEST))
        {
            bool const human = MorphDeck::LoadActiveForm(player->GetGUID().GetCounter()) == MorphDeck::FormModel::Form::Human;
            ChatHandler(player->GetSession()).PSendSysMessage(
                "|cff66ccffMote|r: Human Shape learned. You are {}.", human ? "in Human Shape" : "Mote");
        }
    }

    // P2.5: resurrection restores the intended form (morph state does not
    // survive death; the persisted flag does).
    void OnPlayerResurrect(Player* player, float /*restorePercent*/, bool& /*applySickness*/) override
    {
        MorphDeck::ApplyPersistedForm(player);
    }

    // P2.5: map transfer reapplies the persisted form on the far side.
    // Also covers Stormbreak arena entry: the same loading-screen grace keeps
    // rivals off the player while the client streams the arena.
    void OnPlayerMapChanged(Player* player) override
    {
        MorphDeck::ApplyPersistedForm(player);
        BeginLoadGrace(player);
    }

    // P2.3/P2.4: completing the Warden's Test unlocks server-owned Human Shape.
    // The unlock itself is the rewarded-quest row (core-persisted); this hook
    // only announces it. No spellbook marker: see morphdeck_state.h for why
    // spell 28880 was abandoned.
    void OnPlayerCompleteQuest(Player* player, Quest const* quest) override
    {
        if (!quest || quest->GetQuestId() != MorphDeck::QUEST_WARDENS_TEST)
            return;

        ChatHandler(player->GetSession()).PSendSysMessage(
            "|cff66ccffMote|r: Human Shape learned. Use .morphdeck form to shift.");
    }
};

void AddMorphdeckMoteScripts()
{
    new MorphdeckMotePlayerScript();
}
