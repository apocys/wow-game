#include "ui/stormbreak_hud.hpp"

#include "core/window.hpp"
#include "game/game_handler.hpp"
#include "ui/ui_colors.hpp"

#include <imgui_internal.h>  // IM_PI (cooldown sweep geometry)

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace wowee {
namespace ui {

namespace {
using namespace wowee::ui::colors;
using namespace wowee::game::stormbreak;

// ---- Layout (pixels, anchored to the left edge, vertically centred) ----
constexpr float kTileSize = 42.0f;
constexpr float kTileGap = 6.0f;
constexpr float kPad = 8.0f;
constexpr float kTileRowW = kTileSize * 4.0f + kTileGap * 3.0f;
// Wide enough for the longest lines the HUD can paint — "OUTSIDE THE STORM -
// RETURN!" and "Lv 9  Stormglass 99  Rivals 5" — so neither ever clips. The tile
// row is narrower than this, so it is centred within the panel.
constexpr float kHudW = 228.0f;
constexpr float kContentW = kHudW - kPad * 2.0f;
constexpr float kBarH = 16.0f;

/// Family tile tint, chosen for high contrast against the dark backdrop. Order
/// matches the Family enum (the fixed display order).
constexpr ImVec4 kFamilyColor[kFamilyCount] = {
    {0.35f, 0.92f, 0.72f, 1.0f},  // Gale Arc
    {1.00f, 0.47f, 0.16f, 1.0f},  // Ember Bloom
    {0.36f, 0.62f, 1.00f, 1.0f},  // Dewguard
    {0.62f, 0.83f, 0.30f, 1.0f},  // Rootsnare
};

ImU32 familyTint(Family fam, bool equipped) {
    const ImVec4& c = kFamilyColor[static_cast<std::size_t>(fam)];
    // An unequipped family stays visible but is clearly inert.
    return equipped ? ImGui::ColorConvertFloat4ToU32(c)
                    : ImGui::ColorConvertFloat4ToU32(
                          ImVec4(c.x * 0.4f, c.y * 0.4f, c.z * 0.4f, 0.45f));
}

/// Text with the client's standard 1px drop shadow.
void drawShadowedText(ImDrawList* dl, ImVec2 pos, ImU32 col, const char* text) {
    dl->AddText(ImVec2(pos.x + 1.0f, pos.y + 1.0f), IM_COL32(0, 0, 0, 220), text);
    dl->AddText(pos, col, text);
}

void drawCenteredText(ImDrawList* dl, ImVec2 centre, ImU32 col, const char* text) {
    const ImVec2 sz = ImGui::CalcTextSize(text);
    drawShadowedText(dl, ImVec2(centre.x - sz.x * 0.5f, centre.y - sz.y * 0.5f), col, text);
}

}  // namespace

void StormbreakHUD::feedLine(const std::string& line, double now) {
    // A line is either a record or one of the mode's area-trigger cues; the parser
    // rejects anything else.
    if (!applyRecord(state_, line, now)) {
        applyInfo(state_, line, now);
    }
}

void StormbreakHUD::render(game::GameHandler& gameHandler) {
    const double now = ImGui::GetTime();

    // Drain the feed ChatHandler forked out of the chat stream. Done before the
    // visibility gate so a HELLO always brings the HUD up on the frame it arrives.
    while (gameHandler.hasStormbreakFeedLine()) {
        feedLine(gameHandler.popStormbreakFeedLine(), now);
    }

    if (!shouldShow(state_)) return;  // hidden by default outside Stormbreak

    ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    float screenW = displaySize.x > 0.0f ? displaySize.x : 1280.0f;
    float screenH = displaySize.y > 0.0f ? displaySize.y : 720.0f;
    (void)screenW;

    const float hudH = state_.versionMismatch ? 64.0f : 150.0f;
    ImGui::SetNextWindowPos(ImVec2(24.0f, screenH * 0.5f - hudH * 0.5f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(kHudW, hudH), ImGuiCond_Always);

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar |
                             ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav |
                             ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(kPad, kPad));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.06f, 0.06f, 0.08f, 0.88f));

    if (ImGui::Begin("##StormbreakHUD", nullptr, flags)) {
        if (state_.versionMismatch) {
            // Protocol mismatch: refuse to paint gameplay numbers we may be
            // misreading. A visible, self-explaining safe state — never silence.
            char buf[96];
            std::snprintf(buf, sizeof(buf), "server v%d / client v%d",
                          state_.proto.value_or(0), kProtocolVersion);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.35f, 0.35f, 1.0f));
            ImGui::TextUnformatted("Stormbreak HUD unavailable");
            ImGui::PopStyleColor();
            ImGui::TextDisabled("%s", buf);
        } else {
            renderTiles(now);
            renderVitals();
            renderBanner(now);
        }
    }
    ImGui::End();

    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

