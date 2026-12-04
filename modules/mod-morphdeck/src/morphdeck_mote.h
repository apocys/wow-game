#pragma once

/*
 * MorphDeck Phase 2 — Mote identity runtime seams (Slime Form / Human Shape).
 * Pure rules live in morphdeck_form.h; these helpers bind them to Player.
 */

#include <string>

class Player;

namespace MorphDeck
{
    // Reapply the persisted form to the player's display (login, first login,
    // resurrect, map change). Never persists anything — read-and-derive only.
    void ApplyPersistedForm(Player* player);

    // Server-authoritative Slime <-> Human toggle with readable feedback.
    // Returns true when the form changed.
    bool ToggleForm(Player* player);

    // P8 creature-form shift: become any absorbed creature (by card name),
    // or "slime" / "human" to return. Ownership is re-verified against the
    // cards table; the same dead/combat/mount gates as ToggleForm apply.
    bool ShiftForm(Player* player, std::string const& what);
}

void AddMorphdeckMoteScripts();
