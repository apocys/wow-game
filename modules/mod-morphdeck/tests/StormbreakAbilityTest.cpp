/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "stormbreak_ability.h"
#include "stormbreak_loadout.h"
#include "stormbreak_protocol.h"
#include "gtest/gtest.h"

#include <algorithm>

using namespace Stormbreak;
using Loadout::Ability;

// --- U1: per-family cooldowns; Gale Arc's 5 s authority relocated, value-identical ---

TEST(StormbreakAbility, CooldownMsPerFamily)
{
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::GaleArc), 5000u);
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::EmberBloom), 7000u);
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::Dewguard), 10000u);  // C11: ten-second cooldown
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::Rootsnare), 8000u);  // C11: eight-second cooldown
    EXPECT_EQ(AbilitySpec::DewguardCooldownMs, 10000u);
    EXPECT_EQ(AbilitySpec::RootsnareCooldownMs, 8000u);
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::Dewguard), AbilitySpec::DewguardCooldownMs);
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::Rootsnare), AbilitySpec::RootsnareCooldownMs);
    // The relocated Gale Arc authority must match the shipped 5 s literal exactly.
    EXPECT_EQ(AbilitySpec::GaleArcCooldownMs, 5000u);
    EXPECT_EQ(AbilitySpec::CooldownMs(Ability::GaleArc), AbilitySpec::GaleArcCooldownMs);
}

// --- U2: Ember burst rank table — {18,22,26}, monotonic, ~+20%/rank ---

TEST(StormbreakAbility, EmberBurstRankTable)
{
    EXPECT_EQ(AbilitySpec::EmberBurstForRank(1), 18u);
    EXPECT_EQ(AbilitySpec::EmberBurstForRank(2), 22u);
    EXPECT_EQ(AbilitySpec::EmberBurstForRank(3), 26u);
    // Strictly increasing with rank (primary numeric effect scales up).
    EXPECT_LT(AbilitySpec::EmberBurstForRank(1), AbilitySpec::EmberBurstForRank(2));
    EXPECT_LT(AbilitySpec::EmberBurstForRank(2), AbilitySpec::EmberBurstForRank(3));
    // round(18 * 1.2^(n-1)) → 18, 21.6→22, 25.92→26.
    EXPECT_EQ(AbilitySpec::EmberBloomBurstByRank[0], 18u);
    EXPECT_EQ(AbilitySpec::EmberBloomBurstByRank[2], 26u);
}

// --- U3: the pure off-cooldown gate the runtime and tests share ---

TEST(StormbreakAbility, OffCooldownBoundary)
{
    EXPECT_FALSE(AbilitySpec::OffCooldown(6999, 7000)); // one ms short — still on cooldown
    EXPECT_TRUE(AbilitySpec::OffCooldown(7000, 7000));  // exactly ready
    EXPECT_TRUE(AbilitySpec::OffCooldown(7001, 7000));
    EXPECT_FALSE(AbilitySpec::OffCooldown(0, 5000));    // just cast
    EXPECT_TRUE(AbilitySpec::OffCooldown(5000, 5000));  // Gale Arc ready at 5 s
}

// --- U4: CooldownIndex maps the non-None families onto the 4-slot timestamp array ---

TEST(StormbreakAbility, CooldownIndexMapping)
{
    EXPECT_EQ(AbilitySpec::CooldownIndex(Ability::GaleArc), 0u);
    EXPECT_EQ(AbilitySpec::CooldownIndex(Ability::EmberBloom), 1u);
    EXPECT_EQ(AbilitySpec::CooldownIndex(Ability::Dewguard), 2u);
    EXPECT_EQ(AbilitySpec::CooldownIndex(Ability::Rootsnare), 3u);
}

// --- U5: burn totals and cadence match AC-07; radius bounded inside the initial storm ---

