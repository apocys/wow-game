/* Stormbreak Arena — pure entry/leave gate contract (P1.1 Warden NPC slice).
 *
 * Header-only and dependency-free (only `Define.h`, the same pattern as
 * `stormbreak_storm.h` / `stormbreak_warden.h`) so the single admission decision both
 * player routes share — the Warden gossip NPC and the QA chat command — is
 * unit-testable without linking any core game object. There is no `Player`, no
 * session map, and no teleport here — the runtime feeds `Decide` the one fact it
 * owns (does this GUID have a live session?) and acts on the returned verdict.
 *
 * The FEEDBACK STRINGS ARE FROZEN: they are the exact chat lines the accepted
 * C1–C25 evidence captured for `.stormbreak enter` / `.stormbreak leave`
 * ("Stormbreak: entering arena." / "Stormbreak: already inside." /
 * "Stormbreak: returned." / "Stormbreak: not inside."). Both routes emit them
 * through this one table, so the player-facing vocabulary cannot fork.
 *
 * NAMING NOTE: `Stormbreak::Warden` (stormbreak_warden.h) is the in-match storm
 * warden ELITE (AC-09 telegraph/pulse). This file is the out-of-match gatekeeper
 * NPC contract; it deliberately lives in its own `Gate` namespace to keep the two
 * apart.
 */
#ifndef STORMBREAK_GATE_H
#define STORMBREAK_GATE_H

#include "Define.h"

namespace Stormbreak::Gate
{
// Warden gatekeeper NPC template entry. Module range 900xxx; 900000–900003 are
// MorphDeck world content, 900100–900110 are Stormbreak match summons/rivals —
// this is the next free slot (pinned by unit test against the rival roster).
constexpr uint32 NpcEntry = 900111;

// Gossip menu contract for the Warden NPC: labels and action ids. The ids only
// need to be distinct and stable within this menu.
constexpr char const* EnterLabel = "Enter the Stormbreak.";
constexpr char const* LeaveLabel = "Leave the Stormbreak.";
constexpr char const* ReplayLabel = "Replay the Stormbreak.";
constexpr uint32 GossipActionEnter = 1;
constexpr uint32 GossipActionLeave = 2;
constexpr uint32 GossipActionReplay = 3;

// In-arena gatekeeper placement (P1.1 explicit Leave): StartMatch summons the SAME Warden
// template (NpcEntry, same 'stormbreak_warden_gate' script) into the arena as a
// session-tracked summon, so the identical gossip surface — which already offers
// LeaveLabel to a player with a live session — exists on the arena map with zero new
// content or script. The offset is from the arena anchor along +Y (the Zephyr Ring
// direction the player faces on arrival): visible immediately, within NPC interaction
// range of the arrival point, and strictly inside every shrink phase's storm radius
// (pinned by StormbreakGateTest) so the leave surface is reachable without crossing the
// boundary at any point in the match.
constexpr float ArenaGateOffsetX = 0.0f;
constexpr float ArenaGateOffsetY = 4.0f;

enum class Request : uint8
{
    Enter,
    Leave,
    Replay,
};

enum class Verdict : uint8
{
    EnterOk,
    AlreadyInside,
    LeaveOk,
    NotInside,
    ReplayOk,
};

// The whole admission rule: one live session per GUID, enter only from outside,
// leave and replay only from inside. `inside` is the single runtime input (a
// live session exists for the requesting player).
constexpr Verdict Decide(Request request, bool inside)
{
    if (request == Request::Enter)
        return inside ? Verdict::AlreadyInside : Verdict::EnterOk;
    if (request == Request::Replay)
        return inside ? Verdict::ReplayOk : Verdict::NotInside;
    return inside ? Verdict::LeaveOk : Verdict::NotInside;
}

// Does this verdict authorise the enter transition (mint session + teleport)?
constexpr bool Admits(Verdict verdict)
{
    return verdict == Verdict::EnterOk;
}

// Does this verdict authorise the leave transition (cleanup + restore)?
constexpr bool Releases(Verdict verdict)
{
    return verdict == Verdict::LeaveOk;
}

// Does this verdict authorise the replay transition (reset session state, mint a
// fresh match generation, re-teleport + countdown)?
constexpr bool Replays(Verdict verdict)
{
    return verdict == Verdict::ReplayOk;
}

// Frozen player-facing feedback, one line per verdict — byte-identical to the
// accepted chat-command outputs (see file header).
constexpr char const* Feedback(Verdict verdict)
{
    switch (verdict)
    {
        case Verdict::EnterOk:
            return "Stormbreak: entering arena.";
        case Verdict::AlreadyInside:
            return "Stormbreak: already inside.";
        case Verdict::LeaveOk:
            return "Stormbreak: returned.";
        case Verdict::NotInside:
            return "Stormbreak: not inside.";
        case Verdict::ReplayOk:
            return "Stormbreak: replaying — fresh match.";
    }
    return "Stormbreak: unknown.";
}
}

#endif // STORMBREAK_GATE_H
