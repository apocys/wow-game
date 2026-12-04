/* MorphDeck — pure Mote identity form model (Phase 2, P2.1/P2.5/P2.6).
 *
 * Header-only and dependency-free (only `Define.h`, the same pattern as
 * `stormbreak_storm.h`/`stormbreak_warden.h`) so the Slime ↔ Human Shape rules
 * are unit-testable without linking any core game object. There is no `Player`
 * and no database here — the runtime feeds `EvaluateToggle`/`ReapplyDecision`
 * its observed player state and acts on the returned verdict.
 *
 * P2.1 baseline — the frozen slime display mapping:
 *   * The underlying character stays a supported WoW race (design rule 4: no
 *     new playable race in v1). Slime identity is a server-authoritative
 *     display layer applied over it.
 *   * SlimeDisplayId 470 is a base-data display of creature model 81 (Slime.mdx)
 *     with the SlimeSkinAquaBlue texture at scale 1.0 — a base-proven blue ooze
 *     display, reuse-first, no new assets.
 *   * SlimeDisplayScale 1.0 keeps selection ring, nameplate anchor and
 *     movement capsule at the model's native size.
 *
 * P2.5 form rules (the documented contract, enforced server-side):
 *   * Dead players cannot toggle — resurrection restores the persisted form.
 *   * Combat locks the current form — no mid-fight silhouette swaps.
 *   * Mounted players cannot toggle — dismount first (mounting itself is
 *     core-governed and allowed in both forms).
 *   * Human Shape requires the server-recorded unlock (the learned Human
 *     Shape spell, persisted by core in character_spell) — a client can never
 *     spoof its way out of Slime Form before earning it.
 *   * Zoning, relog, death and resurrection all REAPPLY the persisted form
 *     flag; the raw display id is never persisted anywhere (acceptance: no
 *     raw-display corruption).
 */
#ifndef MORPHDECK_FORM_H
#define MORPHDECK_FORM_H

#include "Define.h"

#include <string_view>

namespace MorphDeck::FormModel
{
// P2.1 frozen slime display mapping (see header comment for provenance).
constexpr uint32 SlimeDisplayId = 470;
constexpr float SlimeDisplayScale = 1.0f;

// The two Mote identities. `Slime` is the birth form of every fresh character
// on the MorphDeck realm; `Human` is the earned, reversible Human Shape.
enum class Form : uint8
{
    Slime,
    Human,
};

// DB round-trip: `character_morphdeck_state.active_form` stores ONLY these
// tokens ('Mote' is the schema default and reads as Slime). Unknown tokens
// deliberately collapse to Slime — the safe, always-authorized identity.
constexpr std::string_view SlimeFormToken = "Mote";
constexpr std::string_view HumanFormToken = "Human";

// Creature forms (the absorbed-shape shift) persist as "Card:<cardId>" in the
// same column. Only the card id round-trips; display id + scale are derived
// from the roster at apply time and ownership is re-checked against
// character_morphdeck_cards on every apply — an unauthorized or stale token
// collapses to Slime like any other unknown token.
constexpr std::string_view CreatureFormPrefix = "Card:";

constexpr uint32 ParseCreatureFormToken(std::string_view token)
{
    if (token.substr(0, CreatureFormPrefix.size()) != CreatureFormPrefix)
        return 0;
    uint32 cardId = 0;
    for (char c : token.substr(CreatureFormPrefix.size()))
    {
        if (c < '0' || c > '9')
            return 0;
        cardId = cardId * 10 + static_cast<uint32>(c - '0');
    }
    return cardId;
}

constexpr std::string_view FormToken(Form form)
{
    return form == Form::Human ? HumanFormToken : SlimeFormToken;
}

constexpr Form ParseForm(std::string_view token)
{
    return token == HumanFormToken ? Form::Human : Form::Slime;
}

// Why a toggle was refused — surfaced 1:1 as readable player feedback (P2.6).
enum class ToggleVerdict : uint8
{
    Allowed,
    DeadLocked,      // dead players keep their persisted form until resurrect
    CombatLocked,    // no mid-combat silhouette swaps
    MountLocked,     // dismount before shifting
    NotUnlocked,     // Human Shape not yet earned — spoof attempts land here
};

struct ToggleDecision
{
    ToggleVerdict verdict = ToggleVerdict::Allowed;
    Form target = Form::Slime;

    constexpr bool Allowed() const { return verdict == ToggleVerdict::Allowed; }
};

// The COMPLETE server-side toggle rule. `humanUnlocked` is the core-persisted
// spell-known fact; everything else is observed live player state. The client
// contributes nothing but the request itself, so no client packet can force a
// form the server would not choose (acceptance: cannot be spoofed).
constexpr ToggleDecision EvaluateToggle(Form current, bool humanUnlocked,
    bool alive, bool inCombat, bool mounted)
{
    ToggleDecision decision;
    decision.target = current == Form::Slime ? Form::Human : Form::Slime;
    if (!alive)
        decision.verdict = ToggleVerdict::DeadLocked;
    else if (inCombat)
        decision.verdict = ToggleVerdict::CombatLocked;
    else if (mounted)
        decision.verdict = ToggleVerdict::MountLocked;
    else if (decision.target == Form::Human && !humanUnlocked)
        decision.verdict = ToggleVerdict::NotUnlocked;
    return decision;
}

// What the runtime must do to a player's display when their persisted form is
// `form`: morph to the frozen slime mapping, or clear back to the native race
// model (DeMorph). Applied on login, first login, resurrect and map change —
// the persisted FLAG is the single source of truth and the display is always
// derived, never stored (acceptance: relog/zone/death restore the intended
// form without persisting raw display ids).
struct DisplayAction
{
    bool morph = false;      // apply SlimeDisplayId at SlimeDisplayScale
    bool demorph = false;    // restore the native race display
};

constexpr DisplayAction ReapplyDecision(Form form)
{
    DisplayAction action;
    action.morph = form == Form::Slime;
    action.demorph = form == Form::Human;
    return action;
}
} // namespace MorphDeck::FormModel

#endif // MORPHDECK_FORM_H
