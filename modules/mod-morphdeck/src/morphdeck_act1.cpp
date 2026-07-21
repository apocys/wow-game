/*
 * MorphDeck AzerothCore module — Act 1 Arc 2 "The Hunger Answers" runtime.
 *
 * Thin adapter over morphdeck_act1.h:
 *   * Quests, NPCs and dialogue live in world SQL
 *     (2026_07_23_00_morphdeck_act1_hunger_answers.sql); ordering is native
 *     PrevQuestID, kill credit for 900007/900010 is native and group-aware.
 *   * The absorb-only credit for What You Keep (900008) is fired from
 *     TryAbsorb (morphdeck_creatures.cpp) via the proxy entry 900151 —
 *     see MorphDeck::Act1 header for the rationale.
 *   * Completing Stormbreak's Call (900011) lands the Act 1 finale beat as
 *     readable feedback (same pattern as the Phase 3 First Fall beat).
 */

#include "Chat.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "morphdeck_act1.h"

class MorphdeckAct1PlayerScript final : public PlayerScript
{
public:
    MorphdeckAct1PlayerScript() : PlayerScript("MorphdeckAct1PlayerScript", {
        PLAYERHOOK_ON_PLAYER_COMPLETE_QUEST
    }) { }

    void OnPlayerCompleteQuest(Player* player, Quest const* quest) override
    {
        if (!quest || quest->GetQuestId() != MorphDeck::Act1::QuestStormbreakCall)
            return;

        ChatHandler(player->GetSession()).PSendSysMessage(
            "|cff66ccffMote|r: the remnant's whisper fades — one will, ten "
            "thousand mouths, and an hour named Stormbreak. Act 1 is done; "
            "the sky holds its breath.");
    }
};

void AddMorphdeckAct1Scripts()
{
    new MorphdeckAct1PlayerScript();
}
