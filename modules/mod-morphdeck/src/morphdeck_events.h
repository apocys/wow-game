/* MorphDeck — GM-0 event firehose (AI Game Master roadmap).
 *
 * Append-only gameplay event log in character_morphdeck_events. The GM agent
 * observes this stream — never chat — so events must be structured, bounded
 * and outside the player-visible message flow.
 *
 * Event types (v=1):
 *   ABSORB_SUCCESS  — a roster creature was preserved (card or fragment).
 *   ABSORB_FAIL     — a weakened roster creature died un-absorbed
 *                     ("erased, not preserved").
 *   CREATURE_KILL   — a roster creature was killed outright by a player.
 *   CARD_GAINED     — first-time card grant (subset of ABSORB_SUCCESS,
 *                     payload carries card id).
 *   FORM_SHIFT      — player changed active form (payload carries token).
 *   PLAYER_LOGIN / PLAYER_LOGOUT — presence markers for session windows.
 *
 * The payload is a compact JSON string (<= 255 chars) assembled from
 * key/value pairs already validated by the caller; no player-typed text
 * ever enters it.
 */
#pragma once

#include "Define.h"
#include <string>

class Player;
class Creature;

namespace MorphDeck::Events
{
    // Central emitter. Coordinates/zone come from the player when present,
    // else from the creature, else zeros (console paths).
    void Emit(char const* eventType, Player* player, Creature* creature,
              uint32 creatureEntry, std::string const& payload);

    // Convenience wrappers used by the hook sites.
    void AbsorbSuccess(Player* player, Creature* target, uint32 entry, bool firstCard, uint32 cardId);
    void AbsorbFail(Creature* target, uint32 entry);
    void CreatureKill(Player* killer, Creature* killed, uint32 entry);
    void FormShift(Player* player, std::string const& formToken);
    void Login(Player* player);
    void Logout(Player* player);

    // GM-0.4 retention: prune events older than `days`. Returns nothing;
    // the prune itself is logged as a PRUNE event row.
    void Prune(uint32 days);
}
