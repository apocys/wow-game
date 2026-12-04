/* MorphDeck — pure collection-milestone contract (P8.7).
 *
 * Header-only and dependency-free (only `Define.h`, same pattern as
 * morphdeck_creatures.h) so the milestone table — card thresholds, granted
 * titles and the marker/unlock quest pairs — is a unit-testable frozen
 * contract without linking core.
 *
 * Model: each milestone owns a MARKER quest (template-only, no queststarter —
 * players can never see or accept it). When a player's card count crosses the
 * threshold, the runtime flags the marker as rewarded (SetRewardedQuest).
 * The visible unlock quests gate on the marker via native PrevQuestID, so
 * quest availability, persistence and ordering stay core-owned — the same
 * stance as the Phase 3 chain.
 *
 * Titles reuse CharTitles.dbc entries already shipped in every 3.3.5 client
 * (reuse-first: no client patch). Ids evidenced against the live DBC:
 *   81  "%s the Seeker"    — 12 cards (the first full nursery ring)
 *   172 "%s the Patient"   — 50 cards
 *   125 "Loremaster %s"    — 100 cards
 *   141 "%s the Immortal"  — 138 cards (the full deck; nothing was lost)
 */
#ifndef MORPHDECK_MILESTONES_H
#define MORPHDECK_MILESTONES_H

#include "Define.h"

#include <array>

namespace MorphDeck::Milestones
{
struct Def
{
    uint32 cards;          // card-count threshold (inclusive)
    uint32 titleId;        // CharTitles.dbc id, granted at threshold
    char const* titleName; // readable feedback only
    uint32 markerQuestId;  // template-only, flagged rewarded by the runtime
    uint32 unlockQuestId;  // visible quest gated on the marker (PrevQuestID)
    char const* questGiver;// readable feedback: who has new words
};

// Ascending by threshold; the last row is the full deck.
constexpr std::array<Def, 4> Table
{{
    {  12,  81, "the Seeker",   900020, 900021, "Sable the Gaunt" },
    {  50, 172, "the Patient",  900022, 900023, "the Forge Warden" },
    { 100, 125, "Loremaster",   900024, 900025, "Sable the Gaunt" },
    { 138, 141, "the Immortal", 900026, 900027, "the Stormbreak Warden" },
}};

constexpr bool Reached(Def const& def, uint32 cardCount)
{
    return cardCount >= def.cards;
}
} // namespace MorphDeck::Milestones

// Runtime seam (morphdeck_milestones.cpp): evaluates the table against the
// player's current card count; grants titles and marker-rewards exactly once
// (IsQuestRewarded is the idempotency guard). Called on card gain and login.
class Player;

namespace MorphDeck::Milestones
{
    void Evaluate(Player* player);
}

#endif // MORPHDECK_MILESTONES_H
