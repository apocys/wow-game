/* MorphDeck — pure Sky Nursery opening chain model (Phase 3 staged, P3.1–P3.5).
 *
 * Header-only and dependency-free (only `Define.h`, same pattern as
 * `morphdeck_form.h`) so the quest-chain contract — ordering, prerequisite
 * links and NPC/credit mapping — is unit-testable without linking core.
 *
 * P3.1 staged adaptation of Act 1 (MORPHDECK_MMO_PROGRESS.md §2 first-hour
 * table, beats 0–60 min), reusing the Phase 2 Warden's Test (900001) as the
 * chain's opening link and temporary server-owned absorption/forge objectives
 * until Phases 4–5 replace them:
 *
 *   900001  The Warden's Test   awakening + first taste + Human Shape (Phase 2)
 *   900002  The Fading Nest     inspect the fading nest — the Hunger's mark
 *   900003  Herald of Hunger    meet Sable the Gaunt — erasure vs preservation
 *   900004  The First Forge     staged forge beat — server-owned Wind Curl grant
 *   900005  The Sky-Nest Alpha  face the alpha of the Wind Curl cats
 *   900006  The First Fall      island loses color / falls — Act 2 hook
 *
 * Credit model (P3.4, chosen for the no-double-credit acceptance):
 *   * 900002 is the ONLY scripted objective: one gossip action on the nest
 *     grants per-player KilledMonsterCredit — core caps it at the required
 *     count, so repeats can never over-credit, and party members each speak
 *     for their own independent credit.
 *   * 900003/900004/900006 are native delivery quests (ender IS the meeting)
 *     — zero custom credit code, so nothing to double-grant.
 *   * 900005 is a native kill objective — core group kill credit applies.
 *
 * The DB enforces the same ordering through quest_template_addon.PrevQuestID;
 * this model is the single in-code statement of that contract, and the test
 * pins both against each other so neither can drift silently.
 */
#ifndef MORPHDECK_NURSERY_H
#define MORPHDECK_NURSERY_H

#include "Define.h"

#include <array>

namespace MorphDeck::Nursery
{
// Chain quest ids (module range, after the Phase 2 Warden's Test 900001).
constexpr uint32 QuestWardensTest = 900001;
constexpr uint32 QuestFadingNests = 900002;
constexpr uint32 QuestHeraldOfHunger = 900003;
constexpr uint32 QuestFirstForge = 900004;
constexpr uint32 QuestSkyNestAlpha = 900005;
constexpr uint32 QuestFirstFall = 900006;

// Chain NPC entries (module range; 900000–900003, 900100–900110 and 900111
// are pinned elsewhere — StormbreakGateTest guards this range too).
constexpr uint32 NpcWarden = 900111;      // Phase 1/2 gatekeeper + questgiver
constexpr uint32 NpcFadingNest = 900112;  // gossip-credit objective
constexpr uint32 NpcSableGaunt = 900113;  // gossip-credit objective + questgiver
constexpr uint32 NpcForgeWarden = 900114; // gossip-credit objective + questgiver
constexpr uint32 NpcSkyNestAlpha = 900115; // kill-credit objective (native group credit)

// The ordered chain. Index order IS the required play order; PrevInChain
// derives the DB PrevQuestID value for every link after the first.
constexpr std::array<uint32, 6> ChainQuests
{
    QuestWardensTest,
    QuestFadingNests,
    QuestHeraldOfHunger,
    QuestFirstForge,
    QuestSkyNestAlpha,
    QuestFirstFall,
};

constexpr bool IsChainQuest(uint32 questId)
{
    for (uint32 quest : ChainQuests)
        if (quest == questId)
            return true;
    return false;
}

// Required predecessor of a chain quest; 0 for the chain opener and for
// anything outside the chain (matching quest_template_addon semantics).
constexpr uint32 PrevInChain(uint32 questId)
{
    for (std::size_t i = 1; i < ChainQuests.size(); ++i)
        if (ChainQuests[i] == questId)
            return ChainQuests[i - 1];
    return 0;
}

// Gossip-credit NPC (P3.4): 900002's nest is the single scripted objective —
// one gossip action grants per-player KilledMonsterCredit(NpcFadingNest).
// Core caps credit at the objective count, so repeated talks cannot
// over-credit; each party member speaks for their own independent credit.
// Every other chain beat is a native delivery or kill objective.
constexpr bool IsGossipCreditNpc(uint32 entry)
{
    return entry == NpcFadingNest;
}
} // namespace MorphDeck::Nursery

#endif // MORPHDECK_NURSERY_H
