/* Stormbreak Arena — pure roster model for the P1.4 shared match (D3/D5/D7).
 *
 * Header-only and dependency-free beyond the pure resolution model, so the
 * shared-match shape — exactly one or two humans plus AI to a fixed field of
 * six, deterministic slot assignment, human-aware outcome resolution, and the
 * match/generation guard for deferred actions — is unit-testable without
 * linking any core game object. Slots mirror the ledger: humans take the low
 * slots in admission order, bots fill the rest. These are session-scoped model
 * numbers, not any player's persisted state.
 */
#ifndef STORMBREAK_ROSTER_H
#define STORMBREAK_ROSTER_H

#include "stormbreak_resolution.h"

namespace Stormbreak::Roster
{
// The field is always the ledger's fixed six slots, however many are human.
constexpr uint32 ContestantCount = Ledger::SlotCount;
constexpr uint32 MinHumans = 1;
constexpr uint32 MaxHumans = 2;

// The shared match admits exactly one or two humans in v1.
constexpr bool ValidHumanCount(uint32 humans)
{
    return humans >= MinHumans && humans <= MaxHumans;
}

// AI fill every slot the humans do not; an invalid human count fields no AI.
constexpr uint32 AiCount(uint32 humans)
{
    return ValidHumanCount(humans) ? ContestantCount - humans : 0;
}

// Humans take slots [0, humans) in admission order — solo keeps the accepted
// C1..C25 layout where the human is the ledger's player slot 0.
constexpr uint32 HumanSlot(uint32 humans, uint32 index)
{
    return ValidHumanCount(humans) && index < humans ? index : Ledger::InvalidSlot;
}

// Bots fill slots [humans, ContestantCount) in bot-index order.
constexpr uint32 BotSlot(uint32 humans, uint32 botIndex)
{
    return ValidHumanCount(humans) && botIndex < AiCount(humans) ? humans + botIndex : Ledger::InvalidSlot;
}

// Is `slot` one of the human slots under this roster shape?
constexpr bool IsHumanSlot(uint32 humans, uint32 slot)
{
    return ValidHumanCount(humans) && slot < humans;
}

enum class Outcome : uint8
{
    Ongoing,
    HumanVictor,
    AllHumansDown,
};

struct Verdict
{
    Outcome outcome = Outcome::Ongoing;
    uint32 victorSlot = Ledger::InvalidSlot;
};

// D7: the victor is a human sole survivor of the WHOLE field; while any human
// lives the match is ongoing; with every human down it ends even if AI stand.
inline Verdict Resolve(Resolution::Match const& match, uint32 humanCount)
{
    uint32 const humans = humanCount < ContestantCount ? humanCount : ContestantCount;
    for (uint32 slot = 0; slot < humans; ++slot)
        if (Resolution::SoleSurvivor(match, slot))
            return { Outcome::HumanVictor, slot };
    for (uint32 slot = 0; slot < humans; ++slot)
        if (Resolution::IsAlive(match, slot))
            return { Outcome::Ongoing, Ledger::InvalidSlot };
    return { Outcome::AllHumansDown, Ledger::InvalidSlot };
}

// A deferred action captured under (matchId, generation) may fire only while
// that exact match generation is still live — stale captures are dropped, never
// applied to the successor match.
constexpr bool GuardHolds(uint32 liveId, uint32 liveGeneration, uint32 capturedId, uint32 capturedGeneration)
{
    return liveId == capturedId && liveGeneration == capturedGeneration;
}

// Per-match reward seed: match id in the high word, generation folded into the
// low word. The shift happens in 64-bit space so the id is never truncated.
constexpr uint64 RewardSeed(uint32 matchId, uint32 generation)
{
    return (uint64{matchId} << 32) ^ uint64{generation};
}
}

#endif // STORMBREAK_ROSTER_H
