/* Stormbreak Arena — pure PvE kill-owner attribution.
 *
 * Header-only and dependency-free beyond the pure ledger (which pulls only `Define.h`
 * and the progression math) so the exact owner-resolution can be exercised from the
 * unit tests with plain integer identities — no `ObjectGuid` and no world API. At
 * runtime the identity type is `ObjectGuid`; in tests it is `int`. These are
 * session-scoped model numbers, not any player's persisted state.
 */
#ifndef STORMBREAK_ATTRIBUTION_H
#define STORMBREAK_ATTRIBUTION_H

#include "stormbreak_ledger.h"

#include <array>
#include <cstddef>

namespace Stormbreak::Attribution
{
// A killer with no owning contestant earns nothing. It is exactly Ledger::InvalidSlot,
// so feeding it to Ledger::Claim is rejected as an invalid owner and pays out nothing.
constexpr uint32 UnownedSlot = Ledger::InvalidSlot;

// Resolve a killer identity to its owner slot: the player owns Ledger::PlayerSlot (0);
// rival bot `i` owns slot `i + 1`. A killer matching neither — an unknown or environment
// death — resolves to UnownedSlot. `unset` is the "no identity" sentinel (ObjectGuid::Empty
// at runtime, 0 in tests): a killer equal to it, or an unfilled bot slot equal to it, never
// matches, so an empty rival slot can never be mis-credited. Pure and generic over the
// identity type; deterministic; no side effects.
template <typename Id, std::size_t N>
uint32 ResolveOwnerSlot(Id const& killer, Id const& unset, Id const& player,
    std::array<Id, N> const& bots)
{
    if (killer == unset)
        return UnownedSlot;
    if (killer == player)
        return Ledger::PlayerSlot;
    for (std::size_t i = 0; i < N; ++i)
        if (!(bots[i] == unset) && killer == bots[i])
            return static_cast<uint32>(i + 1);
    return UnownedSlot;
}
}

#endif // STORMBREAK_ATTRIBUTION_H
