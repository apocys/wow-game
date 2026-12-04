/* Stormbreak Arena — pure reconnect-decision predicate.
 *
 * Header-only and dependency-free (only `Define.h`) so the eject decision has
 * deterministic unit coverage without linking any core game object. The live
 * eject (teleport + record) is world-coupled and covered by the in-world probe.
 */
#ifndef STORMBREAK_RECONNECT_H
#define STORMBREAK_RECONNECT_H

#include "Define.h"

namespace Stormbreak::Reconnect
{
// A player who logs in on the arena map has no live match to resume (sessions are
// memory-only and are torn down on logout, or wiped by a restart). Being on that
// map at login therefore means "stranded" — the caller ejects to safety.
constexpr bool IsStrandedInArena(uint32 mapId, uint32 arenaMap)
{
    return mapId == arenaMap;
}
}

#endif // STORMBREAK_RECONNECT_H
