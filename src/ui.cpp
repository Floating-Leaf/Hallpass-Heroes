#include "ui.h"

#include <cstdio>

#include "config.h"
#include "game.h"
#include "render.h"

namespace ui {

namespace {

constexpr Color kPanel{20, 20, 30, 190};
constexpr Color kText{240, 240, 245, 255};

void DrawBar(Rectangle r, float frac, Color fill, Color back) {
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    DrawRectangleRec(r, back);
    DrawRectangleRec({r.x, r.y, r.width * frac, r.height}, fill);
    DrawRectangleLinesEx(r, 2.0f, Color{15, 15, 20, 255});
}

void DimScreen(unsigned char alpha) {
    DrawRectangle(0, 0, cfg::kScreenWidth, cfg::kScreenHeight, Color{0, 0, 0, alpha});
}

}  // namespace

std::string FormatTime(float seconds) {
    int total = static_cast<int>(seconds);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", total / 60, total % 60);
    return buf;
}

void DrawHud(const Game& game) {
    const Player& p = game.player;
    char buf[64];

    // HP bar (top-left).
    DrawBar({16, 16, 260, 22}, p.hp / p.maxHp, Color{220, 60, 60, 255}, Color{70, 25, 25, 255});
    std::snprintf(buf, sizeof(buf), "HP %d / %d", static_cast<int>(p.hp + 0.999f), static_cast<int>(p.maxHp));
    DrawText(buf, 24, 19, 18, kText);

    // Timer (top-center).
    std::string time = FormatTime(game.runTime);
    render::DrawTextCentered(time.c_str(), {cfg::kScreenWidth * 0.5f, 28}, 32, kText);

    // Kills (top-right).
    std::snprintf(buf, sizeof(buf), "Kills: %d", game.kills);
    int w = MeasureText(buf, 22);
    DrawRectangle(cfg::kScreenWidth - w - 32, 12, w + 20, 32, kPanel);
    DrawText(buf, cfg::kScreenWidth - w - 22, 18, 22, kText);

    // Owned items (bottom-left).
    int y = cfg::kScreenHeight - 36;
    for (const auto& weapon : game.weapons) {
        std::snprintf(buf, sizeof(buf), "%s  Lv %d", weapon->Name(), weapon->Level());
        int tw = MeasureText(buf, 18);
        DrawRectangle(12, y - 4, tw + 16, 26, kPanel);
        DrawText(buf, 20, y, 18, Color{250, 210, 80, 255});
        y -= 30;
    }
}

void DrawPauseOverlay() {
    DimScreen(150);
    Vector2 c{cfg::kScreenWidth * 0.5f, cfg::kScreenHeight * 0.5f};
    render::DrawTextCentered("PAUSED", {c.x, c.y - 20}, 60, kText);
    render::DrawTextCentered("Press Esc to resume", {c.x, c.y + 40}, 22, Color{200, 200, 210, 255});
}

void DrawGameOver(const Game& game) {
    DimScreen(180);
    Vector2 c{cfg::kScreenWidth * 0.5f, cfg::kScreenHeight * 0.5f};
    render::DrawTextCentered("BURIED IN HOMEWORK", {c.x, c.y - 110}, 56, Color{235, 70, 70, 255});
    render::DrawTextCentered("GAME OVER", {c.x, c.y - 55}, 30, kText);

    char buf[64];
    std::string time = FormatTime(game.runTime);
    std::snprintf(buf, sizeof(buf), "Time survived: %s", time.c_str());
    render::DrawTextCentered(buf, {c.x, c.y + 10}, 26, kText);
    std::snprintf(buf, sizeof(buf), "Homework destroyed: %d", game.kills);
    render::DrawTextCentered(buf, {c.x, c.y + 45}, 26, kText);

    render::DrawTextCentered("Press Enter to try again", {c.x, c.y + 120}, 24, Color{250, 210, 80, 255});
}

}  // namespace ui
