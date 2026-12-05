#include "menu.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "audio.h"
#include "config.h"
#include "game.h"
#include "render.h"
#include "settings_menu.h"
#include "ui.h"

namespace menu {

namespace {

constexpr Color kText{240, 240, 245, 255};
constexpr Color kGold{250, 210, 80, 255};
constexpr Color kDim{150, 150, 165, 255};
constexpr float kCx = cfg::kScreenWidth * 0.5f;

// A row of `count` equal buttons centered on the screen at height `y`.
Rectangle RowButton(int index, int count, float y, float w, float h, float gap) {
    float total = count * w + (count - 1) * gap;
    return {kCx - total * 0.5f + index * (w + gap), y, w, h};
}

// Classroom floor drifting behind the menus, with homework floating past.
void DrawMenuBackdrop(float time) {
    Camera2D cam{};
    cam.offset = {cfg::kScreenWidth * 0.5f, cfg::kScreenHeight * 0.5f};
    cam.target = {sinf(time * 0.07f) * 600.0f, -1500.0f + fmodf(time * 25.0f, 3000.0f)};
    cam.zoom = 1.0f;
    BeginMode2D(cam);
    render::DrawFloor(cam);
    const EnemyType kinds[] = {EnemyType::Worksheet, EnemyType::PopQuiz, EnemyType::Essay, EnemyType::Textbook};
    for (int i = 0; i < 9; ++i) {
        // Each piece of homework crawls across the screen on its own lane.
        float speed = 30.0f + 11.0f * (i % 4);
        float x = fmodf(time * speed + i * 397.0f, cfg::kScreenWidth + 200.0f) - 100.0f;
        float y = 60.0f + i * 75.0f + sinf(time * 1.3f + i) * 12.0f;
        Enemy e = MakeEnemy(kinds[i % 4], {0, 0}, 1.0f, 0);
        e.pos = GetScreenToWorld2D({x, y}, cam);
        render::DrawEnemy(e);
    }
    EndMode2D();
}

void DrawTitle(const char* title, float y, int size, Color color) {
    render::DrawTextCentered(title, {kCx + 4, y + 4}, size, Color{20, 15, 30, 200});
    render::DrawTextCentered(title, {kCx, y}, size, color);
}

}  // namespace

int Navigate(int& selected, int count, ButtonRectFn rect) {
    if (count <= 0) return -1;
    if (selected < 0 || selected >= count) selected = 0;
    const int before = selected;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
        selected = (selected + count - 1) % count;
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
        selected = (selected + 1) % count;
    }

    int activated = -1;
    const Vector2 mouse = GetMousePosition();
    const bool mouseMoved = GetMouseDelta().x != 0.0f || GetMouseDelta().y != 0.0f;
    for (int i = 0; i < count; ++i) {
        if (!CheckCollisionPointRec(mouse, rect(i))) continue;
        if (mouseMoved) selected = i;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) activated = i;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) activated = selected;

    if (selected != before || activated >= 0) audio::Play(audio::Sfx::MenuSelect);
    return activated;
}

Rectangle MainMenuButton(int index) { return {kCx - 160.0f, 318.0f + index * 68.0f, 320.0f, 54.0f}; }
Rectangle PauseButton(int index) { return RowButton(index, kPauseButtons, 590.0f, 236.0f, 54.0f, 28.0f); }
Rectangle EndButton(int index) { return RowButton(index, kEndButtons, 600.0f, 280.0f, 54.0f, 50.0f); }
Rectangle AchievementsBackButton() { return {kCx - 130.0f, 646.0f, 260.0f, 50.0f}; }

// ---------------------------------------------------------------------------

