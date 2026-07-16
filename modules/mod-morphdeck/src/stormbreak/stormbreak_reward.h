/* Stormbreak Arena — pure seeded reward tables (AC-09).
 *
 * Header-only and dependency-free (only `Define.h` plus the ledger's Reward value type,
 * the same pattern as `stormbreak_storm.h`) so the normal/elite/cache reward tables and
 * the seeded roll are unit-testable without linking any core game object. There is no
 * world RNG here: a roll is a pure function of (match seed, reward token id), so the
 * same event re-processed under retries or concurrency can only ever produce the SAME
 * reward — and the ledger's exact-once claim already guarantees it pays out once.
 *
 * The tables keep the documented AC-09 means as their exact weighted averages
 * (normal 10 xp / 5 sg, elite 30 xp / 25 sg, cache 15 xp / 20 sg): XP is fixed per
 * kind — progression pacing stays deterministic — while Stormglass rolls a bounded
 * band around its documented mean. Changing a table entry is a deliberate,
 * test-visible balance change.
 */
#ifndef STORMBREAK_REWARD_H
#define STORMBREAK_REWARD_H

#include "Define.h"
#include "stormbreak_ledger.h"

#include <array>

namespace Stormbreak::RewardTable
{
// One weighted table row: `weight` copies of this reward among TotalWeight outcomes.
struct Entry
{
    uint32 weight;
    Ledger::Reward reward;
};

// The three production tables. Weighted Stormglass means are exactly the documented
// AC-09 constants: normal (4+2*5+6)/4 = 5, elite (20+2*25+30)/4 = 25, cache
// (15+2*20+25)/4 = 20. XP never rolls.
constexpr std::array<Entry, 3> Normal = {{
    { 1, { 10, 4 } },
    { 2, { 10, 5 } },
    { 1, { 10, 6 } },
}};
constexpr std::array<Entry, 3> Elite = {{
    { 1, { 30, 20 } },
    { 2, { 30, 25 } },
    { 1, { 30, 30 } },
}};
constexpr std::array<Entry, 3> Cache = {{
    { 1, { 15, 15 } },
    { 2, { 15, 20 } },
    { 1, { 15, 25 } },
}};

template <std::size_t N>
constexpr uint32 TotalWeight(std::array<Entry, N> const& table)
{
    uint32 total = 0;
    for (Entry const& entry : table)
        total += entry.weight;
    return total;
}

// Deterministic (seed, token) -> 64-bit mix: the splitmix64 finalizer over the seed
// offset by the token's golden-ratio stride. Fully defined arithmetic (no platform
// RNG), so the same inputs mix identically everywhere — pinned by the golden test.
constexpr uint64 Mix(uint64 seed, uint64 tokenId)
{
    uint64 z = seed + (tokenId + 1) * 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

// The seeded roll: pick one weighted entry of `table` from (seed, tokenId) alone.
template <std::size_t N>
constexpr Ledger::Reward Roll(std::array<Entry, N> const& table, uint64 seed, uint64 tokenId)
{
    uint64 pick = Mix(seed, tokenId) % TotalWeight(table);
    for (Entry const& entry : table)
    {
        if (pick < entry.weight)
            return entry.reward;
        pick -= entry.weight;
    }
    return table[N - 1].reward; // unreachable: pick < TotalWeight by construction
}
}

#endif // STORMBREAK_REWARD_H