TEST(StormbreakAbility, BurnTotalsMatchAc07)
{
    EXPECT_EQ(AbilitySpec::EmberBloomBurnPerTick * AbilitySpec::EmberBloomBurnTicks, 12u); // 4×3
    EXPECT_EQ(AbilitySpec::EmberBloomBurnTickMs, 1000u);                                   // 1 s cadence
    EXPECT_EQ(AbilitySpec::EmberBloomBurnTicks, 3u);                                       // three seconds
    EXPECT_LT(AbilitySpec::EmberBloomRadius, 30.0f); // bounded inside the 30 f initial storm radius
    EXPECT_GT(AbilitySpec::EmberBloomRadius, 0.0f);
}

// --- U6: Ember into the second slot ranks up (C9 slot-1 rank-up nonblocker) ---

TEST(StormbreakAbility, EmberIntoSecondSlotRanksUp)
{
    Loadout::Board board;
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::GaleArc), Loadout::ShardResult::Equipped);    // slot 0
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::EmberBloom), Loadout::ShardResult::Equipped);  // slot 1 r1
    EXPECT_EQ(Loadout::SlotAt(board, 1).ability, Ability::EmberBloom);
    EXPECT_EQ(Loadout::SlotAt(board, 1).rank, 1u);
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::EmberBloom), Loadout::ShardResult::RankedUp);  // slot 1 r2
    EXPECT_EQ(Loadout::SlotAt(board, 1).rank, 2u);
    EXPECT_EQ(Loadout::SlotAt(board, 0).ability, Ability::GaleArc); // slot 0 untouched by the rank-up
}

// --- U7: a full board replaces the weakest slot, sparing the strong Gale Arc slot ---

TEST(StormbreakAbility, EmberReplacesWeakestNotGaleArc)
{
    Loadout::Board board;
    Loadout::ApplyShard(board, Ability::GaleArc);    // slot 0 -> r1
    Loadout::ApplyShard(board, Ability::GaleArc);    // slot 0 -> r2
    Loadout::ApplyShard(board, Ability::GaleArc);    // slot 0 -> r3
    Loadout::ApplyShard(board, Ability::EmberBloom); // slot 1 -> r1

    // Board full; the weakest slot (Ember r1 at slot 1) is overwritten, Gale Arc r3 spared.
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::Dewguard), Loadout::ShardResult::Replaced);
    EXPECT_EQ(Loadout::SlotAt(board, 0).ability, Ability::GaleArc);
    EXPECT_EQ(Loadout::SlotAt(board, 0).rank, Loadout::RankCap);
    EXPECT_EQ(Loadout::SlotAt(board, 1).ability, Ability::Dewguard);
    EXPECT_EQ(Loadout::SlotAt(board, 1).rank, 1u);
}

// --- U8: Dewguard absorb rank table — {30,36,43}, monotonic, ~+20%/rank; flat 4 s window ---

TEST(StormbreakAbility, DewguardAbsorbRankTable)
{
    EXPECT_EQ(AbilitySpec::DewguardAbsorbForRank(1), 30u);
    EXPECT_EQ(AbilitySpec::DewguardAbsorbForRank(2), 36u);
    EXPECT_EQ(AbilitySpec::DewguardAbsorbForRank(3), 43u);
    // Strictly increasing with rank (absorb magnitude is Dewguard's primary numeric effect).
    EXPECT_LT(AbilitySpec::DewguardAbsorbForRank(1), AbilitySpec::DewguardAbsorbForRank(2));
    EXPECT_LT(AbilitySpec::DewguardAbsorbForRank(2), AbilitySpec::DewguardAbsorbForRank(3));
    // round(30 * 1.2^(n-1)) → 30, 36, 43.2→43.
    EXPECT_EQ(AbilitySpec::DewguardAbsorbByRank[0], 30u);
    EXPECT_EQ(AbilitySpec::DewguardAbsorbByRank[2], 43u);
    EXPECT_EQ(AbilitySpec::DewguardDurationMs, 4000u); // flat AC-07 four-second window
}

// --- U9: Rootsnare duration rank table — {2500,3000,3600}, monotonic; flat dmg/slow/radius ---

