/* MorphDeck — Act 1 Arc 2 "The Hunger Answers" constants (pure, header-only).
 *
 * Design: docs/morphdeck-wowee/ACT1_QUEST_PLAN.md. Same dependency-free
 * pattern as morphdeck_nursery.h.
 *
 * The one scripted mechanic here is the absorb-only objective of
 * What You Keep (900008): a successful Absorb fires group-wide proxy credit
 * for NpcEssenceProxy (900151) — a template-only entry that is never
 * spawned, so kill credit can never satisfy the objective and death hooks
 * still grant nothing (the P4.5 stance).
 */
#ifndef MORPHDECK_ACT1_H
#define MORPHDECK_ACT1_H

#include "Define.h"

namespace MorphDeck::Act1
{
constexpr uint32 QuestHungerMadeFlesh = 900007;
constexpr uint32 QuestWhatYouKeep     = 900008;
constexpr uint32 QuestGauntsBargain   = 900009;
constexpr uint32 QuestHungermaw       = 900010;
constexpr uint32 QuestStormbreakCall  = 900011;

constexpr uint32 NpcHungerling   = 900150;
constexpr uint32 NpcEssenceProxy = 900151; // template-only, never spawned
constexpr uint32 NpcHungermaw    = 900152;
} // namespace MorphDeck::Act1

#endif // MORPHDECK_ACT1_H
