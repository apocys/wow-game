/*
 * MorphDeck unit tests — card registry and text defaults. Pure: no world, no database.
 */

#include "morphdeck_defs.h"
#include "morphdeck_text.h"
#include "gtest/gtest.h"
#include <cstring>
#include <iterator>
#include <set>

using namespace MorphDeck;

TEST(MorphdeckDefs, CardIdsAreOneToTwelveInOrder)
{
    uint32 expected = 1;
    for (CardDef const& def : CARD_DEFS)
    {
        EXPECT_EQ(def.cardId, expected);
        EXPECT_NE(def.name, nullptr);
        EXPECT_GT(std::strlen(def.name), 0u);
        ++expected;
    }

    EXPECT_EQ(expected - 1, DECK_CAPACITY);
}

TEST(MorphdeckDefs, FindCardById)
{
    ASSERT_NE(FindCardById(CARD_PURRLI), nullptr);
    EXPECT_EQ(FindCardById(CARD_PURRLI)->creatureEntry, NPC_PURRLI);
    EXPECT_EQ(FindCardById(CARD_PURRLI)->fragmentId, FRAGMENT_WIND_CURL);
    EXPECT_EQ(FindCardById(0), nullptr);
    EXPECT_EQ(FindCardById(13), nullptr);
}

TEST(MorphdeckDefs, FindCardByCreature)
{
    ASSERT_NE(FindCardByCreature(NPC_PURRLI), nullptr);
    EXPECT_EQ(FindCardByCreature(NPC_PURRLI)->cardId, CARD_PURRLI);

    // Regression guard: eleven cards have creature entry 0 and must never match a kill.
    EXPECT_EQ(FindCardByCreature(0), nullptr);

    // A stock creature (Cat, 6368) and the quest creatures are not cards.
    EXPECT_EQ(FindCardByCreature(6368), nullptr);
    EXPECT_EQ(FindCardByCreature(NPC_THORNBACK), nullptr);
    EXPECT_EQ(FindCardByCreature(NPC_WARDEN), nullptr);
}

TEST(MorphdeckDefs, NonZeroEntriesAndFragmentsAreUnique)
{
    std::set<uint32> entries;
    std::set<uint32> fragments;
    for (CardDef const& def : CARD_DEFS)
    {
        if (def.creatureEntry)
            EXPECT_TRUE(entries.insert(def.creatureEntry).second) << def.name;

        if (def.fragmentId)
            EXPECT_TRUE(fragments.insert(def.fragmentId).second) << def.name;
    }
}

TEST(MorphdeckDefs, CompileTimeLookups)
{
    static_assert(FindCardById(CARD_PURRLI) != nullptr);
    static_assert(FindCardByCreature(0) == nullptr);
    static_assert(FindCardByCreature(NPC_PURRLI)->cardId == CARD_PURRLI);
    SUCCEED();
}

TEST(MorphdeckText, EveryTextHasADefault)
{
    for (Text id : ALL_TEXTS)
        EXPECT_GT(std::strlen(DefaultText(id)), 0u) << "text id " << uint32(id);

    EXPECT_STREQ(DefaultText(Text(9999)), "");
}

TEST(MorphdeckText, PlaceholderArityMatchesCallSites)
{
    struct Expected
    {
        Text id;
        uint32 placeholders;
    };

    // Arity used by the C++ call sites; a mismatch here means a message would lose or misplace a value.
    constexpr Expected expected[] =
    {
        { TEXT_LOGIN, 0 }, { TEXT_BOND_NEW, 4 }, { TEXT_BOND_REPEAT, 1 }, { TEXT_STATUS, 5 },
        { TEXT_NOT_LOADED, 0 }, { TEXT_GRANT_OK, 2 }, { TEXT_GRANT_ALREADY, 2 }, { TEXT_RESET_OK, 1 },
        { TEXT_CHAR_NOT_FOUND, 1 }, { TEXT_USAGE_NAME, 0 }, { TEXT_DISABLED, 0 },
        { TEXT_ENERGY_LOW, 2 }, { TEXT_ENERGY_SPENT, 2 }, { TEXT_ITEM_GIVEN, 0 }, { TEXT_BAGS_FULL, 0 },
        { TEXT_GOSSIP_DECK, 0 }, { TEXT_GOSSIP_REISSUE, 0 }, { TEXT_GOSSIP_BACK, 0 },
        { TEXT_DECK_HEADER, 4 }, { TEXT_DECK_OWNED, 3 }, { TEXT_DECK_UNKNOWN, 1 },
    };

    static_assert(std::size(expected) == std::size(ALL_TEXTS));

    for (Expected const& e : expected)
        EXPECT_EQ(CountPlaceholders(DefaultText(e.id)), e.placeholders) << "text id " << uint32(e.id);
}
