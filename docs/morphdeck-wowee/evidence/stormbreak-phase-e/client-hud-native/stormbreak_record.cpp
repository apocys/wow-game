#include "game/stormbreak_record.hpp"

#include <cctype>
#include <cstdlib>

namespace wowee {
namespace game {
namespace stormbreak {

namespace {

constexpr const char* kRecordMarker = "SBREC|";

struct FamilyInfo {
    const char* tag;
    const char* label;
    const char* glyph;
    double cooldownSeconds;
};

// Order must match the Family enum — the fixed display order.
constexpr FamilyInfo kFamilies[kFamilyCount] = {
    {"galearc", "Gale Arc",    "G", 5.0},
    {"ember",   "Ember Bloom", "E", 7.0},
    {"dew",     "Dewguard",    "D", 10.0},
    {"root",    "Rootsnare",   "R", 8.0},
};

const FamilyInfo& info(Family fam) { return kFamilies[static_cast<std::size_t>(fam)]; }

/// Lua tonumber() semantics: the whole token must be numeric (trailing spaces
/// tolerated). Returns nullopt otherwise.
std::optional<double> toNumber(const std::string& s) {
    if (s.empty()) return std::nullopt;
    const char* begin = s.c_str();
    char* end = nullptr;
    const double value = std::strtod(begin, &end);
    if (end == begin) return std::nullopt;
    while (*end != '\0') {
        if (std::isspace(static_cast<unsigned char>(*end)) == 0) return std::nullopt;
        ++end;
    }
    return value;
}

/// Look up a field and parse it as a number; nullopt if absent or non-numeric.
std::optional<double> numField(const Fields& f, const char* key) {
    const auto it = f.find(key);
    if (it == f.end()) return std::nullopt;
    return toNumber(it->second);
}

/// Field value, or nullptr if absent.
const std::string* strField(const Fields& f, const char* key) {
    const auto it = f.find(key);
    return it == f.end() ? nullptr : &it->second;
}

bool startsWith(const std::string& s, const char* prefix) {
    return s.rfind(prefix, 0) == 0;
}

/// Begin a family cooldown swipe (player casts only; bot casts never touch it).
void startCooldown(State& state, Family fam, double now) {
    Slot& slot = state.slot(fam);
    slot.cdStart = now;
    slot.cdDur = info(fam).cooldownSeconds;
}

/// Reset all per-match progression to the documented match-start baseline. Called
/// on FIGHT so a replay never shows stale HP / shield / ranks.
void resetMatch(State& state) {
    state.result = Result::None;
    state.hp = 100;
    state.maxHp = 100;
    state.level = 1;
    state.stormglass = 0;
    state.shield = 0;
    state.remaining.reset();
    state.storm = Storm::Holding;
    for (Slot& slot : state.slots) slot = Slot{};
}

/// Parse a LOADOUT "tag:rank" slot value.
void splitSlot(const std::string& value, std::string& tag, int& rank) {
    const std::size_t colon = value.find(':');
    if (colon == std::string::npos) {
        tag = value;
        rank = 0;
        return;
    }
    tag = value.substr(0, colon);
    const auto n = toNumber(value.substr(colon + 1));
    rank = n ? static_cast<int>(*n) : 0;
}

void applyLoadoutSlot(State& state, const Fields& f, const char* key) {
    const std::string* value = strField(f, key);
    if (value == nullptr) return;
    std::string tag;
    int rank = 0;
    splitSlot(*value, tag, rank);
    const auto fam = familyFromTag(tag);
    if (!fam) return;
    Slot& slot = state.slot(*fam);
    slot.equipped = true;
    slot.rank = rank;
}

}  // namespace

const char* familyTag(Family fam) { return info(fam).tag; }
const char* familyLabel(Family fam) { return info(fam).label; }
const char* familyGlyph(Family fam) { return info(fam).glyph; }
double familyCooldownSeconds(Family fam) { return info(fam).cooldownSeconds; }

std::optional<Family> familyFromTag(const std::string& tag) {
    for (std::size_t i = 0; i < kFamilyCount; ++i) {
        if (tag == kFamilies[i].tag) return static_cast<Family>(i);
    }
    return std::nullopt;
}

bool parseFields(const std::string& line, Fields& out) {
    const std::size_t start = line.find(kRecordMarker);
    if (start == std::string::npos) return false;

    Fields fields;
    std::size_t pos = start;
    while (pos <= line.size()) {
        const std::size_t bar = line.find('|', pos);
        const std::string token = (bar == std::string::npos)
                                      ? line.substr(pos)
                                      : line.substr(pos, bar - pos);
        pos = (bar == std::string::npos) ? line.size() + 1 : bar + 1;

        if (token.empty() || token == "SBREC") continue;
        const std::size_t eq = token.find('=');
        if (eq == std::string::npos) {
            fields[token] = std::string{};  // bare flag token
        } else {
            fields[token.substr(0, eq)] = token.substr(eq + 1);
        }
    }
    out = std::move(fields);
    return true;
}

bool applyRecord(State& state, const std::string& line, double now) {
    Fields f;
    if (!parseFields(line, f)) return false;
    const std::string* phaseField = strField(f, "phase");
    if (phaseField == nullptr) return false;

    // Version gate: a disagreeing record is refused (no gameplay fields change)
    // and latches the visible mismatch banner. A matching record clears it.
    if (const auto wire = numField(f, "v")) {
        state.proto = static_cast<int>(*wire);
        if (static_cast<int>(*wire) != kProtocolVersion) {
            state.versionMismatch = true;
            return true;
        }
        state.versionMismatch = false;
    }

    const std::string& phase = *phaseField;
    const std::string* owner = strField(f, "owner");
    const bool fromBot = (owner != nullptr && *owner == "bot");

    if (phase == "HELLO") {
        state.active = true;
        state.result = Result::None;
    } else if (phase == "FIGHT") {
        state.active = true;
        resetMatch(state);
        state.radius = numField(f, "radius");
    } else if (phase == "LOADOUT") {
        for (Slot& slot : state.slots) {
            slot.equipped = false;
            slot.rank = 0;
        }
        applyLoadoutSlot(state, f, "slot0");
        applyLoadoutSlot(state, f, "slot1");
    } else if (phase == "LEVELUP") {
        if (const auto v = numField(f, "level")) state.level = static_cast<int>(*v);
        if (const auto v = numField(f, "hp")) state.hp = static_cast<int>(*v);
        if (const auto v = numField(f, "maxhp")) state.maxHp = static_cast<int>(*v);
        if (const auto v = numField(f, "sg")) state.stormglass = static_cast<int>(*v);
    } else if (phase == "KILL" || phase == "CACHE") {
        // `sg` is per-contestant: a bot kill (owner=bot) reports the RIVAL's
        // Stormglass ("the player's mirror ... untouched" server-side), so it must
        // not clobber the player's total. `remaining` is the shared contestants-left
        // count (identical on both emitters), so either owner may refresh it.
        if (!fromBot) {
            if (const auto v = numField(f, "sg")) state.stormglass = static_cast<int>(*v);
        }
        if (const auto v = numField(f, "remaining")) state.remaining = static_cast<int>(*v);
    } else if (phase == "MOTE") {
        const std::string* target = strField(f, "target");
        if (target != nullptr && *target == "player") {
            if (const auto v = numField(f, "real_hp")) state.hp = static_cast<int>(*v);
            if (const auto v = numField(f, "real_maxhp")) state.maxHp = static_cast<int>(*v);
        }
    } else if (phase == "EMBER") {
        if (!fromBot) startCooldown(state, Family::Ember, now);
    } else if (phase == "DEW") {
        if (!fromBot) {
            if (const auto v = numField(f, "shield")) state.shield = static_cast<int>(*v);
            startCooldown(state, Family::Dew, now);
        }
    } else if (phase == "DEWEND") {
        if (!fromBot) {
            const auto v = numField(f, "shield_left");
            state.shield = v ? static_cast<int>(*v) : 0;
        }
    } else if (phase == "ROOT") {
        if (!fromBot) startCooldown(state, Family::Root, now);
    } else if (phase == "ABSORB") {
        // Player's Dewguard soaked a hit; shield_left is authoritative.
        if (const auto v = numField(f, "shield_left")) state.shield = static_cast<int>(*v);
    } else if (phase == "SHRINK") {
        state.storm = Storm::Closing;
        state.radius = numField(f, "radius");
    } else if (phase == "VICTORY") {
        state.result = Result::Victory;
    } else if (phase == "DEFEAT") {
        state.result = Result::Defeat;
    } else if (phase == "FORFEIT") {
        state.result = Result::Forfeit;
        state.active = false;
    }
    // RANKUP / BURN / ROOTEND carry nothing the HUD needs directly (LOADOUT
    // follows RANKUP with fresh ranks; BURN/ROOTEND are rival-side effects).

    return true;
}

bool applyInfo(State& state, const std::string& message, double now) {
    if (startsWith(message, "Gale Arc R")) {
        startCooldown(state, Family::GaleArc, now);
        return true;
    }
    if (startsWith(message, "The storm burns")) {
        state.outsideUntil = now + kOutsideWarnSeconds;
        return true;
    }
    if (startsWith(message, "FIGHT!")) {
        state.countdown = 0;
        return true;
    }
    // "Stormbreak — 3/2/1": show the pre-match countdown number. Only the final
    // character is read, matching the emitted single-digit cue.
    if (startsWith(message, "Stormbreak") && !message.empty()) {
        const auto n = toNumber(message.substr(message.size() - 1));
        if (n) {
            state.countdown = static_cast<int>(*n);
            state.active = true;
            return true;
        }
    }
    return false;
}

double cooldownLeft(const State& state, Family fam, double now) {
    const Slot& slot = state.slot(fam);
    if (slot.cdDur <= 0.0) return 0.0;
    const double left = slot.cdStart + slot.cdDur - now;
    return left < 0.0 ? 0.0 : left;
}

bool isFeedLine(const std::string& line) {
    if (line.find(kRecordMarker) != std::string::npos) return true;
    // Defer to applyInfo on a scratch state so the recognised-cue set can never
    // drift from what the HUD actually consumes. applyInfo touches nothing else.
    State scratch;
    return applyInfo(scratch, line, 0.0);
}

bool shouldShow(const State& state) {
    return state.versionMismatch || state.active || state.result != Result::None;
}

}  // namespace stormbreak
}  // namespace game
}  // namespace wowee
