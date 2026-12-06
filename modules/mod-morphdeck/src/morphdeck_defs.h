/*
 * MorphDeck AzerothCore module — static IDs and the first-biome card registry.
 *
 * Every ID used by the module lives here and nowhere else in C++.
 * The authoritative registry is docs/prod-readiness/SPEC-00-conventions-and-ids.md §2.
 * This header is pure (no world/DB dependency) so unit tests can include it.
 */

#ifndef MORPHDECK_DEFS_H
#define MORPHDECK_DEFS_H

#include "Define.h"

namespace MorphDeck
{
    constexpr uint32 DECK_CAPACITY = 12;

    enum CardId : uint32
    {
        CARD_PURRLI   = 1,
        CARD_FAYLIX   = 2,
        CARD_BUNBELLE = 3,
        CARD_HOOTOR   = 4,
        CARD_DEWFAWN  = 5,
        CARD_PANDYRE  = 6,
        CARD_LUMOTH   = 7,
        CARD_BATLUME  = 8,
        CARD_GOATTOP  = 9,
        CARD_CHEETIKI = 10,
        CARD_BEEZU    = 11,
        CARD_HUMMIBY  = 12
    };

    // World content (module SQL under data/sql/db-world).
    constexpr uint32 NPC_PURRLI = 900001;
    constexpr uint32 NPC_THORNBACK = 900002;
    constexpr uint32 NPC_WARDEN = 900003;
    constexpr uint32 ITEM_BRAMBLE_PLATE = 900201;
    constexpr uint32 ITEM_LEAF_CHARM = 900202;
    constexpr uint32 ITEM_WIND_CURL = 900203;
    constexpr uint32 QUEST_FIRST_THORN = 900301;
    constexpr uint32 GOSSIP_WARDEN_MENU = 900400;
    constexpr uint32 NPC_TEXT_WARDEN_GREETING = 900400;
    constexpr uint32 NPC_TEXT_WARDEN_DECK = 900401;

    // Characters DB only; not a spell ID.
    constexpr uint32 FRAGMENT_WIND_CURL = 900101;

    // Stock client spells.
    // "Zephyr": +50% run speed, 10 s. Used by no stock item, so Wind Curl's 30 s cooldown (kept per spell id by
    // the core) never collides with a potion. Do not switch to an item spell such as 2379 (Swiftness Potion).
    constexpr uint32 SPELL_WIND_CURL_EFFECT = 50216;
    constexpr uint32 SPELL_LEGACY_PLACEHOLDER = 6495; // Sentry Totem; taught by pre-M0 builds, removed at login.

    struct CardDef
    {
        uint32 cardId;
        char const* name;
        uint32 creatureEntry;   // 0 = not present in the world yet
        uint32 fragmentId;      // 0 = none yet
        char const* fragmentName;
    };

    inline constexpr CardDef CARD_DEFS[DECK_CAPACITY] =
    {
        { CARD_PURRLI,   "Purrli",   NPC_PURRLI, FRAGMENT_WIND_CURL, "Wind Curl"    },
        { CARD_FAYLIX,   "Faylix",   0,          0,                  "Ember Leaf"   },
        { CARD_BUNBELLE, "Bunbelle", 0,          0,                  "Spring Hop"   },
        { CARD_HOOTOR,   "Hootor",   0,          0,                  "Moon Pulse"   },
        { CARD_DEWFAWN,  "Dewfawn",  0,          0,                  "Dew Mend"     },
        { CARD_PANDYRE,  "Pandyre",  0,          0,                  "Leaf Guard"   },
        { CARD_LUMOTH,   "Lumoth",   0,          0,                  "Glow Dust"    },
        { CARD_BATLUME,  "Batlume",  0,          0,                  "Echo Sense"   },
        { CARD_GOATTOP,  "Goattop",  0,          0,                  "Cliff Step"   },
        { CARD_CHEETIKI, "Cheetiki", 0,          0,                  "Cinder Dash"  },
        { CARD_BEEZU,    "Beezu",    0,          0,                  "Pollen Spark" },
        { CARD_HUMMIBY,  "Hummiby",  0,          0,                  "Nectar Dash"  },
    };

    /// Returns the card definition for a card id, or nullptr if unknown.
    constexpr CardDef const* FindCardById(uint32 cardId)
    {
        for (CardDef const& def : CARD_DEFS)
            if (def.cardId == cardId)
                return &def;

        return nullptr;
    }

    /// Returns the card bonded by killing a creature entry, or nullptr. Entry 0 never matches.
    constexpr CardDef const* FindCardByCreature(uint32 creatureEntry)
    {
        if (!creatureEntry)
            return nullptr;

        for (CardDef const& def : CARD_DEFS)
            if (def.creatureEntry == creatureEntry)
                return &def;

        return nullptr;
    }
}

#endif // MORPHDECK_DEFS_H