TEST(StormbreakAbility, RootsnareDurationRankTable)
{
    EXPECT_EQ(AbilitySpec::RootsnareDurationForRank(1), 2500u);
    EXPECT_EQ(AbilitySpec::RootsnareDurationForRank(2), 3000u);
    EXPECT_EQ(AbilitySpec::RootsnareDurationForRank(3), 3600u);
    // Strictly increasing with rank (duration is Rootsnare's primary numeric effect).
    EXPECT_LT(AbilitySpec::RootsnareDurationForRank(1), AbilitySpec::RootsnareDurationForRank(2));
    EXPECT_LT(AbilitySpec::RootsnareDurationForRank(2), AbilitySpec::RootsnareDurationForRank(3));
    EXPECT_EQ(AbilitySpec::RootsnareDamage, 10u);                 // flat 10 damage (level-scaled at runtime)
    EXPECT_FLOAT_EQ(AbilitySpec::RootsnareSlowRate, 0.55f);       // 45% slow -> 55% run speed
    EXPECT_GT(AbilitySpec::RootsnareRadius, 0.0f);                // bounded radius, inside the 30 f storm
    EXPECT_LT(AbilitySpec::RootsnareRadius, 30.0f);
}

// --- U10: pure shield-before-HP arithmetic shared by the OnDamage hook and this test ---

TEST(StormbreakAbility, ShieldAbsorbArithmetic)
{
    EXPECT_EQ(AbilitySpec::AbsorbAmount(10, 30), 10u); // incoming < shield -> soak the whole hit
    EXPECT_EQ(AbilitySpec::AbsorbAmount(50, 30), 30u); // incoming > shield -> soak the full pool only
    EXPECT_EQ(AbilitySpec::AbsorbAmount(30, 30), 30u); // exact -> soak all
    EXPECT_EQ(AbilitySpec::AbsorbAmount(9, 0), 0u);    // no shield -> soak nothing

    // Running depletion of a 30-shield by 12-damage hits, matching hand math.
    uint32 shield = 30;
    uint32 absorbed = AbilitySpec::AbsorbAmount(12, shield);
    EXPECT_EQ(absorbed, 12u);
    shield -= absorbed;
    EXPECT_EQ(shield, 18u);
    absorbed = AbilitySpec::AbsorbAmount(12, shield);
    EXPECT_EQ(absorbed, 12u);
    shield -= absorbed;
    EXPECT_EQ(shield, 6u);
    absorbed = AbilitySpec::AbsorbAmount(12, shield);
    EXPECT_EQ(absorbed, 6u); // only 6 left -> soak 6, hit spills 6 to HP
    shield -= absorbed;
    EXPECT_EQ(shield, 0u);
    EXPECT_EQ(AbilitySpec::AbsorbAmount(12, shield), 0u); // pool empty -> next hit lands in full
}

// --- U11: each effect fits strictly inside its cooldown, so a single expiry closure is sound ---

TEST(StormbreakAbility, EffectFitsInsideCooldown)
{
    // The player can never re-shield/re-snare while a prior effect is live, so a single
    // generation-guarded expiry/restore closure needs no per-cast sequence token.
    EXPECT_GT(AbilitySpec::DewguardCooldownMs, AbilitySpec::DewguardDurationMs);
    EXPECT_GT(AbilitySpec::RootsnareCooldownMs, AbilitySpec::RootsnareDurationForRank(Loadout::RankCap));
}

// --- U12: the two new families flow through ApplyShard (equip, rank-up, weakest-slot replace) ---

TEST(StormbreakAbility, RootAndDewRankUpInSecondSlot)
{
    Loadout::Board board;
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::GaleArc), Loadout::ShardResult::Equipped);   // slot 0 r1
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::Dewguard), Loadout::ShardResult::Equipped);  // slot 1 r1
    EXPECT_EQ(Loadout::SlotAt(board, 1).ability, Ability::Dewguard);
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::Dewguard), Loadout::ShardResult::RankedUp);  // slot 1 r2
    EXPECT_EQ(Loadout::SlotAt(board, 1).rank, 2u);

    // Board full (GaleArc r1 @ slot0, Dewguard r2 @ slot1); Rootsnare overwrites the weakest by
    // rank — GaleArc r1 at slot 0 — sparing the higher-rank Dewguard slot.
    EXPECT_EQ(Loadout::ApplyShard(board, Ability::Rootsnare), Loadout::ShardResult::Replaced);
    EXPECT_EQ(Loadout::SlotAt(board, 0).ability, Ability::Rootsnare);
    EXPECT_EQ(Loadout::SlotAt(board, 0).rank, 1u);
    EXPECT_EQ(Loadout::SlotAt(board, 1).ability, Ability::Dewguard);
    EXPECT_EQ(Loadout::SlotAt(board, 1).rank, 2u);
}

