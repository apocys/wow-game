/* Stormbreak Arena — pure six-slot session/reward ledger.
 *
 * Header-only and dependency-free (only `Define.h` plus the pure progression math)
 * so the exact owner-validation, exact-once claim, generation-invalidation, and
 * reset semantics can be exercised from the unit tests without linking any core
 * game object. There is no `ObjectGuid` and no world API here: an owner is a slot
 * index and a reward event is an opaque token id, both supplied by the caller.
 * These are session-scoped model numbers, not any player's persisted state.
 */
#ifndef STORMBREAK_LEDGER_H
#define STORMBREAK_LEDGER_H

#include "Define.h"
#include "stormbreak_progression.h"

#include <array>
#include <unordered_set>

namespace Stormbreak::Ledger
{
// One player plus five rival bots share a match. Slot 0 is the player; slots 1..5
// are the rivals. An owner outside [0, SlotCount) — or an in-range but unregistered
// slot — is never a valid reward recipient.
constexpr uint32 SlotCount = 6;
constexpr uint32 PlayerSlot = 0;
constexpr uint32 InvalidSlot = SlotCount; // any index >= SlotCount is invalid

// A reward event carries the generation it was minted under and an opaque id unique
// to that event. A token minted before a reset (an older generation) is stale; the
// same id may only ever be claimed once within its generation.
struct Token
{
    uint32 generation = 0;
    uint64 id = 0;
};

struct Reward
{
    uint32 xp = 0;
    uint32 stormglass = 0;
};

// A contestant's session-scoped tally: the progression model plus accumulated
// Stormglass. `occupied` marks the slot as a registered, valid reward owner.
struct Slot
{
    bool occupied = false;
    Progression::Model model{};
    uint32 stormglass = 0;
};

// Why a claim was rejected, or that it was granted. Every non-Granted status leaves
// the whole session untouched.
enum class ClaimStatus
{
    Granted,
    StaleGeneration,
    InvalidOwner,
    DuplicateToken
};

struct Session
{
    uint32 generation = 1;
    std::array<Slot, SlotCount> slots{};
    std::unordered_set<uint64> claimed{}; // event ids already paid out this generation
};

// Register `slot` as a valid reward owner. Out-of-range or already-registered slots
// are left unchanged. Returns true only when the slot was newly occupied.
inline bool Occupy(Session& session, uint32 slot)
{
    if (slot >= SlotCount || session.slots[slot].occupied)
        return false;
    session.slots[slot].occupied = true;
    return true;
}

// Centralised owner validation: a valid owner is an in-range, registered slot.
inline bool IsValidOwner(Session const& session, uint32 slot)
{
    return slot < SlotCount && session.slots[slot].occupied;
}

// Exact-once, owner-validated, generation-scoped reward claim. On Granted the event
// id is recorded and the reward is tallied onto the owner's slot (model XP resolves
// any level-ups; Stormglass saturates). Any rejection — stale generation, invalid
// owner, or an already-claimed id — mutates nothing.
inline ClaimStatus Claim(Session& session, Token token, uint32 owner, Reward reward)
{
    if (token.generation != session.generation)
        return ClaimStatus::StaleGeneration;
    if (!IsValidOwner(session, owner))
        return ClaimStatus::InvalidOwner;
    if (session.claimed.count(token.id) != 0)
        return ClaimStatus::DuplicateToken;

    session.claimed.insert(token.id);
    Slot& slot = session.slots[owner];
    Progression::Advance(slot.model, reward.xp);
    slot.stormglass = Progression::SaturatingAdd(slot.stormglass, reward.stormglass);
    return ClaimStatus::Granted;
}

// Pure reset shared by match teardown and replay: bump the generation (which alone
// invalidates every outstanding token), forget all claimed ids, and return every
// slot to a fresh, unregistered contestant. Callers re-register owners for the next
// match.
inline void Reset(Session& session)
{
    ++session.generation;
    session.claimed.clear();
    session.slots = {};
}
}

#endif // STORMBREAK_LEDGER_H
