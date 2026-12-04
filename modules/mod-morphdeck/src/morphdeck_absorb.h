/* MorphDeck — pure Phase 4 Weaken → Absorb rules (P4.4/P4.5).
 *
 * Header-only and dependency-free (only `Define.h`, same pattern as
 * `morphdeck_form.h`) so the absorb contract — weakened threshold, expiry
 * window, tap eligibility, exactly-once grants and every documented failure
 * verdict — is unit-testable without linking core.
 *
 * The server is authoritative end-to-end (same stance as the Phase 2 form
 * toggle): the client's only input is the Absorb request itself; every
 * decision runs on observed server state.
 *
 * Weakened (P4.4): a roster creature whose health is driven to
 * (0, WeakenedHealthPct] by player damage is marked Weakened for
 * WeakenedWindowMs (refreshed by further qualifying damage). Death, evade
 * and combat exit clear the mark — a corpse cannot be absorbed, and a
 * recovered creature has "gathered its resolve" again.
 *
 * Grant + idempotency model (P4.5), layered so no single failure can
 * double-grant:
 *   1. Absorb success DESPAWNS the target — duplicate/replayed absorb
 *      requests against the same spawn fail structurally (no target).
 *   2. The card table PK (guid, card_id) makes the card exactly-once per
 *      character; a second successful absorb of the same species is
 *      fragment-only by design.
 *   3. Fragments saturate at FragmentCapPerSpecies (anti-farm); saturated
 *      absorbs fail with readable feedback instead of silently granting.
 *   4. Death hooks never grant anything — normal damage alone cannot
 *      produce a card (the "erased, not preserved" failure UX).
 *
 * Party rule (P4 acceptance, deterministic + documented): quest/kill credit
 * from a successful absorb is GROUP-wide (native RewardPlayerAndGroupAtEvent);
 * the card/fragment grant belongs to the ONE player who performs the Absorb.
 * Eligibility is core tap ownership: the tapping player or any member of the
 * tapping party may absorb; outsiders get TargetNotYours.
 */
#ifndef MORPHDECK_ABSORB_H
#define MORPHDECK_ABSORB_H

#include "Define.h"

namespace MorphDeck::Absorb
{
// A roster creature at or below this health percent (and above zero) can be
// marked Weakened by player damage.
constexpr uint32 WeakenedHealthPct = 20;

// How long a Weakened mark stays valid without refreshing damage.
constexpr uint32 WeakenedWindowMs = 30000;

// Anti-farm saturation: fragments per species cap (P4.5).
constexpr uint32 FragmentCapPerSpecies = 50;

// Would this damage event mark the victim Weakened? (projectedHealthPct is
// the victim's health percent AFTER the damage lands; 0 means it dies.)
constexpr bool MarksWeakened(bool isRosterEntry, bool attackerIsPlayer, uint32 projectedHealthPct)
{
    return isRosterEntry
        && attackerIsPlayer
        && projectedHealthPct > 0
        && projectedHealthPct <= WeakenedHealthPct;
}

// Is a mark placed at markMs still fresh at nowMs?
constexpr bool MarkFresh(uint32 markMs, uint32 nowMs)
{
    return nowMs - markMs <= WeakenedWindowMs; // unsigned wrap-safe
}

enum class Verdict : uint8
{
    GrantCard,          // first absorb of this species: card + fragment
    GrantFragmentOnly,  // species already preserved: fragment only
    NoTarget,           // nothing selected / already despawned (replay path)
    NotRosterCreature,  // target is not a MorphDeck creature
    TargetDead,         // death-before-absorb: erased, not preserved
    TargetNotYours,     // tapped by someone else's party (invalid owner)
    NotWeakened,        // never weakened, or the mark expired / cleared
    CasterDead,         // the absorber cannot act
    FragmentsSaturated, // anti-farm cap reached for this species
    FamilyFaded,        // GM-4.3 scarcity: the family's nest is dead —
                        // essence stops flowing worldwide until restored
};

constexpr bool Grants(Verdict verdict)
{
    return verdict == Verdict::GrantCard || verdict == Verdict::GrantFragmentOnly;
}

struct Request
{
    bool hasTarget = false;
    bool isRosterEntry = false;
    bool targetAlive = false;
    bool tapEligible = false;   // untapped, or tapped by absorber's party
    bool weakenedFresh = false; // marked AND within WeakenedWindowMs
    bool casterAlive = false;
    bool ownsCard = false;
    bool fragmentsSaturated = false;
    bool familyFaded = false;   // GM-4.3: species' nest state == 'dead'
};

// The single decision point. Order matters and is part of the contract:
// target existence/identity first, then death states, then ownership, then
// the weakened gate, then scarcity (GM-4.3), then saturation.
constexpr Verdict Evaluate(Request const& request)
{
    if (!request.hasTarget)
        return Verdict::NoTarget;
    if (!request.isRosterEntry)
        return Verdict::NotRosterCreature;
    if (!request.casterAlive)
        return Verdict::CasterDead;
    if (!request.targetAlive)
        return Verdict::TargetDead;
    if (!request.tapEligible)
        return Verdict::TargetNotYours;
    if (!request.weakenedFresh)
        return Verdict::NotWeakened;
    if (request.familyFaded)
        return Verdict::FamilyFaded;
    if (request.ownsCard && request.fragmentsSaturated)
        return Verdict::FragmentsSaturated;
    return request.ownsCard ? Verdict::GrantFragmentOnly : Verdict::GrantCard;
}
} // namespace MorphDeck::Absorb

#endif // MORPHDECK_ABSORB_H