// --- U13: the versioned protocol contract — one source of truth, pinned wire vocabulary (C12) ---

TEST(StormbreakAbility, ProtocolVersionContract)
{
    // Single source of truth for the SBREC wire version and the (free) ability cost. A change
    // to either is a deliberate compatibility break that must update this assertion in lockstep.
    EXPECT_EQ(Protocol::ProtocolVersion, 1u);
    EXPECT_EQ(Protocol::AbilityCostStormglass, 0u);

    auto contains = [](std::string_view phase)
    {
        return std::find(Protocol::RecordPhases.begin(), Protocol::RecordPhases.end(), phase)
            != Protocol::RecordPhases.end();
    };

    // The new C12 handshake plus the ability record phases must be part of the pinned vocabulary.
    EXPECT_TRUE(contains("HELLO"));
    EXPECT_TRUE(contains("EMBER"));
    EXPECT_TRUE(contains("DEW"));
    EXPECT_TRUE(contains("ROOT"));

    // Full wire surface pinned both ways: every emitted tag is present and the array holds exactly
    // these — so an added/removed/renamed record phase forces a conscious update here. C18 adds
    // the POPULATION census (AC-08) and the AIDODGE/AIDISENGAGE/AISTUCK observations (AC-10);
    // C19 adds the storm-production trio BREAK/AISTORM/AIESCAPE (AC-11); C20 adds the
    // match-resolution pair ELIM (a contestant's exactly-once elimination with placement)
    // and RESULT (the settled placement/eliminations/kills/Stormglass/survival summary) (AC-04);
    // P1.4 stage 2B adds ROSTER (match id + own slot + full slot->kind:name layout at match start).
    static constexpr std::array<std::string_view, 29> expected = {{
        "HELLO", "LOADOUT", "RANKUP", "FIGHT", "SHRINK", "EMBER", "BURN", "DEW", "DEWEND",
        "ROOT", "ROOTEND", "ABSORB", "KILL", "CACHE", "MOTE", "LEVELUP", "VICTORY", "DEFEAT",
        "FORFEIT", "POPULATION", "AIDODGE", "AIDISENGAGE", "AISTUCK", "BREAK", "AISTORM", "AIESCAPE",
        "ELIM", "RESULT", "ROSTER"
    }};
    EXPECT_EQ(Protocol::RecordPhases.size(), expected.size());
    for (std::string_view phase : expected)
        EXPECT_TRUE(contains(phase)) << "missing wire phase: " << phase;
}

// --- U26: the canonical rival roster — exactly five slots, each with its own name (AC-04/AC-10, C22) ---

TEST(StormbreakAbility, RivalNamesRosterContract)
{
    // One canonical name per rival ledger slot (1..5), pinned by name so a roster change is a
    // conscious design change. The runtime summon loop names each rival from this same table.
    static constexpr std::array<std::string_view, 5> expected = {{
        "Brin", "Cinder", "Luma", "Moss", "Vale"
    }};
    ASSERT_EQ(Protocol::RivalNames.size(), expected.size());
    for (size_t i = 0; i < expected.size(); ++i)
        EXPECT_EQ(Protocol::RivalNames[i], expected[i]) << "slot " << (i + 1);

    // All five names are distinct and non-empty — "five named AI slots" can never collapse
    // into duplicates without failing here.
    for (size_t i = 0; i < Protocol::RivalNames.size(); ++i)
    {
        EXPECT_FALSE(Protocol::RivalNames[i].empty());
        for (size_t j = i + 1; j < Protocol::RivalNames.size(); ++j)
            EXPECT_NE(Protocol::RivalNames[i], Protocol::RivalNames[j]);
    }
}

