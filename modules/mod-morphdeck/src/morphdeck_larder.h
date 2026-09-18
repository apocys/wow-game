/*
 * MorphDeck — Hollow Larder (D1), pure rules. Phase C.3 / P6.1–P6.3.
 *
 * The Larder is a 3-room "sealed pantry" dungeon on the Deadmines map (36):
 * the first stretch of the mine (entrance hall → mast-room approach → the
 * grain vault where Broodmother Bunbelle nests) is re-dressed with MorphDeck
 * wildlife in a private phase. Vanilla Deadmines content is never touched —
 * the Larder lives in LarderPhase, the Defias stay in PHASEMASK_NORMAL.
 *
 * Gimmick — *portion control* (STORYLINE.md D1): each room's creatures must be
 * absorbed in SIZE ORDER, smallest first. Absorbing out of order does not
 * fail the absorb (the card/fragment are still yours); it simply does not
 * count toward the room and the ward-lock stays shut. The door opens when
 * every creature of the room has been absorbed in order.
 *
 * Boss — Broodmother Bunbelle (900156): an overgrown Bunbelle shielding three
 * fading kits (900157). She is immune while any kit lives; the kits are tiny
 * roster-family creatures that must be ABSORBED (killing one erases it and
 * respawns it after a beat — "rescue, not loot"). With the kits preserved she
 * fights; at Weakened she can be absorbed like any alpha — the finale is a
 * preservation, not a corpse (P6 acceptance).
 *
 * Everything decided here is a pure function of counters the runtime feeds;
 * the instance script only gathers facts and opens doors.
 */
#ifndef MORPHDECK_LARDER_H
#define MORPHDECK_LARDER_H

#include "Define.h"

#include <array>

namespace MorphDeck::Larder
{
constexpr uint32 MapId = 36;            // Deadmines (assets ship in every client)
constexpr uint32 LarderPhase = 32;      // private phase bit — vanilla content is phase 1
constexpr uint32 RoomCount = 3;

// Entry ids (900155–900159 were free; 900160 is the Lich King echo).
constexpr uint32 NpcLarderKeeper   = 900155; // questgiver at the Cradle: opens the Larder
constexpr uint32 NpcBroodmother    = 900156; // boss
constexpr uint32 NpcFadingKit      = 900157; // x3, absorb-only
constexpr uint32 NpcLarderEcho     = 900158; // absorb-only proxy: "kit rescued" quest credit
constexpr uint32 NpcLarderVault    = 900159; // absorb-only proxy: "Broodmother preserved"
constexpr uint32 NpcKitKept        = 900161; // absorb-only proxy: "Fading Kit preserved" (900160 = Lich King echo)

// Doors (gameobject entries, own template rows reusing the Deadmines door display).
constexpr uint32 GoWardLock1 = 900510;
constexpr uint32 GoWardLock2 = 900511;
constexpr uint32 GoWardLock3 = 900512;

// Quests (900028–900030 free, chained off 900011 via PrevQuestID).
constexpr uint32 QuestPortionControl = 900028; // rooms 1–3 in order
constexpr uint32 QuestFadingKits     = 900029; // absorb the 3 kits
constexpr uint32 QuestBroodmother    = 900030; // preserve Broodmother Bunbelle

// Room roster: which roster creature entries live in each room, in the
// order they must be absorbed (smallest → largest by displayed scale).
// Room 1: Lilypad (frog) → Bunbelle (rabbit) → Purrli (cat)
// Room 2: Oteri (otter) → Faylix (fox) → Dewfawn (deer)
// Room 3: Terrapin (turtle) → Pandyre (red panda) → Hootor (owl)
struct Room
{
    uint32 index;                      // 0..2
    std::array<uint32, 3> order;       // creature_template entries, smallest first
    uint32 door;                       // ward-lock gameobject entry opened on clear
};

constexpr std::array<Room, RoomCount> Rooms
{{
    { 0, { 900124, 900117, 900001 }, GoWardLock1 },
    { 1, { 900123, 900116, 900121 }, GoWardLock2 },
    { 2, { 900119, 900122, 900118 }, GoWardLock3 },
}};

constexpr Room const* FindRoomByEntry(uint32 entry)
{
    for (Room const& r : Rooms)
        for (uint32 e : r.order)
            if (e == entry)
                return &r;
    return nullptr;
}

constexpr Room const* FindRoomByDoor(uint32 goEntry)
{
    for (Room const& r : Rooms)
        if (r.door == goEntry)
            return &r;
    return nullptr;
}

// Per-room progress: how many of `order` have been absorbed in sequence.
struct RoomProgress
{
    uint32 done = 0; // 0..3
};

enum class AbsorbOutcome : uint8
{
    NotInLarder,     // creature is not part of any room
    Advanced,        // correct next creature: progress++
    RoomCleared,     // that absorb finished the room: open its door
    OutOfOrder,      // wrong size — absorb still grants, room does not advance
    AlreadyCleared,  // room already open (respawned filler)
};

// The single decision point for a room absorb.
constexpr AbsorbOutcome OnRoomAbsorb(Room const* room, RoomProgress& progress, uint32 entry)
{
    if (!room)
        return AbsorbOutcome::NotInLarder;
    if (progress.done >= room->order.size())
        return AbsorbOutcome::AlreadyCleared;
    if (room->order[progress.done] != entry)
        return AbsorbOutcome::OutOfOrder;
    ++progress.done;
    return progress.done == room->order.size() ? AbsorbOutcome::RoomCleared : AbsorbOutcome::Advanced;
}

// Boss state machine — Broodmother is untouchable until every kit is preserved.
constexpr uint32 KitCount = 3;

struct BossState
{
    uint32 kitsPreserved = 0;   // absorbed (rescued) kits
    bool broodmotherPreserved = false;
};

constexpr bool BroodmotherVulnerable(BossState const& s)
{
    return s.kitsPreserved >= KitCount && !s.broodmotherPreserved;
}

// A kit that DIES (killed instead of absorbed) is erased, not rescued: it
// does not count, and it respawns so the player can try again. Pure rule:
constexpr bool KitDeathCounts()
{
    return false;
}

// Party eligibility (P6.3): quest credit is group-wide through the native
// RewardPlayerAndGroupAtEvent path; the CARD stays with the absorber, but
// every party member in the instance receives the fragment when the
// Broodmother is preserved — the "rare fragment" of the slice.
constexpr uint32 BroodmotherFragmentId = 900202; // Pollen Puff (Bunbelle family)
constexpr uint32 PartyFragmentBonus = 2;

// The Broodmother and her kits are Bunbelle VARIANTS, not new species: they
// weaken and absorb exactly like Bunbelle (900117) — same card, same
// fragment — so the collection stays 138 and "rescue" reads as preservation
// of the family. Anything else maps to itself.
constexpr uint32 BunbelleEntry = 900117;
constexpr uint32 AbsorbAlias(uint32 entry)
{
    return (entry == NpcBroodmother || entry == NpcFadingKit) ? BunbelleEntry : entry;
}
}

#endif
