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
#include "stormbreak_ability.h"  // CooldownMs / OffCooldown / CooldownIndex — the shared cast-readiness gate
#include "stormbreak_loadout.h"  // Board / Slot / Ability — the shared closed loadout vocabulary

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

// AC-04/AC-10 "Brin, Cinder, Luma, Moss, Vale": the five rival contestants' canonical names,
// indexed by (ledger slot - 1). Single authority for the C22 acceptance suite and the runtime
// summon naming, so the roster can never drift between them.
constexpr std::array<std::string_view, 5> RivalNames = {{ "Brin", "Cinder", "Luma", "Moss", "Vale" }};

// C23 (AC-10 on-screen roster): each rival slot summons its OWN creature_template entry, paired
// 1:1 with RivalNames by index. The client resolves creature names per ENTRY through its query
// cache (CMSG_CREATURE_QUERY), so a runtime SetName alone can never reach the screen — five
// distinct names require five entries. The SQL side lives in the pending world updates
// (900100 'Brin' in the phase-A file; 900107..900110 in the C23 roster file) with identical
// stats; the acceptance suite pins both sides so entry/name pairs cannot drift.
constexpr std::array<uint32, 5> RivalEntries = {{ 900100, 900107, 900108, 900109, 900110 }};

// The full emitted SBREC phase vocabulary, pinned in one place so a reviewer sees the whole
// wire surface at a glance and a test (U13) guards against accidental drift or a silent
// version bump. Every tag the runtime emits appears here — HELLO is the new C12 handshake;
// RANKUP is the loadout rank-up record; the C7–C11 lifecycle/ability records follow; the
// C18 additions are POPULATION (the match-start instantiation census, AC-08) and the three
// rival-AI sub-capability observations AIDODGE / AIDISENGAGE / AISTUCK (AC-10); the C19
// storm-production additions (AC-11) are BREAK (the sudden-break announcement), AISTORM
// (a rival burned by the storm), and AIESCAPE (a rival's ESCAPE_STORM run); the C20
// match-resolution additions (AC-04/AC-05) are ELIM (a contestant's exactly-once
// elimination with placement and remaining count) and RESULT (the settled placement/
// eliminations/creatures-defeated/Stormglass/survival-time summary); the P1.4 stage-2B
// addition is ROSTER (the match id, the recipient's own slot, and the full slot->kind:name
// layout, emitted at match start). All are additive at v=1 — an older parser ignores an
// unknown phase.
constexpr std::array<std::string_view, 29> RecordPhases = {{
    "HELLO", "LOADOUT", "RANKUP", "FIGHT", "SHRINK", "EMBER", "BURN", "DEW", "DEWEND",
    "ROOT", "ROOTEND", "ABSORB", "KILL", "CACHE", "MOTE", "LEVELUP", "VICTORY", "DEFEAT",
    "FORFEIT", "POPULATION", "AIDODGE", "AIDISENGAGE", "AISTUCK", "BREAK", "AISTORM", "AIESCAPE",
    "ELIM", "RESULT", "ROSTER"
}};

// Pure remaining-cooldown arithmetic shared by the "on cooldown — N.N s" HUD line and its
// test, so the displayed countdown and the assertion share one authority. It complements
// `AbilitySpec::OffCooldown` (the boolean gate): a cooldown is up exactly when this returns 0.
constexpr uint32 CooldownRemainingMs(uint32 elapsedMs, uint32 cooldownMs)
{
    return elapsedMs >= cooldownMs ? 0 : cooldownMs - elapsedMs;
}

// Sentinel returned by ChooseCastSlot when no equipped ability is ready to cast this decision.
constexpr uint32 NoCastSlot = Loadout::SlotCount;

// The rival AI's choice-free cast selection (Phase 4 Gate C13). Pure — no world, no clock — so the
// player and the AI share ONE readiness/priority rule and it is unit-testable without a game object.
// Given the caster's loadout and its per-family elapsed-since-last-cast times (indexed by
// AbilitySpec::CooldownIndex), it returns the LOWEST-index equipped slot whose family is off cooldown,
// or NoCastSlot when nothing is ready. This is the same per-family cooldown gate the player casts
// through (AbilitySpec::OffCooldown against AbilitySpec::CooldownMs), so the AI never gets cheaper or
// faster casts than a player would. Target-in-range is deliberately NOT decided here: the shared Cast*
// seam validates the target and no-ops when none is reachable, keeping this a pure readiness rule.
constexpr uint32 ChooseCastSlot(Loadout::Board const& board, std::array<uint32, 4> const& elapsedMs)
{
    for (uint32 slot = 0; slot < Loadout::SlotCount; ++slot)
    {
        Loadout::Ability const ability = Loadout::SlotAt(board, slot).ability;
        if (ability == Loadout::Ability::None)
            continue;
        uint32 const idx = AbilitySpec::CooldownIndex(ability);
        if (AbilitySpec::OffCooldown(elapsedMs[idx], AbilitySpec::CooldownMs(ability)))
            return slot;
    }
    return NoCastSlot;
}

// --- Rival AI sub-capability decisions (Phase E C18): pure, clock-free predicates ---
// AC-10 "AI can … use mobility, disengage, heal, and recover from stuck movement". The
// runtime feeds these live Unit values at a bounded scan cadence; the predicates carry
// no world/clock so the thresholds are unit-testable (U18/U19), exactly like ChooseCastSlot.

// Disengage-to-heal: a rival below this percentage of its real max health leaves its current
// fight and runs to a living Mending Mote — the same heal source ConsumeMotes already grants
// to bots (MOTE|target=bot), so disengage reuses the existing recovery loop end to end.
constexpr uint32 DisengageHealthPct = 35;

// Both recovery scans (disengage + stuck-chase) run at this bounded cadence — never every tick.
constexpr uint32 AiRecoveryScanIntervalMs = 3000;

// Stuck-chase detection: a bot in combat whose victim is beyond StuckVictimReach yards and
// that covered less than StuckMinProgress yards since the previous scan is wedged (crowded
// summons, a terrain lip) and re-issues its chase. A bot standing still IN reach is meleeing,
// which is correct behaviour, never "stuck".
constexpr float StuckMinProgress = 1.0f;
constexpr float StuckVictimReach = 5.0f;

constexpr bool ShouldDisengage(uint32 health, uint32 maxHealth)
{
    // 64-bit products so a large live health pool can never overflow the comparison.
    return maxHealth != 0 &&
        static_cast<uint64>(health) * 100 < static_cast<uint64>(maxHealth) * DisengageHealthPct;
}

constexpr bool IsStuckChase(float movedSq, float victimDistance)
{
    return movedSq < StuckMinProgress * StuckMinProgress && victimDistance > StuckVictimReach;
}
}

#endif // STORMBREAK_PROTOCOL_H