// --- U27: per-slot roster template entries — one creature template per canonical name (AC-10, C23) ---

TEST(StormbreakAbility, RivalEntriesRosterContract)
{
    // One template entry per rival slot, pinned by value so an entry change is a conscious
    // design change: slot 1 keeps the phase-A entry 900100 ('Brin'); the C23 roster SQL adds
    // 900107..900110 for Cinder/Luma/Moss/Vale. The runtime summons RivalEntries[i] and names
    // it RivalNames[i], so the two rosters must stay index-paired.
    static constexpr std::array<uint32, 5> expected = {{ 900100, 900107, 900108, 900109, 900110 }};
    ASSERT_EQ(Protocol::RivalEntries.size(), expected.size());
    ASSERT_EQ(Protocol::RivalEntries.size(), Protocol::RivalNames.size());
    for (size_t i = 0; i < expected.size(); ++i)
        EXPECT_EQ(Protocol::RivalEntries[i], expected[i]) << "slot " << (i + 1);

    // All five entries are distinct — the client's per-entry name cache can only show five
    // different names if no two slots share a template.
    for (size_t i = 0; i < Protocol::RivalEntries.size(); ++i)
        for (size_t j = i + 1; j < Protocol::RivalEntries.size(); ++j)
            EXPECT_NE(Protocol::RivalEntries[i], Protocol::RivalEntries[j]);
}

// --- U14: pure remaining-cooldown math, and its invariant with the OffCooldown boolean gate (C12) ---

TEST(StormbreakAbility, CooldownRemainingMs)
{
    // Boundary math: full at t=0, one ms left just short, zero exactly at and past the cooldown.
    EXPECT_EQ(Protocol::CooldownRemainingMs(0, 5000), 5000u);
    EXPECT_EQ(Protocol::CooldownRemainingMs(4999, 5000), 1u);
    EXPECT_EQ(Protocol::CooldownRemainingMs(5000, 5000), 0u);
    EXPECT_EQ(Protocol::CooldownRemainingMs(6000, 5000), 0u);

    // The HUD countdown and the off-cooldown gate must agree: an ability is ready exactly when
    // the remaining time is zero. Check the invariant across every family cooldown and a spread
    // of elapsed values that straddle each boundary.
    constexpr std::array<uint32, 4> cooldowns = {{
        AbilitySpec::CooldownMs(Ability::GaleArc),    // 5000
        AbilitySpec::CooldownMs(Ability::EmberBloom),  // 7000
        AbilitySpec::CooldownMs(Ability::Dewguard),    // 10000
        AbilitySpec::CooldownMs(Ability::Rootsnare)    // 8000
    }};
    for (uint32 cooldown : cooldowns)
        for (uint32 elapsed : { 0u, cooldown - 1, cooldown, cooldown + 1, cooldown * 2 })
            EXPECT_EQ(AbilitySpec::OffCooldown(elapsed, cooldown),
                Protocol::CooldownRemainingMs(elapsed, cooldown) == 0u);
}

// --- U15: the rival AI's pure cast selection — lowest-index equipped, off-cooldown slot (C13) ---

