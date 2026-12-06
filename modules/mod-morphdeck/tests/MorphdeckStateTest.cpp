/*
 * MorphDeck: in-memory load/reset state transitions (morphdeck_mgr.h MergeLoadResult / ApplyReset).
 */

#include "morphdeck_mgr.h"
#include "gtest/gtest.h"

using namespace MorphDeck;

namespace
{
    DB::Snapshot OldSnapshot()
    {
        DB::Snapshot snapshot;
        snapshot.valid = true;
        snapshot.hasState = true;
        snapshot.energy = 30;
        snapshot.energyTs = 1000;
        snapshot.cards = { CARD_PURRLI };
        snapshot.fragments = { { FRAGMENT_WIND_CURL, 2 } };
        return snapshot;
    }
}

TEST(MorphdeckState, LoadPopulatesAndMarksLoaded)
{
    PlayerData data;
    uint32 const token = data.loadToken;

    EXPECT_EQ(MergeLoadResult(data, token, OldSnapshot()), LoadOutcome::Applied);
    EXPECT_TRUE(data.loaded);
    EXPECT_EQ(data.cards.count(CARD_PURRLI), 1u);
    EXPECT_EQ(data.fragments[FRAGMENT_WIND_CURL], 2u);
    EXPECT_EQ(data.energy, 30u);
    EXPECT_EQ(data.energyTs, 1000u);
}

TEST(MorphdeckState, LoadKeepsGrantMadeBeforeItCompleted)
{
    PlayerData data;
    uint32 const token = data.loadToken;
    data.cards.insert(CARD_PURRLI);
    data.fragments[FRAGMENT_WIND_CURL] = 1;
    data.energy = 65;
    data.energyTs = 2000;

    DB::Snapshot empty;
    empty.valid = true;
    empty.hasState = true;
    empty.energy = 100;

    EXPECT_EQ(MergeLoadResult(data, token, empty), LoadOutcome::Applied);
    EXPECT_EQ(data.cards.count(CARD_PURRLI), 1u);
    EXPECT_EQ(data.fragments[FRAGMENT_WIND_CURL], 1u);
    EXPECT_EQ(data.energy, 65u);     // a spend after login wins over the stale stored value
    EXPECT_EQ(data.energyTs, 2000u);
}

// Regression (Astra review): a load issued at login whose result is delivered after an online reset must not
// resurrect the old deck or energy.
TEST(MorphdeckState, StaleLoadAfterResetIsDropped)
{
    PlayerData data;
    data.loadRequested = true;
    uint32 const token = data.loadToken;   // captured when the login query was issued

    ApplyReset(data);
    EXPECT_TRUE(data.loaded);
    EXPECT_TRUE(data.loadRequested);

    EXPECT_EQ(MergeLoadResult(data, token, OldSnapshot()), LoadOutcome::Stale);
    EXPECT_TRUE(data.cards.empty());
    EXPECT_TRUE(data.fragments.empty());
    EXPECT_EQ(data.energyTs, 0u);           // 0 = full energy
    EXPECT_TRUE(data.loaded);
}

TEST(MorphdeckState, GrantAfterResetSurvivesStaleLoad)
{
    PlayerData data;
    uint32 const token = data.loadToken;

    ApplyReset(data);
    data.cards.insert(CARD_PURRLI);         // GM re-grant right after the reset

    EXPECT_EQ(MergeLoadResult(data, token, OldSnapshot()), LoadOutcome::Stale);
    EXPECT_EQ(data.cards.count(CARD_PURRLI), 1u);
    EXPECT_TRUE(data.fragments.empty());
}

// Regression (Astra review 3): the core returns the same null result for a failed read as for zero rows. A read
// without the marker row must not become an empty, loaded deck; the next entry point retries.
TEST(MorphdeckState, FailedReadIsNotAnEmptyDeck)
{
    PlayerData data;
    data.loadRequested = true;
    uint32 const token = data.loadToken;

    DB::Snapshot failed;   // valid == false: no marker row
    EXPECT_EQ(MergeLoadResult(data, token, failed), LoadOutcome::Failed);
    EXPECT_FALSE(data.loaded);
    EXPECT_FALSE(data.loadRequested);
}