void StormbreakHUD::renderTiles(double now) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    const ImVec2 origin(cursor.x + (kContentW - kTileRowW) * 0.5f, cursor.y);

    for (std::size_t i = 0; i < kFamilyCount; ++i) {
        const Family fam = static_cast<Family>(i);
        const Slot& slot = state_.slot(fam);

        const ImVec2 tl(origin.x + static_cast<float>(i) * (kTileSize + kTileGap), origin.y);
        const ImVec2 br(tl.x + kTileSize, tl.y + kTileSize);

        // Tile: dark recess, family-tinted border, glyph.
        dl->AddRectFilled(tl, br, IM_COL32(14, 14, 18, 230), 3.0f);
        dl->AddRect(tl, br, familyTint(fam, slot.equipped), 3.0f, 0, 2.0f);
        drawCenteredText(dl, ImVec2((tl.x + br.x) * 0.5f, (tl.y + br.y) * 0.5f - 4.0f),
                         familyTint(fam, slot.equipped), familyGlyph(fam));

        // Rank pips (3), filled up to rank.
        constexpr int kPips = 3;
        constexpr float kPipW = 8.0f;
        constexpr float kPipH = 3.0f;
        const float pipsW = kPips * kPipW + (kPips - 1) * 2.0f;
        const float pipX0 = (tl.x + br.x) * 0.5f - pipsW * 0.5f;
        const float pipY = br.y - 7.0f;
        for (int p = 0; p < kPips; ++p) {
            const ImVec2 p0(pipX0 + static_cast<float>(p) * (kPipW + 2.0f), pipY);
            const ImVec2 p1(p0.x + kPipW, p0.y + kPipH);
            const bool lit = slot.equipped && slot.rank >= p + 1;
            dl->AddRectFilled(p0, p1,
                              lit ? IM_COL32(255, 235, 102, 255) : IM_COL32(64, 64, 64, 200),
                              1.0f);
        }

        // Cooldown: WoW-style clock-sweep + whole-second countdown, matching the
        // action bar's overlay idiom.
        const double left = cooldownLeft(state_, fam, now);
        if (slot.equipped && left > 0.0 && slot.cdDur > 0.0) {
            const float cx = (tl.x + br.x) * 0.5f;
            const float cy = (tl.y + br.y) * 0.5f;
            const float r = kTileSize * 0.5f;
            const float elapsedFrac = std::clamp(
                static_cast<float>((slot.cdDur - left) / slot.cdDur), 0.0f, 1.0f);
            if (elapsedFrac > 0.005f) {
                constexpr int N_SEGS = 32;
                const float startAngle = -IM_PI * 0.5f;
                const float endAngle = startAngle + elapsedFrac * 2.0f * IM_PI;
                const float fanR = r * 1.5f;
                ImVec2 pts[N_SEGS + 2];
                pts[0] = ImVec2(cx, cy);
                for (int s = 0; s <= N_SEGS; ++s) {
                    const float a =
                        startAngle + (endAngle - startAngle) * s / static_cast<float>(N_SEGS);
                    pts[s + 1] = ImVec2(cx + std::cos(a) * fanR, cy + std::sin(a) * fanR);
                }
                dl->PushClipRect(tl, br, true);
                dl->AddConvexPolyFilled(pts, N_SEGS + 2, IM_COL32(0, 0, 0, 170));
                dl->PopClipRect();
            }
            char cdText[16];
            std::snprintf(cdText, sizeof(cdText), "%d",
                          static_cast<int>(std::ceil(left)));
            drawCenteredText(dl, ImVec2(cx, cy - 4.0f), IM_COL32(255, 255, 255, 255), cdText);
        }
    }

    ImGui::Dummy(ImVec2(kContentW, kTileSize + 4.0f));
}