TEST(StormbreakAbility, RivalChooseCastSlot)
{
    // A fresh (epoch) elapsed vector: everything reads as "long past its cooldown" so any equipped
    // slot is ready. A large elapsed value stands in for "never cast / fully off cooldown".
    constexpr uint32 ready = 1'000'000u;
    constexpr std::array<uint32, 4> allReady = {{ ready, ready, ready, ready }};

    // Empty board: nothing to cast.
    Loadout::Board empty;
    EXPECT_EQ(Protocol::ChooseCastSlot(empty, allReady), Protocol::NoCastSlot);
    EXPECT_EQ(Protocol::NoCastSlot, Loadout::SlotCount);

    // A bot seeded exactly as StartMatch seeds it: Rootsnare slot 0, Ember Bloom slot 1 — both ready.
    Loadout::Board board;
    Loadout::ApplyShard(board, Ability::Rootsnare);   // slot 0
    Loadout::ApplyShard(board, Ability::EmberBloom);   // slot 1
    // Both ready -> the lowest-index equipped slot wins (choice-free, like ApplyShard).
    EXPECT_EQ(Protocol::ChooseCastSlot(board, allReady), 0u);

    // Slot 0 (Rootsnare, idx 3) just cast and is on cooldown; slot 1 (Ember, idx 1) is still ready.
    std::array<uint32, 4> elapsed = allReady;
    elapsed[AbilitySpec::CooldownIndex(Ability::Rootsnare)] = 0u; // just cast -> on cooldown
    EXPECT_EQ(Protocol::ChooseCastSlot(board, elapsed), 1u);

    // Both families on cooldown -> nothing ready.
    elapsed[AbilitySpec::CooldownIndex(Ability::EmberBloom)] = 0u;
    EXPECT_EQ(Protocol::ChooseCastSlot(board, elapsed), Protocol::NoCastSlot);

    // Exactly at each family's cooldown boundary the slot is ready again (shares OffCooldown's gate).
    elapsed[AbilitySpec::CooldownIndex(Ability::Rootsnare)] = AbilitySpec::CooldownMs(Ability::Rootsnare);
    elapsed[AbilitySpec::CooldownIndex(Ability::EmberBloom)] = AbilitySpec::CooldownMs(Ability::EmberBloom);
    EXPECT_EQ(Protocol::ChooseCastSlot(board, elapsed), 0u); // Rootsnare (slot 0) ready first by index
}

// --- U16: AI/player cast parity — the AI's readiness rule IS the player's per-family cooldown gate (C13) ---

TEST(StormbreakAbility, RivalCastParityWithPlayerGate)
{
    // Parity invariant: for every family and a spread of elapsed times straddling its cooldown, the AI's
    // per-slot readiness (ChooseCastSlot on a single-family board) agrees exactly with the player's
    // OffCooldown gate. The AI can never cast an ability the player's own gate would still reject.
    constexpr std::array<Ability, 4> families = {{
        Ability::GaleArc, Ability::EmberBloom, Ability::Dewguard, Ability::Rootsnare
    }};
    for (Ability family : families)
    {
        Loadout::Board board;
        ASSERT_EQ(Loadout::ApplyShard(board, family), Loadout::ShardResult::Equipped); // family in slot 0
        uint32 const idx = AbilitySpec::CooldownIndex(family);
        uint32 const cooldown = AbilitySpec::CooldownMs(family);
        for (uint32 e : { 0u, cooldown - 1, cooldown, cooldown + 1, cooldown * 2 })
        {
            std::array<uint32, 4> elapsed = {{ 0u, 0u, 0u, 0u }};
            elapsed[idx] = e;
            bool const aiWouldCast = Protocol::ChooseCastSlot(board, elapsed) == 0u;
            EXPECT_EQ(aiWouldCast, AbilitySpec::OffCooldown(e, cooldown))
                << "family idx " << idx << " elapsed " << e;
        }
    }
}

// --- U17: teardown run-speed policy — every match teardown restores NormalRunSpeed unconditionally (C13) ---

