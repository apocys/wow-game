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

#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Stormbreak::Roster
{
// The field is always the ledger's fixed six slots, however many are human.
constexpr uint32 ContestantCount = Ledger::SlotCount;
constexpr uint32 MinHumans = 1;
constexpr uint32 MaxHumans = 2;

// Match-owned countdown admission. The scheduler probes once per second and only
// consumes a countdown step after the human has completed the far teleport and is
// materially in the arena. A permanently stalled transfer is bounded: after this
// many probes the runtime tears the session/match down instead of leaking it.
constexpr uint32 ArrivalProbeLimit = 30;

enum class ArrivalAction : uint8
{
    Drop,
    Wait,
    Advance,
    Abort
};

enum class DeferredAction : uint8
{
    Drop,
    Run
};

// Every match-owned timer asks this before touching runtime state. Keeping the
// policy pure pins the safety contract: stale work only drops; it never performs
// cleanup that could close or mutate a successor match.
constexpr DeferredAction DecideDeferredAction(bool guardHolds)
{
    return guardHolds ? DeferredAction::Run : DeferredAction::Drop;
}

// TaskContext increments its repeat counter whenever Repeat() requeues the same
// closure. Converting it here makes the timeout progression pure and testable:
// first invocation = probe 1, final permitted invocation = probe 30.
constexpr uint32 ArrivalProbeNumber(uint32 repeatCounter)
{
    return repeatCounter + 1;
}

constexpr ArrivalAction DecideArrivalAction(bool guardHolds, bool sessionCurrent,
    bool connected, bool inWorld, bool onArenaMap, uint32 probes)
{
    // A stale callback owns nothing. In particular, replay renews the same match
    // id under a successor generation, so stale work must never close that match.
    if (!guardHolds || !sessionCurrent)
        return ArrivalAction::Drop;
    if (!connected)
        return ArrivalAction::Abort;
    if (inWorld && onArenaMap)
        return ArrivalAction::Advance;
    return probes >= ArrivalProbeLimit ? ArrivalAction::Abort : ArrivalAction::Wait;
}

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

// P1.4 stage 2B: the cross-log correlation key. Server log lines key a match by
// "M<id>:<generation>" — GUID-free, so both humans' evidence greps agree.
inline std::string MatchKey(uint32 matchId, uint32 generation)
{
    return "M" + std::to_string(matchId) + ":" + std::to_string(generation);
}

// One ROSTER wire line's worth of a contestant: the REAL ledger slot it holds
// (gaps allowed — a rival that failed to summon leaves its slot out entirely),
// whether it is a human, and its display name.
struct RosterEntry
{
    uint32 slot;
    bool human;
    std::string_view name;
};

// The additive ROSTER wire record: match identity, the recipient's own slot,
// and the slot->kind:name layout of the ACTUAL field. Entries carry their real
// ledger slots so the record can never compact a partially-summoned field —
// the wire slots always match the ELIM/KILL slot numbers and the server-log
// participants line. Pure formatting — the protocol version is passed in so
// this header stays free of stormbreak_protocol.h.
inline std::string RosterRecord(uint32 version, uint32 matchId, uint32 youSlot,
    std::span<RosterEntry const> entries)
{
    uint32 humans = 0;
    for (RosterEntry const& entry : entries)
        if (entry.human)
            ++humans;
    std::string record = "SBREC|v=" + std::to_string(version) + "|phase=ROSTER|match=M" +
        std::to_string(matchId) + "|you=" + std::to_string(youSlot) + "|humans=" +
        std::to_string(humans) + "|slots=";
    bool first = true;
    for (RosterEntry const& entry : entries)
    {
        if (!first)
            record += ',';
        first = false;
        record += std::to_string(entry.slot) + (entry.human ? ":player:" : ":bot:");
        record.append(entry.name);
    }
    return record;
}

// P1.4 stage 2A: one contestant's membership in a match — the raw GUID it is
// known by, the ledger slot it occupies, and whether it is a human. Pure model
// numbers only; the GUID is opaque here (the game side passes ObjectGuid's raw
// 64-bit value).
struct Participant
{
    uint64 guid = 0;
    uint32 slot = Ledger::InvalidSlot;
    bool human = false;
};

// A live match: the minted id, the generation every deferred capture gates on,
// and the enrolled participants (humans and tracked summons alike).
struct Match
{
    uint32 id = 0;
    uint32 generation = 0;
    std::vector<Participant> participants;
};

// P1.4 stage 2B-2 note N-4 (acceptance verdict, sentinel-acceptance-verdict-2b2-20260806):
// one summon the runtime still tracks in its session, paired with the ledger slot the
// session's own indexing implies for it. The game side builds these from `State::bots`,
// where the array index IS the slot (bots[i] -> BotSlot(1, i)); keeping the pair explicit
// lets the drift measurement below stay pure.
struct TrackedSummon
{
    uint64 guid = 0;
    uint32 slot = Ledger::InvalidSlot;
};

// The result of measuring the session's tracked summons against the directory's
// participant list for the same match — the two ledgers that MUST agree.
struct Drift
{
    uint32 tracked = 0;     // summons the session still holds
    uint32 missing = 0;     // tracked, but the directory has no participant record
    uint32 misslotted = 0;  // enrolled, but at a different slot (or flagged human)

    bool Clean() const { return !missing && !misslotted; }
};

// N-4: `OwningHumanOf`'s session-scan fallback deliberately keeps a creature resolvable
// when its directory enrollment was refused, so the AI never goes inert. That resilience
// is correct, but it also MASKS an enrollment regression: every rival keeps behaving
// normally while the directory quietly loses them, and the only trace is a LOG_ERROR at
// enroll time that nothing re-checks. This measures the two ledgers against each other so
// the drift is observable as a state, not merely as a past log line.
//
// Pure and allocation-free: the caller supplies the tracked summons and the match, and
// gets counts back. A null match means the directory knows nothing at all about them, so
// every tracked summon counts as missing.
inline Drift MeasureDrift(Match const* match, std::span<TrackedSummon const> tracked)
{
    Drift drift;
    for (TrackedSummon const& summon : tracked)
    {
        if (!summon.guid)
            continue;
        ++drift.tracked;

        Participant const* enrolled = nullptr;
        if (match)
            for (Participant const& participant : match->participants)
                if (participant.guid == summon.guid)
                {
                    enrolled = &participant;
                    break;
                }

        if (!enrolled)
            ++drift.missing;
        else if (enrolled->human || enrolled->slot != summon.slot)
            ++drift.misslotted;
    }
    return drift;
}

// The match registry — the single ownership structure the design's
// Matches/PlayerMatch/BotMatch/NextMatchId statics collapse into. It owns every
// live Match, mints ids, and keeps the GUID -> match index consistent with the
// participant lists, so "who is in which match" has exactly one authority.
// Match pointers stay valid until Close (node-based storage).
class Directory
{
public:
    // Mint the next match id (starting at 1 — 0 is never a live match) and
    // open an empty match under `generation`.
    Match& Open(uint32 generation)
    {
        uint32 const id = _nextId++;
        Match& match = _matches[id];
        match.id = id;
        match.generation = generation;
        return match;
    }

    Match* Find(uint32 matchId)
    {
        auto it = _matches.find(matchId);
        return it != _matches.end() ? &it->second : nullptr;
    }

    Match* FindByParticipant(uint64 guid)
    {
        auto it = _index.find(guid);
        return it != _index.end() ? Find(it->second) : nullptr;
    }

    Participant const* ParticipantOf(uint64 guid)
    {
        Match* match = FindByParticipant(guid);
        if (!match)
            return nullptr;
        for (Participant const& participant : match->participants)
            if (participant.guid == guid)
                return &participant;
        return nullptr;
    }

    // Enroll `guid` into a live match. Refused when the match does not exist or
    // the GUID already belongs to a match — one GUID, one participant record.
    bool Enroll(uint32 matchId, uint64 guid, uint32 slot, bool human)
    {
        Match* match = Find(matchId);
        if (!match || _index.contains(guid))
            return false;
        match->participants.push_back({ guid, slot, human });
        _index[guid] = matchId;
        return true;
    }

    // The stateful face of the pure guard: a captured (matchId, generation)
    // pair holds only while that match is still open under that exact
    // generation.
    bool GuardHolds(uint32 matchId, uint32 generation) const
    {
        auto it = _matches.find(matchId);
        return it != _matches.end() &&
            Roster::GuardHolds(it->second.id, it->second.generation, matchId, generation);
    }

    // Replay: keep the match (and its humans) but drop every non-human
    // participant from the index and move to the fresh generation — the pure
    // mirror of the legacy bots.fill(Empty) + generation bump.
    void Renew(uint32 matchId, uint32 generation)
    {
        Match* match = Find(matchId);
        if (!match)
            return;
        auto keep = match->participants.begin();
        for (Participant const& participant : match->participants)
        {
            if (participant.human)
                *keep++ = participant;
            else
                _index.erase(participant.guid);
        }
        match->participants.erase(keep, match->participants.end());
        match->generation = generation;
    }

    // D-1 (design §6.1/§9): practice Replay mints a fresh generation AND a fresh
    // MatchId. Renew alone keeps the id, which satisfies the safety contract
    // (GuardHolds gates on the pair) but breaks the §9 acceptance line and the
    // `match=M<id>` correlation promise — two successive practice matches would
    // share one id in the logs and be indistinguishable when grepping evidence.
    //
    // The old match is closed and a brand new one opened, carrying the humans
    // across at their existing slots; non-humans are dropped exactly as Renew
    // drops them (their summons are despawned by the caller). Returns the fresh
    // match, or nullptr when `matchId` is not live — the caller must then treat
    // the session as desynchronized rather than silently proceeding.
    //
    // Ordering matters: Close first frees the humans' index entries, so the
    // re-enroll into the fresh match cannot be refused by the stale index.
    Match* Replay(uint32 matchId, uint32 generation)
    {
        Match* old = Find(matchId);
        if (!old)
            return nullptr;

        std::vector<Participant> humans;
        for (Participant const& participant : old->participants)
            if (participant.human)
                humans.push_back(participant);

        Close(matchId);

        Match& fresh = Open(generation);
        for (Participant const& human : humans)
            Enroll(fresh.id, human.guid, human.slot, true);
        return &fresh;
    }

    // Cleanup: forget the match and unindex every participant it still holds.
    void Close(uint32 matchId)
    {
        auto it = _matches.find(matchId);
        if (it == _matches.end())
            return;
        for (Participant const& participant : it->second.participants)
            _index.erase(participant.guid);
        _matches.erase(it);
    }

private:
    std::unordered_map<uint32, Match> _matches;
    std::unordered_map<uint64, uint32> _index;
    uint32 _nextId = 1;
};
}

#endif // STORMBREAK_ROSTER_H
