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
    Challenge,
    QueueLeave,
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

// --- P1.4 challenge queue: how two humans find each other at this same gate ---

// The queue surface extends the one Warden gossip menu: two more labels, two
// more stable action ids, same NPC, same script.
constexpr char const* ChallengeLabel = "Challenge the Stormbreak (find a rival).";
constexpr char const* QueueLeaveLabel = "Leave the challenge queue.";
constexpr uint32 GossipActionChallenge = 4;
constexpr uint32 GossipActionQueueLeave = 5;

enum class ChallengeVerdict : uint8
{
    Queued,
    Matched,
    QueueLeft,
    AlreadyQueued,
    AlreadyInside,
    NotQueued,
    ArenaBusy,
};

// The whole challenge-queue rule. Precedence: inside beats everything (invariant
// 1 — a player with a live session is never queued — makes inside+queued
// impossible at runtime, but the pure rule must still be total), then queued,
// then a busy arena; only a free arena with a waiting peer forms a match.
constexpr ChallengeVerdict DecideChallenge(Request request, bool inside, bool queued, bool queueHasPeer, bool arenaBusy)
{
    if (request == Request::Challenge)
    {
        if (inside)
            return ChallengeVerdict::AlreadyInside;
        if (queued)
            return ChallengeVerdict::AlreadyQueued;
        if (arenaBusy)
            return ChallengeVerdict::ArenaBusy;
        return queueHasPeer ? ChallengeVerdict::Matched : ChallengeVerdict::Queued;
    }
    if (request == Request::QueueLeave)
        return queued ? ChallengeVerdict::QueueLeft : ChallengeVerdict::NotQueued;
    return ChallengeVerdict::NotQueued; // non-queue requests never reach this table; defined no-op
}

// Does this verdict add the requester to the challenge queue?
constexpr bool Enqueues(ChallengeVerdict verdict)
{
    return verdict == ChallengeVerdict::Queued;
}

// Does this verdict form the shared match (requester + waiting peer)?
constexpr bool Forms(ChallengeVerdict verdict)
{
    return verdict == ChallengeVerdict::Matched;
}

// Does this verdict remove the requester from the challenge queue?
constexpr bool Dequeues(ChallengeVerdict verdict)
{
    return verdict == ChallengeVerdict::QueueLeft;
}

// Frozen player-facing feedback, one line per challenge verdict. AlreadyInside
// deliberately shares the entry gate's line — one vocabulary, never a fork.
constexpr char const* ChallengeFeedback(ChallengeVerdict verdict)
{
    switch (verdict)
    {
        case ChallengeVerdict::Queued:
            return "Stormbreak: queued — awaiting a rival.";
        case ChallengeVerdict::Matched:
            return "Stormbreak: rival found — forming match.";
        case ChallengeVerdict::QueueLeft:
            return "Stormbreak: left the queue.";
        case ChallengeVerdict::AlreadyQueued:
            return "Stormbreak: already queued.";
        case ChallengeVerdict::AlreadyInside:
            return "Stormbreak: already inside.";
        case ChallengeVerdict::NotQueued:
            return "Stormbreak: not queued.";
        case ChallengeVerdict::ArenaBusy:
            return "Stormbreak: the arena is busy — try again soon.";
    }
    return "Stormbreak: unknown.";
}
}

#endif // STORMBREAK_GATE_H
