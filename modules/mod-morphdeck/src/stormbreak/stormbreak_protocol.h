/* Stormbreak Arena — pure protocol / version-compatibility contract.
 *
 * Header-only and dependency-free (only `Define.h` for the width types, the same
 * pattern as `stormbreak_ability.h`) so the AC-07 "client/server effect, cooldown,
 * cost, rank, and version records remain compatible" surface can be exercised from
 * the unit tests without linking any core game object. There is no `Unit`, no spell,
 * and no clock here.
 *
 * This is the SINGLE SOURCE OF TRUTH for the SBREC wire version (relocated from the
 * former local `constexpr` in `stormbreak_phase_a.cpp`): the runtime and the tests
 * read one number, so a version bump can never drift between them unnoticed.
 */
#ifndef STORMBREAK_PROTOCOL_H
#define STORMBREAK_PROTOCOL_H

#include "Define.h"

#include <array>
#include <string_view>

namespace Stormbreak::Protocol
{
// The SBREC wire version. Every `SBREC|v={}|…` record and the version handshake source
// this one constant; bumping it is the deliberate, test-guarded way to break compatibility.
constexpr uint32 ProtocolVersion = 1;

// AC-07 "cost … records remain compatible": Stormbreak abilities are free. The contract
// states the zero cost explicitly rather than omitting it, so a client/probe can rely on it.
constexpr uint32 AbilityCostStormglass = 0;

// The full emitted SBREC phase vocabulary, pinned in one place so a reviewer sees the whole
// wire surface at a glance and a test (U13) guards against accidental drift or a silent
// version bump. Every tag the runtime emits appears here — HELLO is the new C12 handshake;
// RANKUP is the loadout rank-up record; the rest are the C7–C11 lifecycle/ability records.
constexpr std::array<std::string_view, 19> RecordPhases = {{
    "HELLO", "LOADOUT", "RANKUP", "FIGHT", "SHRINK", "EMBER", "BURN", "DEW", "DEWEND",
    "ROOT", "ROOTEND", "ABSORB", "KILL", "CACHE", "MOTE", "LEVELUP", "VICTORY", "DEFEAT",
    "FORFEIT"
}};

// Pure remaining-cooldown arithmetic shared by the "on cooldown — N.N s" HUD line and its
// test, so the displayed countdown and the assertion share one authority. It complements
// `AbilitySpec::OffCooldown` (the boolean gate): a cooldown is up exactly when this returns 0.
constexpr uint32 CooldownRemainingMs(uint32 elapsedMs, uint32 cooldownMs)
{
    return elapsedMs >= cooldownMs ? 0 : cooldownMs - elapsedMs;
}
}

#endif // STORMBREAK_PROTOCOL_H
