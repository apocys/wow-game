#pragma once

#include "game/stormbreak_record.hpp"
#include "ui/ui_services.hpp"
#include <imgui.h>
#include <string>

namespace wowee {
namespace game { class GameHandler; }
namespace ui {

/**
 * Stormbreak Arena heads-up display (native panel).
 *
 * A persistent, non-chat HUD for the server-authoritative Stormbreak mode. It
 * drains the `SBREC|v=1|...` record feed ChatHandler forks out of the chat stream
 * and paints: four ability slot tiles (glyph, cooldown swipe + countdown, rank
 * pips), the stamina/HP bar with the Dewguard shield overlay, level + Stormglass,
 * and a storm/result banner.
 *
 * It is a pure OBSERVER — it never decides an outcome and sends no packets. All
 * parsing and state folding live in game/stormbreak_record.hpp, which is
 * deterministically unit-tested (tests/test_stormbreak_hud.cpp); this class only
 * renders that state.
 *
 * Hidden by default: nothing is drawn outside Stormbreak. It appears on HELLO/
 * FIGHT and tears down on match end or return. A record whose wire version differs
 * from the client's latches a visible red "HUD unavailable" banner instead of
 * showing stale or misinterpreted gameplay numbers.
 */
class StormbreakHUD {
public:
    StormbreakHUD() = default;

    /// Drain the record feed and paint the HUD. Safe to call every frame; returns
    /// immediately when no Stormbreak match is in progress.
    void render(game::GameHandler& gameHandler);

    /// UIServices injection (matches the other panels).
    void setServices(const UIServices& services) { services_ = services; }

    /// Read-only access to the folded state — for tests and debug tooling.
    const game::stormbreak::State& state() const { return state_; }

    /// Feed one line directly, bypassing GameHandler. Used by the scripted-record
    /// harness (`--stormbreak-hud-demo`) to drive the HUD without a live server.
    void feedLine(const std::string& line, double now);

private:
    void renderTiles(double now);
    void renderVitals();
    void renderBanner(double now);

    UIServices services_;
    game::stormbreak::State state_;
};

}  // namespace ui
}  // namespace wowee