void DrawMainMenu(const Game& game) {
    DrawMenuBackdrop(game.menuTime);
    ui::DimScreen(120);

    const float bob = sinf(game.menuTime * 2.0f) * 6.0f;
    DrawTitle("HALLPASS HEROES", 170.0f + bob, 88, kGold);
    render::DrawTextCentered("Survive the semester. Your homework fights back.", {kCx, 250.0f}, 24, kText);

    const char* labels[kMainMenuButtons] = {"Start", "Achievements", "Settings", "Quit"};
    for (int i = 0; i < kMainMenuButtons; ++i) {
        ui::DrawButton(MainMenuButton(i), labels[i], game.menuSelection == i);
    }

    char buf[96];
    std::snprintf(buf, sizeof(buf), "Achievements unlocked: %d / %d", game.achievements.UnlockedCount(),
                  kAchievementCount);
    render::DrawTextCentered(buf, {kCx, 620.0f}, 20, kDim);
    render::DrawTextCentered(audio::IsMuted() ? "Arrows / WASD + Enter, or mouse     M: sound (muted)"
                                              : "Arrows / WASD + Enter, or mouse     M: mute",
                             {kCx, 690.0f}, 18, kDim);
}

void DrawAchievements(const Game& game) {
    DrawMenuBackdrop(game.menuTime);
    ui::DimScreen(190);

    DrawTitle("ACHIEVEMENTS", 60.0f, 56, kGold);
    char buf[160];
    std::snprintf(buf, sizeof(buf), "%d / %d unlocked", game.achievements.UnlockedCount(), kAchievementCount);
    render::DrawTextCentered(buf, {kCx, 108.0f}, 22, kText);

    constexpr int kCols = 4;
    constexpr float kW = 290.0f;
    constexpr float kH = 106.0f;
    constexpr float kGap = 14.0f;
    const float left = kCx - (kCols * kW + (kCols - 1) * kGap) * 0.5f;
    for (int i = 0; i < kAchievementCount; ++i) {
        const AchievementId id = static_cast<AchievementId>(i);
        const AchievementDef& def = GetAchievementDef(id);
        const bool unlocked = game.achievements.IsUnlocked(id);
        const bool hidden = def.secret && !unlocked;
        Rectangle r{left + (i % kCols) * (kW + kGap), 140.0f + (i / kCols) * (kH + kGap), kW, kH};

        const Color accent = def.secret ? Color{255, 110, 220, 255} : kGold;
        DrawRectangleRec(r, unlocked ? Color{40, 36, 26, 240} : Color{30, 30, 36, 230});
        DrawRectangleLinesEx(r, unlocked ? 3.0f : 2.0f, unlocked ? accent : Color{70, 70, 80, 255});

        // Badge: gold star when earned, grey padlock-ish circle when not.
        Vector2 badge{r.x + 34.0f, r.y + 40.0f};
        if (unlocked) {
            render::DrawStar(badge, 22.0f, 10.0f, 0.0f, accent);
        } else {
            DrawCircleV(badge, 20.0f, Color{55, 55, 62, 255});
            render::DrawTextCentered(hidden ? "?" : "-", badge, 24, Color{110, 110, 120, 255});
        }

        const int textX = static_cast<int>(r.x + 66.0f);
        const float textW = kW - 76.0f;
        const char* name = hidden ? "???" : def.name;
        int fs = 20;
        while (fs > 12 && MeasureText(name, fs) > textW) --fs;
        DrawText(name, textX, static_cast<int>(r.y + 14), fs, unlocked ? kText : Color{125, 125, 135, 255});

        // Description (or the cryptic hint for a locked secret), wrapped onto up to 3 lines.
        const char* body = hidden ? def.hint : def.description;
        Color bodyColor = unlocked ? Color{210, 210, 220, 255}
                                   : (hidden ? Color{185, 140, 190, 255} : Color{110, 110, 120, 255});
        float y = r.y + 42.0f;
        std::string line;
        std::string word;
        auto flush = [&]() {
            if (line.empty()) return;
            DrawText(line.c_str(), textX, static_cast<int>(y), 14, bodyColor);
            y += 18.0f;
            line.clear();
        };
        for (const char* c = body;; ++c) {
            if (*c == ' ' || *c == '\0') {
                std::string cand = line.empty() ? word : line + " " + word;
                if (!line.empty() && MeasureText(cand.c_str(), 14) > textW) {
                    flush();
                    line = word;
                } else {
                    line = cand;
                }
                word.clear();
                if (*c == '\0') break;
            } else {
                word += *c;
            }
        }
        flush();
        if (!unlocked && !hidden) {
            DrawText("LOCKED", static_cast<int>(r.x + r.width - 62), static_cast<int>(r.y + r.height - 20), 12,
                     Color{100, 100, 110, 255});
        }
    }

    ui::DrawButton(AchievementsBackButton(), "Back", game.menuSelection == 0);
}

