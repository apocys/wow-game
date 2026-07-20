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
 * server state and the persisted unlock (HasSpell on the core-persisted
 * character_spell row). Raw display ids are never stored — the DB carries the
 * form token alone and the display is derived at every apply site.
 */

#include "Chat.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "morphdeck_form.h"
#include "morphdeck_mote.h"
#include "morphdeck_state.h"

namespace
{
    // The double-evidenced Northshire starter point (same ground proof as the
    // Purrli demo spawn and the Stormbreak Warden gatekeeper).
    constexpr uint32 StarterMap = 0;
    constexpr float StarterX = -8949.95f;
    constexpr float StarterY = -132.49f;
    constexpr float StarterZ = 83.53f;
    constexpr float StarterO = 0.0f;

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
}

namespace MorphDeck
{
    void ApplyPersistedForm(Player* player)
    {
        if (!player)
            return;

        ApplyDisplay(player, LoadActiveForm(player->GetGUID().GetCounter()));
    }

    bool ToggleForm(Player* player)
    {
        if (!player)
            return false;

        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
        FormModel::Form const current = LoadActiveForm(guid);
        FormModel::ToggleDecision const decision = FormModel::EvaluateToggle(
            current,
            player->HasSpell(SPELL_HUMAN_SHAPE_PLACEHOLDER),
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
        handler.PSendSysMessage("|cff66ccffMote|r: {}",
            decision.target == FormModel::Form::Human
                ? "you gather yourself into Human Shape."
                : "you relax back into slime.");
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
        ChatHandler(player->GetSession()).PSendSysMessage(
            "|cff66ccffMote|r: you awaken as a slip of hungry slime. The Warden waits nearby.");
    }

    // P2.5/P2.6 persistence: relog restores the persisted form.
    void OnPlayerLogin(Player* player) override
    {
        MorphDeck::ApplyPersistedForm(player);
    }

    // P2.5: resurrection restores the intended form (morph state does not
    // survive death; the persisted flag does).
    void OnPlayerResurrect(Player* player, float /*restorePercent*/, bool& /*applySickness*/) override
    {
        MorphDeck::ApplyPersistedForm(player);
    }

    // P2.5: map transfer reapplies the persisted form on the far side.
    void OnPlayerMapChanged(Player* player) override
    {
        MorphDeck::ApplyPersistedForm(player);
    }

    // P2.3/P2.4: completing the Warden's Test grants server-owned Human Shape.
    void OnPlayerCompleteQuest(Player* player, Quest const* quest) override
    {
        if (!quest || quest->GetQuestId() != MorphDeck::QUEST_WARDENS_TEST)
            return;

        if (!player->HasSpell(MorphDeck::SPELL_HUMAN_SHAPE_PLACEHOLDER))
        {
            player->learnSpell(MorphDeck::SPELL_HUMAN_SHAPE_PLACEHOLDER, false);
            ChatHandler(player->GetSession()).PSendSysMessage(
                "|cff66ccffMote|r: Human Shape learned. Use .morphdeck form to shift.");
        }
    }
};

void AddMorphdeckMoteScripts()
{
    new MorphdeckMotePlayerScript();
}