TEST(StormbreakAbility, TeardownRestoresNormalRunSpeedUnconditionally)
{
    // A Rootsnare drives its victim's MOVE_RUN to RootsnareSlowRate; once rivals cast through the shared
    // C13 seam the victim can be the player. The deferred RootsnareRestoreTick only writes the baseline
    // back while its session is still current and the match has not ended (GuardedRestoreWouldFire), so a
    // snare live at teardown (match end, replay, .stormbreak leave, logout, reconnect eject) is never
    // undone by the closure alone. The teardown policy is therefore UNCONDITIONAL.

    // The baseline is the true normal run speed, and the snare is strictly below it — so a stranded snare
    // is observable and the restore target genuinely differs from the slow it undoes (not a no-op policy).
    EXPECT_FLOAT_EQ(AbilitySpec::NormalRunSpeed, 1.0f);
    EXPECT_LT(AbilitySpec::RootsnareSlowRate, AbilitySpec::NormalRunSpeed);
    EXPECT_NE(AbilitySpec::RunSpeedAfterTeardown(), AbilitySpec::RootsnareSlowRate);

    // The teardown target is always the baseline, regardless of the session/generation state the deferred
    // closure gates on. Crucially, in every state where the guarded restore would NOT fire — the exact
    // states teardown creates (match ended, or session no longer current) — the policy still restores the
    // baseline. This is the invariant the bug violated: teardown must not gate speed restore on the guard.
    for (bool sessionCurrent : { false, true })
    {
        for (bool matchEnded : { false, true })
        {
            EXPECT_FLOAT_EQ(AbilitySpec::RunSpeedAfterTeardown(), AbilitySpec::NormalRunSpeed)
                << "sessionCurrent=" << sessionCurrent << " matchEnded=" << matchEnded;
            bool const guardedWouldFire = AbilitySpec::GuardedRestoreWouldFire(sessionCurrent, matchEnded);
            EXPECT_EQ(guardedWouldFire, sessionCurrent && !matchEnded);
            // Where the deferred closure would NOT restore, the teardown policy is the ONLY thing that can.
            if (!guardedWouldFire)
                EXPECT_FLOAT_EQ(AbilitySpec::RunSpeedAfterTeardown(), AbilitySpec::NormalRunSpeed);
        }
    }
}

// --- U18: the rival disengage-to-heal threshold (Phase E C18, AC-10) ---

TEST(StormbreakAbility, RivalDisengageThreshold)
{
    // The pinned decision constants: disengage strictly below 35% of max health, scanned at a
    // bounded cadence (never every tick).
    EXPECT_EQ(Protocol::DisengageHealthPct, 35u);
    EXPECT_EQ(Protocol::AiRecoveryScanIntervalMs, 3000u);

    // Boundary: exactly at the threshold is NOT below it — a bot at 35/100 keeps fighting.
    EXPECT_FALSE(Protocol::ShouldDisengage(35, 100));
    EXPECT_TRUE(Protocol::ShouldDisengage(34, 100));
    EXPECT_FALSE(Protocol::ShouldDisengage(100, 100));
    EXPECT_TRUE(Protocol::ShouldDisengage(1, 100));

    // Degenerate max health never disengages (a zero-max unit is not a healable fighter).
    EXPECT_FALSE(Protocol::ShouldDisengage(0, 0));

    // Realistic live rival pool (level-80 summon, tens of thousands of health): the 64-bit
    // products keep the comparison exact on both sides of the threshold.
    EXPECT_TRUE(Protocol::ShouldDisengage(12999, 37143));   // 34.99% — below
    EXPECT_FALSE(Protocol::ShouldDisengage(13001, 37143));  // 35.005% — not below
}

// --- U19: the rival stuck-chase detection predicate (Phase E C18, AC-10) ---

TEST(StormbreakAbility, RivalStuckChaseDetection)
{
    // The pinned geometry: less than 1 yd of progress per scan while the victim is beyond
    // 5 yd reach means the chase is wedged.
    EXPECT_FLOAT_EQ(Protocol::StuckMinProgress, 1.0f);
    EXPECT_FLOAT_EQ(Protocol::StuckVictimReach, 5.0f);

    // Wedged: barely moved AND the victim is out of reach.
    EXPECT_TRUE(Protocol::IsStuckChase(0.0f, 10.0f));
    EXPECT_TRUE(Protocol::IsStuckChase(0.81f, 5.1f));    // 0.9 yd of progress, victim just out of reach

    // Progressing: covered at least the minimum since the last scan — never "stuck".
    EXPECT_FALSE(Protocol::IsStuckChase(1.0f, 10.0f));   // exactly 1 yd (squared) is progress
    EXPECT_FALSE(Protocol::IsStuckChase(25.0f, 10.0f));

    // In reach: a stationary bot next to its victim is meleeing — correct, not stuck.
    EXPECT_FALSE(Protocol::IsStuckChase(0.0f, 5.0f));    // exactly at reach is not beyond it
    EXPECT_FALSE(Protocol::IsStuckChase(0.0f, 2.0f));
}