void StormbreakHUD::renderVitals() {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const float barW = kContentW;
    const ImVec2 p1(p0.x + barW, p0.y + kBarH);

    const int maxHp = state_.maxHp > 0 ? state_.maxHp : 1;
    const float hpFrac =
        std::clamp(static_cast<float>(state_.hp) / static_cast<float>(maxHp), 0.0f, 1.0f);

    // Recess + HP fill. Colour ramps green→orange→red as the pool drains, so the
    // state reads without parsing the number.
    dl->AddRectFilled(p0, p1, IM_COL32(12, 12, 14, 230), 2.0f);
    ImU32 hpCol;
    if (hpFrac > 0.5f) {
        hpCol = IM_COL32(51, 204, 51, 255);
    } else if (hpFrac > 0.2f) {
        hpCol = IM_COL32(230, 150, 0, 255);
    } else {
        hpCol = IM_COL32(230, 13, 13, 255);
    }
    if (hpFrac > 0.0f) {
        dl->AddRectFilled(p0, ImVec2(p0.x + barW * hpFrac, p1.y), hpCol, 2.0f);
    }

    // Dewguard shield rides on top of the HP fill (the rested-XP overlay idiom):
    // it is absorb ON TOP of HP, not part of it.
    char overlay[64];
    if (state_.shield > 0) {
        const float shieldFrac =
            std::clamp(static_cast<float>(state_.shield) / static_cast<float>(maxHp), 0.0f, 1.0f);
        const float startX = p0.x + barW * hpFrac;
        const float endX = std::min(p1.x, startX + barW * shieldFrac);
        if (endX > startX) {
            dl->AddRectFilled(ImVec2(startX, p0.y), ImVec2(endX, p1.y),
                              IM_COL32(92, 158, 255, 220), 2.0f);
        }
        std::snprintf(overlay, sizeof(overlay), "HP %d/%d  +%d", state_.hp, state_.maxHp,
                      state_.shield);
    } else {
        std::snprintf(overlay, sizeof(overlay), "HP %d/%d", state_.hp, state_.maxHp);
    }
    dl->AddRect(p0, p1, IM_COL32(0, 0, 0, 200), 2.0f);
    drawCenteredText(dl, ImVec2((p0.x + p1.x) * 0.5f, (p0.y + p1.y) * 0.5f),
                     IM_COL32(255, 255, 255, 255), overlay);

    ImGui::Dummy(ImVec2(barW, kBarH + 4.0f));

    // Rivals-left lives here rather than appended to the banner: the longest
    // banner ("OUTSIDE THE STORM - RETURN!") already fills the panel width, so
    // appending would clip the count away exactly when the match is most tense.
    if (state_.remaining && state_.result == Result::None) {
        ImGui::Text("Lv %d  Stormglass %d  Rivals %d", state_.level, state_.stormglass,
                    *state_.remaining);
    } else {
        ImGui::Text("Lv %d    Stormglass %d", state_.level, state_.stormglass);
    }
}

void StormbreakHUD::renderBanner(double now) {
    // Colour and text are redundant: the banner never relies on hue alone.
    const char* status = "";
    ImVec4 col(1.0f, 1.0f, 1.0f, 1.0f);

    switch (state_.result) {
        case Result::Victory:
            status = "VICTORY";
            col = ImVec4(0.4f, 1.0f, 0.4f, 1.0f);
            break;
        case Result::Defeat:
            status = "DEFEAT";
            col = ImVec4(1.0f, 0.35f, 0.35f, 1.0f);
            break;
        case Result::Forfeit:
            status = "FORFEIT";
            col = ImVec4(1.0f, 0.6f, 0.3f, 1.0f);
            break;
        case Result::None:
            if (now < state_.outsideUntil) {
                status = "OUTSIDE THE STORM - RETURN!";
                col = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);
            } else if (state_.storm == Storm::Closing) {
                status = "Storm closing";
                col = ImVec4(1.0f, 0.65f, 0.2f, 1.0f);
            } else if (state_.active) {
                status = "Storm holding";
                col = ImVec4(0.6f, 0.85f, 1.0f, 1.0f);
            }
            break;
    }

    ImGui::TextColored(col, "%s", status);
}

}  // namespace ui
}  // namespace wowee