void DrawSettings(const Game& game, bool overRun) {
    if (overRun) {
        ui::DimScreen(205);
    } else {
        DrawMenuBackdrop(game.menuTime);
        ui::DimScreen(190);
    }
    settings_menu::Draw(game.settingsPage, game.settings);
}

void DrawPause(const Game& game) {
    ui::DimScreen(175);
    DrawTitle("PAUSED", 100.0f, 64, kText);
    render::DrawTextCentered("Run so far", {kCx, 150.0f}, 20, kDim);
    ui::DrawRunStats(game, 210.0f);
    const char* labels[kPauseButtons] = {"Resume", "Settings", "Restart Run", "Main Menu"};
    for (int i = 0; i < kPauseButtons; ++i) ui::DrawButton(PauseButton(i), labels[i], game.menuSelection == i);
    render::DrawTextCentered("Esc: resume     M: mute", {kCx, 676.0f}, 18, kDim);
}

void DrawGameOver(const Game& game) {
    ui::DimScreen(215);
    DrawTitle("BURIED IN HOMEWORK", 150.0f, 56, Color{235, 70, 70, 255});
    render::DrawTextCentered("GAME OVER", {kCx, 205.0f}, 30, kText);
    ui::DrawRunStats(game, 270.0f);
    const char* labels[kEndButtons] = {"Try Again", "Main Menu"};
    for (int i = 0; i < kEndButtons; ++i) ui::DrawButton(EndButton(i), labels[i], game.menuSelection == i);
    render::DrawTextCentered("Enter: select     Esc: main menu", {kCx, 684.0f}, 18, kDim);
}

void DrawVictory(const Game& game) {
    if (game.InJungle()) {
        // Special victory for beating Jungle Ops: deep green with gold medals.
        DrawRectangle(0, 0, cfg::kScreenWidth, cfg::kScreenHeight, Color{12, 40, 20, 225});
        const float t = static_cast<float>(GetTime());
        for (int i = 0; i < 12; ++i) {
            float x = 60.0f + i * 106.0f;
            float y = 40.0f + 10.0f * sinf(t * 2.0f + i);
            render::DrawStar({x, y}, 14.0f, 6.0f, t * 0.5f + i, Color{250, 210, 80, 200});
        }
        DrawTitle("MISSION ACCOMPLISHED", 120.0f, 60, Color{170, 230, 110, 255});
        render::DrawTextCentered("You beat The Final Exam: Jungle Ops.", {kCx, 180.0f}, 28, Color{255, 215, 90, 255});
        render::DrawTextCentered("Operation Homework is complete. Nobody will believe this at school.", {kCx, 216.0f},
                                 22, kText);
    } else {
        ui::DimScreen(215);
        DrawTitle("YOU PASSED THE FINAL EXAM!", 150.0f, 52, Color{120, 230, 120, 255});
        render::DrawTextCentered("School's out. You survived the homework.", {kCx, 205.0f}, 26, kText);
    }
    ui::DrawRunStats(game, 270.0f);
    const char* labels[kEndButtons] = {"Play Again", "Main Menu"};
    for (int i = 0; i < kEndButtons; ++i) ui::DrawButton(EndButton(i), labels[i], game.menuSelection == i);
    render::DrawTextCentered("Enter: select     Esc: main menu", {kCx, 684.0f}, 18, kDim);
}

}  // namespace menu
