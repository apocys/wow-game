/* MorphDeck — pure Phase 4 creature registry (P4.1/P4.2).
 *
 * Header-only and dependency-free (only `Define.h`, same pattern as
 * `morphdeck_form.h` / `morphdeck_nursery.h`) so the versioned roster —
 * card ids, creature entries, families, displays and drops — is a
 * unit-testable frozen contract without linking core.
 *
 * The first 12 Sky Nursery creatures come from the curated catalog
 * (creatures_catalog.csv). Reuse-first visuals: every display id below is
 * evidenced in the AzerothCore base db_world dump (source entry noted per
 * row); runtime render proof on the WoWee client is a live QA gate, exactly
 * as Phase 3 deferred placement polish.
 *
 * Drop model (P4.1): one card (exactly once per character, DB PK-guarded)
 * plus one essence fragment per successful Absorb. Fragment families feed
 * the Phase 5 recipe essences (wind, pollen, dew, root, ember).
 *
 * Registry version: bump when rows change; SQL and tests mirror this.
 */
#ifndef MORPHDECK_CREATURES_H
#define MORPHDECK_CREATURES_H

#include "Define.h"

#include <array>

namespace MorphDeck::Creatures
{
constexpr uint32 RegistryVersion = 1;
constexpr uint32 RosterSize = 12;

struct CreatureDef
{
    uint32 cardId;       // 1..12, collection slot order
    uint32 entry;        // creature_template entry (module range)
    char const* name;
    char const* family;  // catalog family, silhouette identity
    uint32 displayId;    // base-DB-evidenced display (source in SQL comment)
    float scale;
    uint32 fragmentId;   // character_morphdeck_fragments id
    char const* fragmentName;
    char const* lore;    // discovered-lore line (P4.6)
};

// Purrli keeps its frozen Phase-1 identity: entry 900001, card 1,
// fragment 900101 "Wind Curl" (morphdeck_state.h constants).
// New entries occupy 900116–900126 — directly after the Phase 3 chain NPCs
// (900112–900115); the pinned ranges below them stay untouched.
constexpr std::array<CreatureDef, RosterSize> Roster
{{
    {  1, 900001, "Purrli",   "Cat",       5555, 0.75f, 900101, "Wind Curl",
       "A wind-curl cat: preserved, it still purrs against the storm." },
    {  2, 900116, "Faylix",   "Fox",       1100, 0.80f, 900201, "Ember Wisp",
       "A fox wreathed in remembered fire; the flame keeps its shape." },
    {  3, 900117, "Bunbelle", "Rabbit",     328, 0.90f, 900202, "Pollen Puff",
       "Softest of the nursery; its ears still twitch at the Hunger's name." },
    {  4, 900118, "Hootor",   "Owl",      10832, 0.90f, 900203, "Dusk Feather",
       "It watched the first nest fade, and forgot none of it." },
    {  5, 900119, "Terrapin", "Turtle",    1244, 0.90f, 900204, "Root Shell",
       "The shell remembers every blow it has ever turned aside." },
    {  6, 900120, "Aqualotl", "Axolotl",   1079, 0.80f, 900205, "Dew Gill",
       "It regrew everything the world took — except its trust." },
    {  7, 900121, "Dewfawn",  "Deer",       654, 0.90f, 900206, "Dew Antler",
       "Dawn condenses on its antlers; preserved, it never dries." },
    {  8, 900122, "Pandyre",  "Red Panda", 10990, 0.90f, 900207, "Ember Tail",
       "Calm as banked coals; its tail glows when the Hunger is near." },
    {  9, 900123, "Oteri",    "Otter",     2428, 0.70f, 900208, "River Curl",
       "It swims through your deck the way it swam the sky-streams." },
    { 10, 900124, "Lilypad",  "Frog",      6295, 0.90f, 900209, "Sky Hop",
       "One leap carried it between islands. One leap can carry you." },
    { 11, 900125, "Lumoth",   "Moth",     17574, 0.80f, 900210, "Glow Dust",
       "Its wings hold the last light of a nursery that fell." },
    { 12, 900126, "Pengi",    "Penguin",  26452, 0.90f, 900211, "Frost Waddle",
       "It waddled out of the coldest nest and never once complained." },
}};

constexpr CreatureDef const* FindByEntry(uint32 entry)
{
    for (CreatureDef const& def : Roster)
        if (def.entry == entry)
            return &def;
    return nullptr;
}

constexpr CreatureDef const* FindByCardId(uint32 cardId)
{
    for (CreatureDef const& def : Roster)
        if (def.cardId == cardId)
            return &def;
    return nullptr;
}

constexpr bool IsRosterEntry(uint32 entry)
{
    return FindByEntry(entry) != nullptr;
}
} // namespace MorphDeck::Creatures

// Runtime seams (implemented in morphdeck_creatures.cpp; pure code above
// never touches these). Forward declarations only — the header stays
// includable from pure unit tests.
class Player;
class Creature;

namespace MorphDeck
{
    // The explicit Absorb action: evaluates the pure verdict on observed
    // server state, grants exactly-once, despawns on success. Returns true
    // when a card or fragment was granted.
    bool TryAbsorb(Player* player, Creature* target);
}

void AddMorphdeckCreatureScripts();

#endif // MORPHDECK_CREATURES_H