// Regression (Astra review 3): online `grant -> reset -> grant` where the first write fails. The failure no longer
// erases cards from memory; it resyncs from a read queued behind all three writes, so memory ends up equal to the
// database (card owned, from the last grant).
TEST(MorphdeckState, ResyncAfterFailedWriteReflectsDatabase)
{
    PlayerData data;
    data.loadRequested = true;
    data.loaded = true;
    data.cards.insert(CARD_PURRLI);        // state after the third command (grant) was applied in memory
    data.fragments[FRAGMENT_WIND_CURL] = 1;
    uint32 const staleToken = data.loadToken;

    BeginResync(data);
    EXPECT_FALSE(data.loaded);
    EXPECT_FALSE(data.loadRequested);
    EXPECT_TRUE(data.cards.empty());
    uint32 const resyncToken = data.loadToken;
    EXPECT_NE(resyncToken, staleToken);

    DB::Snapshot database;                  // what actually committed: reset, then the last grant
    database.valid = true;
    database.hasState = true;
    database.energy = 100;
    database.cards = { CARD_PURRLI };
    database.fragments = { { FRAGMENT_WIND_CURL, 1 } };

    EXPECT_EQ(MergeLoadResult(data, staleToken, OldSnapshot()), LoadOutcome::Stale);
    EXPECT_EQ(MergeLoadResult(data, resyncToken, database), LoadOutcome::Applied);
    EXPECT_TRUE(data.loaded);
    EXPECT_EQ(data.cards.count(CARD_PURRLI), 1u);
    EXPECT_EQ(data.fragments[FRAGMENT_WIND_CURL], 1u);
}

// A failed reset resyncs too: the database kept the card, so memory gets it back (and the load callback re-issues
// the Wind Curl item).
TEST(MorphdeckState, ResyncAfterFailedResetRestoresOwnership)
{
    PlayerData data;
    data.loadRequested = true;
    ApplyReset(data);                       // reset applied in memory, its write failed
    BeginResync(data);
    uint32 const token = data.loadToken;

    EXPECT_EQ(MergeLoadResult(data, token, OldSnapshot()), LoadOutcome::Applied);
    EXPECT_EQ(data.cards.count(CARD_PURRLI), 1u);
    EXPECT_EQ(data.fragments[FRAGMENT_WIND_CURL], 2u);
    EXPECT_EQ(data.energy, 30u);
}

namespace
{
    CardDef const& Purrli()
    {
        return *FindCardById(CARD_PURRLI);
    }

    DB::Snapshot GrantedSnapshot()
    {
        DB::Snapshot snapshot;
        snapshot.valid = true;
        snapshot.hasState = true;
        snapshot.energy = 100;
        snapshot.cards = { CARD_PURRLI };
        snapshot.fragments = { { FRAGMENT_WIND_CURL, 1 } };
        return snapshot;
    }
}

TEST(MorphdeckState, GrantConfirmedRequiresEveryRow)
{
    EXPECT_TRUE(GrantConfirmed(GrantedSnapshot(), Purrli()));

    DB::Snapshot failedRead = GrantedSnapshot();
    failedRead.valid = false;
    EXPECT_FALSE(GrantConfirmed(failedRead, Purrli()));

    // Reconnect mid-transaction: the state insert rolled back, the retried card insert autocommitted.
    DB::Snapshot noState = GrantedSnapshot();
    noState.hasState = false;
    EXPECT_FALSE(GrantConfirmed(noState, Purrli()));

    DB::Snapshot noCard = GrantedSnapshot();
    noCard.cards.clear();
    EXPECT_FALSE(GrantConfirmed(noCard, Purrli()));

    DB::Snapshot noFragment = GrantedSnapshot();
    noFragment.fragments.clear();
    EXPECT_FALSE(GrantConfirmed(noFragment, Purrli()));

    DB::Snapshot zeroFragment = GrantedSnapshot();
    zeroFragment.fragments[FRAGMENT_WIND_CURL] = 0;
    EXPECT_FALSE(GrantConfirmed(zeroFragment, Purrli()));
}

TEST(MorphdeckState, ResetConfirmedRequiresWrittenValues)
{
    DB::Snapshot reset;
    reset.valid = true;
    reset.hasState = true;
    reset.energy = 100;
    reset.energyTs = 0;
    EXPECT_TRUE(ResetConfirmed(reset));

    DB::Snapshot failedRead = reset;
    failedRead.valid = false;
    EXPECT_FALSE(ResetConfirmed(failedRead));

    DB::Snapshot noState = reset;
    noState.hasState = false;
    EXPECT_FALSE(ResetConfirmed(noState));

    DB::Snapshot staleEnergy = reset;
    staleEnergy.energy = 30;
    staleEnergy.energyTs = 1000;
    EXPECT_FALSE(ResetConfirmed(staleEnergy));

    EXPECT_FALSE(ResetConfirmed(GrantedSnapshot()));
}
