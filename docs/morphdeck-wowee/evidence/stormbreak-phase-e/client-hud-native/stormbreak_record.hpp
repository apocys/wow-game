#pragma once

// Stormbreak Arena HUD — wire record parser + state machine.
//
// The client is a pure OBSERVER of the server-authoritative Stormbreak mode: it
// never decides an outcome, it only folds the `SBREC|v=1|...` records the server
// emits (SMSG_MESSAGECHAT -> system text) plus the human-facing area-trigger cues
// (SMSG_AREA_TRIGGER_MESSAGE) into a display state. No new protocol is added.
//
// This header is deliberately free of ImGui / GameHandler / clock dependencies:
// `now` is passed in, so the whole contract is exercised off-client by
// tests/test_stormbreak_hud.cpp. The rendering half lives in ui/stormbreak_hud.
//
// Ported from the contract-proven Data/interface/framexml/stormbreakhud.lua
// (71/71 deterministic assertions); the C++ suite reproduces those semantics.

#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <string>

namespace wowee {
namespace game {
namespace stormbreak {

/// The wire version this client understands. Bump only in lockstep with the
/// server's Stormbreak::Protocol::ProtocolVersion.
constexpr int kProtocolVersion = 1;

/// The four Stormbreak ability families, in fixed display order. Tags match the
/// server's AbilityTag() lowercase machine tags.
enum class Family : std::size_t { GaleArc = 0, Ember = 1, Dew = 2, Root = 3 };
constexpr std::size_t kFamilyCount = 4;

/// Lowercase wire tag ("galearc"/"ember"/"dew"/"root").
const char* familyTag(Family fam);
/// Human label ("Gale Arc", ...).
const char* familyLabel(Family fam);
/// Single-character tile glyph ("G"/"E"/"D"/"R").
const char* familyGlyph(Family fam);
/// Resolve a wire tag; nullopt if the tag is not a known family.
std::optional<Family> familyFromTag(const std::string& tag);

/// Client-side MIRROR of the server per-family cooldowns (AbilitySpec::CooldownMs),
/// in seconds. Presentation only: it drives the cooldown swipe/countdown, never a
/// gate (the server remains the sole authority on whether a cast is allowed).
/// Keep in step with the server constants; drift only mis-times the visual.
double familyCooldownSeconds(Family fam);

/// How long the transient "outside the storm" warning stays lit after a burn tick.
constexpr double kOutsideWarnSeconds = 2.5;

enum class Storm { Idle, Holding, Closing };
enum class Result { None, Victory, Defeat, Forfeit };

struct Slot {
    bool equipped = false;
    int rank = 0;
    double cdStart = 0.0;
    double cdDur = 0.0;
};

/// Display state folded from the record stream. Defaults are the documented
/// match-start baseline.
struct State {
    std::optional<int> proto;       ///< last wire version seen
    bool versionMismatch = false;   ///< sticky: a record disagreed with kProtocolVersion
    bool active = false;            ///< a match is live (FIGHT .. result)
    Result result = Result::None;
    int hp = 100;
    int maxHp = 100;
    int level = 1;
    int stormglass = 0;
    int shield = 0;                 ///< Dewguard absorb remaining
    std::optional<int> remaining;   ///< contestants still standing (nullopt = unknown)
    Storm storm = Storm::Idle;
    std::optional<double> radius;
    double outsideUntil = 0.0;      ///< time until which the outside warning shows
    std::optional<int> countdown;   ///< last pre-match countdown number
    std::array<Slot, kFamilyCount> slots{};

    Slot& slot(Family fam) { return slots[static_cast<std::size_t>(fam)]; }
    const Slot& slot(Family fam) const { return slots[static_cast<std::size_t>(fam)]; }
};

/// Parsed `k=v` fields. A bare token (no '=') is stored with an empty value.
using Fields = std::map<std::string, std::string>;

/// Split "SBREC|k=v|k=v|flag" into `out`. Robust to any prefix the client may
/// prepend: it locates the "SBREC|" marker rather than assuming position 1.
/// Returns false (leaving `out` untouched) for non-records.
bool parseFields(const std::string& line, Fields& out);

/// Apply one SBREC record to `state`. `now` is the current time in seconds
/// (ImGui::GetTime() in game, a fixed value in tests). Returns false if `line`
/// was not an SBREC record or carried no `phase`.
bool applyRecord(State& state, const std::string& line, double now);

/// Apply a human-facing area-trigger cue. This channel is the ONLY place a
/// *player* Gale Arc cast is observable (Gale Arc predates the SBREC cast
/// records), so it drives that one cooldown swipe; it also lights the transient
/// outside-the-storm warning and the pre-match countdown. Everything here is
/// best-effort polish — the core HUD works from SBREC alone. Returns true if the
/// message was recognised.
bool applyInfo(State& state, const std::string& message, double now);

/// Seconds of cooldown left on a family (0 = ready), given the current time.
double cooldownLeft(const State& state, Family fam, double now);

/// True if `line` is a record or a recognised cue — i.e. worth queueing for the
/// HUD. Lets the chat intake filter without knowing Stormbreak's grammar.
bool isFeedLine(const std::string& line);

/// Should the HUD be on screen at all?
bool shouldShow(const State& state);

}  // namespace stormbreak
}  // namespace game
}  // namespace wowee
