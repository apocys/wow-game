/*
 * MorphDeck AzerothCore module — player-facing text IDs and English defaults.
 *
 * Texts live in the world table `module_string` (module = 'mod-morphdeck'). The compiled-in defaults
 * below are used when a row is missing or malformed, so an edited/deleted row never crashes the server.
 * The SQL rows and these defaults must be identical (checked by tools/check_ids.py).
 * Pure header: unit-tested without a server.
 */

#ifndef MORPHDECK_TEXT_H
#define MORPHDECK_TEXT_H

#include "Define.h"

namespace MorphDeck
{
    constexpr char const* MODULE_NAME = "mod-morphdeck";

    enum Text : uint32
    {
        TEXT_LOGIN = 1,
        TEXT_BOND_NEW = 2,
        TEXT_BOND_REPEAT = 3,
        TEXT_STATUS = 4,
        TEXT_NOT_LOADED = 5,
        TEXT_GRANT_OK = 6,
        TEXT_GRANT_ALREADY = 7,
        TEXT_RESET_OK = 8,
        TEXT_CHAR_NOT_FOUND = 9,
        TEXT_USAGE_NAME = 10,
        TEXT_DISABLED = 11,
        TEXT_ENERGY_LOW = 20,
        TEXT_ENERGY_SPENT = 21,
        TEXT_ITEM_GIVEN = 22,
        TEXT_BAGS_FULL = 23,
        TEXT_GOSSIP_DECK = 30,
        TEXT_GOSSIP_REISSUE = 31,
        TEXT_GOSSIP_BACK = 32,
        TEXT_DECK_HEADER = 33,
        TEXT_DECK_OWNED = 34,
        TEXT_DECK_UNKNOWN = 35,
    };

    inline constexpr Text ALL_TEXTS[] =
    {
        TEXT_LOGIN, TEXT_BOND_NEW, TEXT_BOND_REPEAT, TEXT_STATUS, TEXT_NOT_LOADED, TEXT_GRANT_OK,
        TEXT_GRANT_ALREADY, TEXT_RESET_OK, TEXT_CHAR_NOT_FOUND, TEXT_USAGE_NAME, TEXT_DISABLED,
        TEXT_ENERGY_LOW, TEXT_ENERGY_SPENT, TEXT_ITEM_GIVEN, TEXT_BAGS_FULL,
        TEXT_GOSSIP_DECK, TEXT_GOSSIP_REISSUE, TEXT_GOSSIP_BACK, TEXT_DECK_HEADER, TEXT_DECK_OWNED,
        TEXT_DECK_UNKNOWN,
    };

    /// Compiled-in English text for an id; "" for an unknown id.
    constexpr char const* DefaultText(Text id)
    {
        switch (id)
        {
            case TEXT_LOGIN:
                return "|cff66ccffMorphDeck|r is active on this realm. "
                    "Seek Warden Bramblewick, or type .morphdeck deck.";
            case TEXT_BOND_NEW:
                return "|cff66ccffMorphDeck|r: {} bonded. Deck {}/{}. Fragment unlocked: {}.";
            case TEXT_BOND_REPEAT:
                return "|cff66ccffMorphDeck|r: {}'s resonance is already part of your deck.";
            case TEXT_STATUS:
                return "MorphDeck: Deck {}/{}, fragments {}, Wind Curl energy {}/{}.";
            case TEXT_NOT_LOADED:
                return "MorphDeck: your deck is still loading, try again in a moment.";
            case TEXT_GRANT_OK:
                return "MorphDeck: {} granted to {}.";
            case TEXT_GRANT_ALREADY:
                return "MorphDeck: {} already owns {}.";
            case TEXT_RESET_OK:
                return "MorphDeck: deck reset for {}.";
            case TEXT_CHAR_NOT_FOUND:
                return "MorphDeck: character '{}' not found.";
            case TEXT_USAGE_NAME:
                return "MorphDeck: a character name is required from the console.";
            case TEXT_DISABLED:
                return "MorphDeck is disabled on this realm.";
            case TEXT_ENERGY_LOW:
                return "|cff66ccffMorphDeck|r: not enough Wind Curl energy ({}/{} needed).";
            case TEXT_ENERGY_SPENT:
                return "|cff66ccffMorphDeck|r: Wind Curl! Energy {}/{}.";
            case TEXT_ITEM_GIVEN:
                return "|cff66ccffMorphDeck|r: you receive the Wind Curl.";
            case TEXT_BAGS_FULL:
                return "|cff66ccffMorphDeck|r: your bags are full. "
                    "Ask Warden Bramblewick for your Wind Curl.";
            case TEXT_GOSSIP_DECK:
                return "Show me my Morphdeck.";
            case TEXT_GOSSIP_REISSUE:
                return "I lost my Wind Curl.";
            case TEXT_GOSSIP_BACK:
                return "Back.";
            case TEXT_DECK_HEADER:
                return "Morphdeck {}/{} - Wind Curl energy {}/{}";
            case TEXT_DECK_OWNED:
                return "[{}] {} - {}";
            case TEXT_DECK_UNKNOWN:
                return "[{}] ??? - undiscovered";
        }

        return "";
    }

    /// Number of `{}` placeholders in a format string (no escaping is used by module texts).
    constexpr uint32 CountPlaceholders(char const* text)
    {
        uint32 count = 0;
        for (char const* p = text; *p && *(p + 1); ++p)
            if (*p == '{' && *(p + 1) == '}')
                ++count;

        return count;
    }
}

#endif // MORPHDECK_TEXT_H
