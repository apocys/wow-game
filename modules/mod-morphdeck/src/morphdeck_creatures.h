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
constexpr uint32 RegistryVersion = 2;
constexpr uint32 RosterSize = 138;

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
    // --- P8.6 full roster: cards 13..137 (generated, base-DB-evidenced displays,
    // entries 900300..900424) + hidden legendary Primordia (card 138, 900425). ---
    { 13, 900300, "Moontail", "Wolf",  4124, 0.90f, 900212, "Wind Sigh",
       "Preserved mid-howl, it still dreams of the nursery that raised it." },
    { 14, 900301, "Grumblefur", "Bear",  1006, 0.80f, 900213, "Root Tangle",
       "It remembers the fall of its island in every quiet snore." },
    { 15, 900302, "Snortchomp", "Boar",   503, 0.90f, 900214, "Root Knot",
       "Kept whole, it snuffles exactly as it did under the open sky." },
    { 16, 900303, "Threadstep", "Spider",   382, 0.90f, 900215, "Dew Drop",
       "Kept whole, it spins exactly as it did under the open sky." },
    { 17, 900304, "Keenscale", "Raptor",   180, 0.85f, 900216, "Ember Coal",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 18, 900305, "Moonwhisker", "Cat",   598, 0.90f, 900217, "Ember Spark",
       "It remembers the fall of its island in every quiet purr." },
    { 19, 900306, "Galeplume", "Bird",   490, 0.90f, 900218, "Wind Draft",
       "Kept whole, it glides exactly as it did under the open sky." },
    { 20, 900307, "Cavewing", "Bat",  1955, 0.90f, 900219, "Wind Gust",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 21, 900308, "Snickeryip", "Hyena",  2713, 0.90f, 900220, "Ember Glow",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 22, 900309, "Dashleg", "Strider",    38, 0.80f, 900221, "Wind Curl",
       "Weakened once, preserved forever — it prefers the second." },
    { 23, 900310, "Hillhide", "Kodo",   179, 0.45f, 900222, "Root Stone",
       "Weakened once, preserved forever — it prefers the second." },
    { 24, 900311, "Stingtail", "Scorpid",  2485, 0.90f, 900223, "Ember Flick",
       "Its scuttle still carries the warmth of a nest long gone." },
    { 25, 900312, "Glidefang", "Serpent",  5966, 0.90f, 900224, "Dew Mist",
       "It remembers the fall of its island in every quiet coil." },
    { 26, 900313, "Stardust", "Moth", 12207, 0.90f, 900225, "Pollen Bloom",
       "A small life the storm forgot to erase." },
    { 27, 900314, "Prismscale", "Basilisk", 12344, 0.80f, 900226, "Root Bark",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 28, 900315, "Tidefin", "Turtle",   833, 0.90f, 900227, "Dew Ripple",
       "It answered the Absorb with relief, not fear." },
    { 29, 900316, "Bouncetongue", "Frog", 14936, 0.90f, 900228, "Dew Bead",
       "Kept whole, it hops exactly as it did under the open sky." },
    { 30, 900317, "Knucklechest", "Ape",   843, 0.80f, 900229, "Root Knot 2",
       "A small life the storm forgot to erase." },
    { 31, 900318, "Antlerleap", "Deer",  1991, 0.90f, 900230, "Pollen Mote",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 32, 900319, "Woolfleece", "Ram",  2736, 0.90f, 900231, "Root Knot 3",
       "A small life the storm forgot to erase." },
    { 33, 900320, "Cindertrot", "Fox",   855, 0.90f, 900232, "Ember Spark 2",
       "Kept whole, it trots exactly as it did under the open sky." },
    { 34, 900321, "Cottonfoot", "Rabbit", 16191, 0.90f, 900233, "Pollen Drift",
       "A small life the storm forgot to erase." },
    { 35, 900322, "Scamperdash", "Squirrel",   134, 0.90f, 900234, "Pollen Puff",
       "A small life the storm forgot to erase." },
    { 36, 900323, "Pebbleflip", "Penguin", 24698, 0.90f, 900235, "Dew Drop 2",
       "One of ten thousand shapes the sky refuses to surrender." },
    { 37, 900324, "Meadowmoo", "Cow", 24933, 0.85f, 900236, "Pollen Puff 2",
       "It answered the Absorb with relief, not fear." },
    { 38, 900325, "Puffsnout", "Drake", 17035, 0.70f, 900237, "Ember Spark 3",
       "Weakened once, preserved forever — it prefers the second." },
    { 39, 900326, "Zipwing", "Wasp",  7470, 0.90f, 900238, "Pollen Puff 3",
       "It remembers the fall of its island in every quiet hum." },
    { 40, 900327, "Logjaw", "Croc",   807, 0.80f, 900239, "Dew Drop 3",
       "Kept whole, it lurks exactly as it did under the open sky." },
    { 41, 900328, "Shellshell", "Crab", 27692, 0.90f, 900240, "Dew Drop 4",
       "It answered the Absorb with relief, not fear." },
    { 42, 900329, "Jellyshine", "Slime",  7571, 0.90f, 900241, "Dew Drop 5",
       "One of ten thousand shapes the sky refuses to surrender." },
    { 43, 900330, "Ashpaw", "Wolf", 11415, 0.90f, 900242, "Wind Gust 2",
       "Preserved mid-howl, it still dreams of the nursery that raised it." },
    { 44, 900331, "Grumblebelly", "Bear",  8843, 0.80f, 900243, "Root Knot 4",
       "It answered the Absorb with relief, not fear." },
    { 45, 900332, "Snorthoof", "Boar",   389, 0.90f, 900244, "Root Knot 5",
       "The Hunger passed it by; your deck did not." },
    { 46, 900333, "Dewstep", "Spider",   368, 0.90f, 900245, "Dew Drop 6",
       "Kept whole, it spins exactly as it did under the open sky." },
    { 47, 900334, "Talonscreech", "Raptor",   788, 0.85f, 900246, "Ember Spark 4",
       "The Hunger passed it by; your deck did not." },
    { 48, 900335, "Prowlpaw", "Cat",   320, 0.90f, 900247, "Ember Spark 5",
       "It remembers the fall of its island in every quiet purr." },
    { 49, 900336, "Skywing", "Bird",   410, 0.90f, 900248, "Wind Gust 3",
       "It answered the Absorb with relief, not fear." },
    { 50, 900337, "Duskwing", "Bat",  1954, 0.90f, 900249, "Wind Gust 4",
       "A small life the storm forgot to erase." },
    { 51, 900338, "Gigglegrin", "Hyena", 10902, 0.90f, 900250, "Ember Spark 6",
       "Preserved mid-laugh, it still dreams of the nursery that raised it." },
    { 52, 900339, "Plumestep", "Strider",  1042, 0.80f, 900251, "Wind Gust 5",
       "One of ten thousand shapes the sky refuses to surrender." },
    { 53, 900340, "Stonestep", "Kodo",  1451, 0.45f, 900252, "Root Knot 6",
       "It answered the Absorb with relief, not fear." },
    { 54, 900341, "Barbshell", "Scorpid",  2486, 0.90f, 900253, "Ember Spark 7",
       "Kept whole, it scuttles exactly as it did under the open sky." },
    { 55, 900342, "Opalscale", "Serpent",  1742, 0.90f, 900254, "Dew Drop 7",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 56, 900343, "Starwing", "Moth", 17795, 0.90f, 900255, "Pollen Puff 4",
       "Weakened once, preserved forever — it prefers the second." },
    { 57, 900344, "Prismeye", "Basilisk",   601, 0.80f, 900256, "Root Knot 7",
       "The Hunger passed it by; your deck did not." },
    { 58, 900345, "Mossplod", "Turtle",  7046, 0.90f, 900257, "Dew Drop 8",
       "Kept whole, it paddles exactly as it did under the open sky." },
    { 59, 900346, "Puddlesplash", "Frog",  5379, 0.90f, 900258, "Dew Drop 9",
       "A small life the storm forgot to erase." },
    { 60, 900347, "Bananfist", "Ape",   837, 0.80f, 900259, "Root Knot 8",
       "Preserved mid-drum, it still dreams of the nursery that raised it." },
    { 61, 900348, "Springleap", "Deer",  1992, 0.90f, 900260, "Pollen Puff 5",
       "One of ten thousand shapes the sky refuses to surrender." },
    { 62, 900349, "Clifffleece", "Ram",  2786, 0.90f, 900261, "Root Knot 9",
       "Preserved mid-climb, it still dreams of the nursery that raised it." },
    { 63, 900350, "Wingember", "Drake", 26715, 0.70f, 900262, "Ember Spark 8",
       "Weakened once, preserved forever — it prefers the second." },
    { 64, 900351, "Rivertail", "Croc",   814, 0.80f, 900263, "Dew Drop 10",
       "One of ten thousand shapes the sky refuses to surrender." },
    { 65, 900352, "Jellyblob", "Slime", 12336, 0.90f, 900264, "Dew Drop 11",
       "It remembers the fall of its island in every quiet wobble." },
    { 66, 900353, "Nightpelt", "Wolf",   801, 0.90f, 900265, "Wind Gust 6",
       "It remembers the fall of its island in every quiet howl." },
    { 67, 900354, "Bramblebelly", "Bear",   719, 0.80f, 900266, "Root Knot 10",
       "Weakened once, preserved forever — it prefers the second." },
    { 68, 900355, "Tuskchomp", "Boar",   607, 0.90f, 900267, "Root Knot 11",
       "A small life the storm forgot to erase." },
    { 69, 900356, "Laceleg", "Spider",   955, 0.90f, 900268, "Dew Drop 12",
       "One of ten thousand shapes the sky refuses to surrender." },
    { 70, 900357, "Keenclaw", "Raptor",  2571, 0.85f, 900269, "Ember Spark 9",
       "A small life the storm forgot to erase." },
    { 71, 900358, "Velvetpurr", "Cat",  2437, 0.90f, 900270, "Ember Spark 10",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 72, 900359, "Windbeak", "Bird",  1105, 0.90f, 900271, "Wind Gust 7",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 73, 900360, "Flitsqueak", "Bat",  7896, 0.90f, 900272, "Wind Gust 8",
       "It answered the Absorb with relief, not fear." },
    { 74, 900361, "Scrapjaw", "Hyena",  1536, 0.90f, 900273, "Ember Spark 11",
       "Its laugh still carries the warmth of a nest long gone." },
    { 75, 900362, "Dashstep", "Strider",   178, 0.80f, 900274, "Wind Gust 9",
       "A small life the storm forgot to erase." },
    { 76, 900363, "Plodstep", "Kodo",  1230, 0.45f, 900275, "Root Knot 12",
       "The Hunger passed it by; your deck did not." },
    { 77, 900364, "Stingclaw", "Scorpid",  2487, 0.90f, 900276, "Ember Spark 12",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 78, 900365, "Ribbonscale", "Serpent",  4268, 0.90f, 900277, "Dew Drop 13",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 79, 900366, "Velvetdust", "Moth", 17798, 0.90f, 900278, "Pollen Puff 6",
       "Kept whole, it flutters exactly as it did under the open sky." },
    { 80, 900367, "Gazeeye", "Basilisk",  8797, 0.80f, 900279, "Root Knot 13",
       "A small life the storm forgot to erase." },
    { 81, 900368, "Tideplod", "Turtle", 16361, 0.90f, 900280, "Dew Drop 14",
       "It answered the Absorb with relief, not fear." },
    { 82, 900369, "Puddlehop", "Frog", 29740, 0.90f, 900281, "Dew Drop 15",
       "Preserved mid-hop, it still dreams of the nursery that raised it." },
    { 83, 900370, "Thumpswing", "Ape",   838, 0.80f, 900282, "Root Knot 14",
       "It answered the Absorb with relief, not fear." },
    { 84, 900371, "Springhoof", "Deer", 10890, 0.90f, 900283, "Pollen Puff 7",
       "Preserved mid-leap, it still dreams of the nursery that raised it." },
    { 85, 900372, "Curlstep", "Ram",  2787, 0.90f, 900284, "Root Knot 15",
       "Kept whole, it climbs exactly as it did under the open sky." },
    { 86, 900373, "Wingsnout", "Drake", 26742, 0.70f, 900285, "Ember Spark 13",
       "Preserved mid-hover, it still dreams of the nursery that raised it." },
    { 87, 900374, "Logtooth", "Croc",  1039, 0.80f, 900286, "Dew Drop 16",
       "Preserved mid-lurk, it still dreams of the nursery that raised it." },
    { 88, 900375, "Frostpaw", "Wolf",   165, 0.90f, 900287, "Wind Gust 10",
       "One of ten thousand shapes the sky refuses to surrender." },
    { 89, 900376, "Sleepyhug", "Bear",   707, 0.80f, 900288, "Root Knot 16",
       "Kept whole, it snores exactly as it did under the open sky." },
    { 90, 900377, "Acornsnout", "Boar",   381, 0.90f, 900289, "Root Knot 17",
       "A small life the storm forgot to erase." },
    { 91, 900378, "Shadowspin", "Spider",  2541, 0.90f, 900290, "Dew Drop 17",
       "It answered the Absorb with relief, not fear." },
    { 92, 900379, "Keenscreech", "Raptor",   670, 0.85f, 900291, "Ember Spark 14",
       "Preserved mid-sprint, it still dreams of the nursery that raised it." },
    { 93, 900380, "Duskpaw", "Cat",   633, 0.90f, 900292, "Ember Spark 15",
       "Preserved mid-purr, it still dreams of the nursery that raised it." },
    { 94, 900381, "Featherbeak", "Bird", 10824, 0.90f, 900293, "Wind Gust 11",
       "A small life the storm forgot to erase." },
    { 95, 900382, "Cavesqueak", "Bat", 14562, 0.90f, 900294, "Wind Gust 12",
       "Its flit still carries the warmth of a nest long gone." },
    { 96, 900383, "Cackleyip", "Hyena",  2712, 0.90f, 900295, "Ember Spark 16",
       "The Gaunt once named it prey. Your deck names it kept." },
    { 97, 900384, "Plumeneck", "Strider",  1283, 0.80f, 900296, "Wind Gust 13",
       "A small life the storm forgot to erase." },
    { 98, 900385, "Earthhorn", "Kodo", 10918, 0.45f, 900297, "Root Knot 18",
       "It answered the Absorb with relief, not fear." },
    { 99, 900386, "Amberclaw", "Scorpid",  2732, 0.90f, 900298, "Ember Spark 17",
       "A small life the storm forgot to erase." },
    {100, 900387, "Ribbonfang", "Serpent",  2705, 0.90f, 900299, "Dew Drop 18",
       "Its coil still carries the warmth of a nest long gone." },
    {101, 900388, "Starflutter", "Moth", 19771, 0.90f, 900300, "Pollen Puff 8",
       "Kept whole, it flutters exactly as it did under the open sky." },
    {102, 900389, "Crystalscale", "Basilisk",  8802, 0.80f, 900301, "Root Knot 19",
       "It remembers the fall of its island in every quiet stare." },
    {103, 900390, "Pebbleplod", "Turtle", 21457, 0.90f, 900302, "Dew Drop 19",
       "Weakened once, preserved forever — it prefers the second." },
    {104, 900391, "Bananswing", "Ape",   809, 0.80f, 900303, "Root Knot 20",
       "The Hunger passed it by; your deck did not." },
    {105, 900392, "Dapplegaze", "Deer", 10894, 0.90f, 900304, "Pollen Puff 9",
       "Preserved mid-leap, it still dreams of the nursery that raised it." },
    {106, 900393, "Cliffstep", "Ram",  2785, 0.90f, 900305, "Root Knot 21",
       "It answered the Absorb with relief, not fear." },
    {107, 900394, "Scaleember", "Drake", 26882, 0.70f, 900306, "Ember Spark 18",
       "The Gaunt once named it prey. Your deck names it kept." },
    {108, 900395, "Grintooth", "Croc",  2548, 0.80f, 900307, "Dew Drop 20",
       "The Gaunt once named it prey. Your deck names it kept." },
    {109, 900396, "Stormtail", "Wolf",   903, 0.90f, 900308, "Wind Gust 14",
       "Kept whole, it howls exactly as it did under the open sky." },
    {110, 900397, "Honeybelly", "Bear",   762, 0.80f, 900309, "Root Knot 22",
       "One of ten thousand shapes the sky refuses to surrender." },
    {111, 900398, "Bristlechomp", "Boar",   744, 0.90f, 900310, "Root Knot 23",
       "It remembers the fall of its island in every quiet snuffle." },
    {112, 900399, "Silkstep", "Spider",   958, 0.90f, 900311, "Dew Drop 21",
       "Its spin still carries the warmth of a nest long gone." },
    {113, 900400, "Jadestep", "Raptor",   960, 0.85f, 900312, "Ember Spark 19",
       "It answered the Absorb with relief, not fear." },
    {114, 900401, "Velvetpaw", "Cat",   599, 0.90f, 900313, "Ember Spark 20",
       "The Hunger passed it by; your deck did not." },
    {115, 900402, "Sunwing", "Bird",   388, 0.90f, 900314, "Wind Gust 15",
       "Preserved mid-glide, it still dreams of the nursery that raised it." },
    {116, 900403, "Whispersqueak", "Bat", 11032, 0.90f, 900315, "Wind Gust 16",
       "A small life the storm forgot to erase." },
    {117, 900404, "Cacklegrin", "Hyena",  4636, 0.90f, 900316, "Ember Spark 21",
       "Kept whole, it laughs exactly as it did under the open sky." },
    {118, 900405, "Stiltneck", "Strider", 11316, 0.80f, 900317, "Wind Gust 17",
       "It answered the Absorb with relief, not fear." },
    {119, 900406, "Stonehorn", "Kodo",  1232, 0.45f, 900318, "Root Knot 24",
       "One of ten thousand shapes the sky refuses to surrender." },
    {120, 900407, "Ambertail", "Scorpid",  2488, 0.90f, 900319, "Ember Spark 22",
       "It remembers the fall of its island in every quiet scuttle." },
    {121, 900408, "Coilscale", "Serpent", 10991, 0.90f, 900320, "Dew Drop 22",
       "It remembers the fall of its island in every quiet coil." },
    {122, 900409, "Glimmerdust", "Moth", 23434, 0.90f, 900321, "Pollen Puff 10",
       "A small life the storm forgot to erase." },
    {123, 900410, "Crystaleye", "Basilisk",  2174, 0.80f, 900322, "Root Knot 25",
       "It answered the Absorb with relief, not fear." },
    {124, 900411, "Patienceshell", "Turtle", 14661, 0.90f, 900323, "Dew Drop 23",
       "Its paddle still carries the warmth of a nest long gone." },
    {125, 900412, "Knucklefist", "Ape",  3186, 0.80f, 900324, "Root Knot 26",
       "It answered the Absorb with relief, not fear." },
    {126, 900413, "Gladeleap", "Deer",  2161, 0.90f, 900325, "Pollen Puff 11",
       "It answered the Absorb with relief, not fear." },
    {127, 900414, "Nimblehorn", "Ram",  2784, 0.90f, 900326, "Root Knot 27",
       "It answered the Absorb with relief, not fear." },
    {128, 900415, "Logtail", "Croc",  1036, 0.80f, 900327, "Dew Drop 24",
       "Kept whole, it lurks exactly as it did under the open sky." },
    {129, 900416, "Stormpelt", "Wolf",   802, 0.90f, 900328, "Wind Gust 18",
       "A small life the storm forgot to erase." },
    {130, 900417, "Sleepysnout", "Bear",  8840, 0.80f, 900329, "Root Knot 28",
       "Weakened once, preserved forever — it prefers the second." },
    {131, 900418, "Trufflesnout", "Boar",   704, 0.90f, 900330, "Root Knot 29",
       "Weakened once, preserved forever — it prefers the second." },
    {132, 900419, "Gloomleg", "Spider",   513, 0.90f, 900331, "Dew Drop 25",
       "Weakened once, preserved forever — it prefers the second." },
    {133, 900420, "Sprintstep", "Raptor",  4806, 0.85f, 900332, "Ember Spark 23",
       "The Hunger passed it by; your deck did not." },
    {134, 900421, "Moonpurr", "Cat",   614, 0.90f, 900333, "Ember Spark 24",
       "Preserved mid-purr, it still dreams of the nursery that raised it." },
    {135, 900422, "Soarcry", "Bird",  1106, 0.90f, 900334, "Wind Gust 19",
       "It remembers the fall of its island in every quiet glide." },
    {136, 900423, "Flitwing", "Bat", 23513, 0.90f, 900335, "Wind Gust 20",
       "Its flit still carries the warmth of a nest long gone." },
    {137, 900424, "Dashneck", "Strider",  1219, 0.80f, 900336, "Wind Gust 21",
       "One of ten thousand shapes the sky refuses to surrender." },
    {138, 900425, "Primordia", "First Slime", 4393, 1.60f, 900337, "Origin Drop",
       "Before the islands, before the Hunger, there was one drop that chose to keep things. You are its echo." },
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
