#include "ui.h"

#include <cstdio>
#include <cstring>

#include "config.h"
#include "game.h"
#include "render.h"
#include "util.h"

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

// Simple word wrap inside `box` using the default font.
void DrawWrappedText(const char* text, Rectangle box, int fontSize, Color color) {
    std::string line;
    std::string word;
    float y = box.y;
    auto flush = [&]() {
        if (!line.empty()) {
            DrawText(line.c_str(), static_cast<int>(box.x), static_cast<int>(y), fontSize, color);
            y += fontSize + 6;
            line.clear();
        }
    };
    for (const char* c = text;; ++c) {
        if (*c == ' ' || *c == '\0') {
            std::string candidate = line.empty() ? word : line + " " + word;
            if (!line.empty() && MeasureText(candidate.c_str(), fontSize) > box.width) {
                flush();
                line = word;
            } else {
                line = candidate;
            }
            word.clear();
            if (*c == '\0') break;
        } else {
            word += *c;
        }
    }
    flush();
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
    char buf[96];

    // XP bar across the very top.
    DrawBar({0, 0, static_cast<float>(cfg::kScreenWidth), 14}, static_cast<float>(p.xp) / p.xpToNext,
            Color{90, 170, 250, 255}, Color{20, 30, 50, 230});

    // HP bar (top-left, under the XP bar).
    DrawBar({16, 24, 260, 22}, p.hp / p.maxHp, Color{220, 60, 60, 255}, Color{70, 25, 25, 255});
    std::snprintf(buf, sizeof(buf), "HP %d / %d", static_cast<int>(p.hp + 0.999f), static_cast<int>(p.maxHp));
    DrawText(buf, 24, 27, 18, kText);

    // Level badge.
    std::snprintf(buf, sizeof(buf), "LV %d", p.level);
    DrawRectangle(16, 52, MeasureText(buf, 20) + 16, 26, kPanel);
    DrawText(buf, 24, 55, 20, Color{120, 200, 255, 255});

    // Dash readiness (only with Hall Pass).
    if (p.canDash) {
        float ready = p.dashCooldown <= 0.0f ? 1.0f : 1.0f - p.dashCooldown / p.dashCooldownMax;
        DrawBar({110, 56, 120, 18}, ready, Color{120, 220, 120, 255}, Color{30, 60, 30, 255});
        DrawText(p.dashCooldown <= 0.0f ? "DASH [Space]" : "DASH", 116, 58, 14, kText);
    }

    // Timer (top-center).
    std::string time = FormatTime(game.runTime);
    render::DrawTextCentered(time.c_str(), {cfg::kScreenWidth * 0.5f, 38}, 32, kText);

    // Boss HP bar, or a countdown warning just before it shows up.
    if (const Enemy* boss = game.FindBoss()) {
        Rectangle bar{cfg::kScreenWidth * 0.5f - 300, 66, 600, 20};
        DrawBar(bar, boss->hp / boss->maxHp, Color{200, 30, 40, 255}, Color{50, 15, 20, 230});
        render::DrawTextCentered(GetEnemyDef(boss->type).name, {cfg::kScreenWidth * 0.5f, bar.y + 10}, 16, kText);
    } else if (!game.spawner.BossSpawned() && game.runTime >= Spawner::kBossTime - 20.0f) {
        int secs = static_cast<int>(Spawner::kBossTime - game.runTime) + 1;
        std::snprintf(buf, sizeof(buf), "THE FINAL EXAM BEGINS IN %d", secs);
        bool blink = static_cast<int>(game.runTime * 4.0f) % 2 == 0;
        render::DrawTextCentered(buf, {cfg::kScreenWidth * 0.5f, 80}, 28,
                                 blink ? Color{240, 60, 60, 255} : Color{255, 200, 80, 255});
    }

    // Kills (top-right).
    std::snprintf(buf, sizeof(buf), "Kills: %d", game.kills);
    int w = MeasureText(buf, 22);
    DrawRectangle(cfg::kScreenWidth - w - 32, 22, w + 20, 32, kPanel);
    DrawText(buf, cfg::kScreenWidth - w - 22, 28, 22, kText);

    // Owned weapons (bottom-left) and passives (bottom-right).
    int y = cfg::kScreenHeight - 36;
    for (const auto& weapon : game.weapons) {
        const ItemInfo& info = GetWeaponInfo(weapon->Id());
        std::snprintf(buf, sizeof(buf), "%s  Lv %d", info.name, weapon->Level());
        int tw = MeasureText(buf, 18);
        DrawRectangle(12, y - 4, tw + 26, 26, kPanel);
        DrawRectangle(16, y, 6, 18, info.color);
        DrawText(buf, 28, y, 18, weapon->IsMaxLevel() ? Color{255, 230, 120, 255} : kText);
        y -= 30;
    }
    std::snprintf(buf, sizeof(buf), "Weapons %d/%d", static_cast<int>(game.weapons.size()), game.WeaponSlots());
    DrawRectangle(12, y + 2, MeasureText(buf, 14) + 12, 18, kPanel);
    DrawText(buf, 18, y + 4, 14, Color{200, 200, 210, 255});

    y = cfg::kScreenHeight - 36;
    for (int i = 0; i < kPassiveCount; ++i) {
        int lvl = game.passiveLevels[i];
        if (lvl <= 0) continue;
        const ItemInfo& info = GetPassiveInfo(static_cast<PassiveId>(i));
        std::snprintf(buf, sizeof(buf), "%s  Lv %d", info.name, lvl);
        int tw = MeasureText(buf, 18);
        int x = cfg::kScreenWidth - tw - 28;
        DrawRectangle(x - 14, y - 4, tw + 30, 26, kPanel);
        DrawRectangle(x - 10, y, 6, 18, info.color);
        DrawText(buf, x + 2, y, 18, lvl >= kItemMaxLevel ? Color{255, 230, 120, 255} : kText);
        y -= 30;
    }
}

Rectangle LevelUpCardRect(int index, int count) {
    const float w = 300.0f;
    const float h = 340.0f;
    const float gap = 36.0f;
    float total = count * w + (count - 1) * gap;
    float x0 = (cfg::kScreenWidth - total) * 0.5f;
    return {x0 + index * (w + gap), 200.0f, w, h};
}

void DrawLevelUp(const Game& game) {
    DimScreen(160);
    render::DrawTextCentered("LEVEL UP!", {cfg::kScreenWidth * 0.5f, 110}, 56, Color{250, 210, 80, 255});
    render::DrawTextCentered("Pick one:  1 / 2 / 3,  arrows + Enter,  or click", {cfg::kScreenWidth * 0.5f, 160},
                             20, Color{210, 210, 220, 255});

    const int count = static_cast<int>(game.choices.size());
    for (int i = 0; i < count; ++i) {
        const LevelUpChoice& choice = game.choices[i];
        const ItemInfo& info = GetChoiceInfo(choice);
        Rectangle r = LevelUpCardRect(i, count);
        bool selected = i == game.selectedChoice;
        if (selected) r = {r.x - 6, r.y - 10, r.width + 12, r.height + 12};

        DrawRectangleRec(r, selected ? Color{50, 50, 75, 245} : Color{32, 32, 48, 235});
        DrawRectangleRec({r.x, r.y, r.width, 10}, info.color);
        DrawRectangleLinesEx(r, selected ? 4.0f : 2.0f, selected ? Color{250, 210, 80, 255} : Color{90, 90, 110, 255});

        // Hotkey number.
        char key[12];
        std::snprintf(key, sizeof(key), "%d", i + 1);
        DrawText(key, static_cast<int>(r.x + 12), static_cast<int>(r.y + 18), 20, Color{150, 150, 170, 255});

        // Icon placeholder: colored badge with initials (swap for a sprite later).
        Vector2 iconC{r.x + r.width * 0.5f, r.y + 80};
        DrawCircleV(iconC, 38, info.color);
        DrawCircleLinesV(iconC, 38, Color{15, 15, 20, 255});
        char initials[3] = {info.name[0], 0, 0};
        const char* space = std::strchr(info.name, ' ');
        if (space && space[1]) initials[1] = space[1];
        render::DrawTextCentered(initials, iconC, 30, Color{20, 20, 30, 255});

        render::DrawTextCentered(info.name, {iconC.x, r.y + 145}, 26, kText);

        const char* tag;
        char lvlBuf[32];
        Color tagColor{120, 220, 120, 255};
        if (choice.kind == LevelUpChoice::Kind::Snack) {
            tag = "HEAL";
        } else if (choice.nextLevel == 1) {
            tag = choice.kind == LevelUpChoice::Kind::Weapon ? "NEW WEAPON" : "NEW PASSIVE";
            tagColor = Color{250, 210, 80, 255};
        } else {
            std::snprintf(lvlBuf, sizeof(lvlBuf), "Lv %d  >  Lv %d", choice.nextLevel - 1, choice.nextLevel);
            tag = lvlBuf;
        }
        if (info.cursed) tagColor = Color{220, 90, 220, 255};
        render::DrawTextCentered(tag, {iconC.x, r.y + 178}, 20, tagColor);

        DrawWrappedText(GetChoiceDescription(choice), {r.x + 20, r.y + 210, r.width - 40, r.height - 220}, 20,
                        Color{215, 215, 225, 255});
    }
}

// Time, kills, level and owned items, centered under `top`.
void DrawRunStats(const Game& game, float top) {
    const float cx = cfg::kScreenWidth * 0.5f;
    DrawRectangleRec({cx - 380, top - 30, 760, 330}, Color{20, 20, 30, 235});
    DrawRectangleLinesEx({cx - 380, top - 30, 760, 330}, 2.0f, Color{90, 90, 110, 255});
    char buf[96];
    std::string time = FormatTime(game.runTime);
    std::snprintf(buf, sizeof(buf), "Time: %s     Kills: %d     Level: %d", time.c_str(), game.kills,
                  game.player.level);
    render::DrawTextCentered(buf, {cx, top}, 26, kText);

    // Weapons in the left column, passives in the right.
    float y = top + 45;
    render::DrawTextCentered("WEAPONS", {cx - 170, y}, 20, Color{250, 210, 80, 255});
    render::DrawTextCentered("PASSIVES", {cx + 170, y}, 20, Color{250, 210, 80, 255});
    float wy = y + 28;
    for (const auto& w : game.weapons) {
        std::snprintf(buf, sizeof(buf), "%s  Lv %d", w->Name(), w->Level());
        render::DrawTextCentered(buf, {cx - 170, wy}, 20, GetWeaponInfo(w->Id()).color);
        wy += 24;
    }
    float py = y + 28;
    for (int i = 0; i < kPassiveCount; ++i) {
        if (game.passiveLevels[i] <= 0) continue;
        const ItemInfo& info = GetPassiveInfo(static_cast<PassiveId>(i));
        std::snprintf(buf, sizeof(buf), "%s  Lv %d", info.name, game.passiveLevels[i]);
        render::DrawTextCentered(buf, {cx + 170, py}, 20, info.color);
        py += 24;
    }
    if (py == y + 28) render::DrawTextCentered("(none)", {cx + 170, py}, 20, Color{150, 150, 160, 255});
}

void DrawPauseOverlay() {
    DimScreen(150);
    Vector2 c{cfg::kScreenWidth * 0.5f, cfg::kScreenHeight * 0.5f};
    render::DrawTextCentered("PAUSED", {c.x, c.y - 20}, 60, kText);
    render::DrawTextCentered("Press Esc to resume", {c.x, c.y + 40}, 22, Color{200, 200, 210, 255});
}

void DrawGameOver(const Game& game) {
    DimScreen(215);
    const float cx = cfg::kScreenWidth * 0.5f;
    render::DrawTextCentered("BURIED IN HOMEWORK", {cx, 150}, 56, Color{235, 70, 70, 255});
    render::DrawTextCentered("GAME OVER", {cx, 205}, 30, kText);
    DrawRunStats(game, 270);
    render::DrawTextCentered("Press Enter to try again", {cx, 640}, 24, Color{250, 210, 80, 255});
}

void DrawVictory(const Game& game) {
    DimScreen(215);
    const float cx = cfg::kScreenWidth * 0.5f;
    render::DrawTextCentered("YOU PASSED THE FINAL EXAM!", {cx, 150}, 52, Color{120, 230, 120, 255});
    render::DrawTextCentered("School's out. You survived the homework.", {cx, 205}, 26, kText);
    DrawRunStats(game, 270);
    render::DrawTextCentered("Press Enter to play again", {cx, 640}, 24, Color{250, 210, 80, 255});
}

void DrawOffscreenMarkers(const Game& game) {
    if (game.state != GameState::Playing && game.state != GameState::Paused) return;
    const float margin = 30.0f;
    const Vector2 center{cfg::kScreenWidth * 0.5f, cfg::kScreenHeight * 0.5f};

    auto marker = [&](Vector2 world, Color color, const char* label) {
        Vector2 sp = GetWorldToScreen2D(world, game.camera);
        if (sp.x >= 0 && sp.x <= cfg::kScreenWidth && sp.y >= 0 && sp.y <= cfg::kScreenHeight) return;
        Vector2 dir = util::SafeNormalize(Vector2Subtract(sp, center));
        // Scale the direction until it touches the screen border (minus margin).
        float sx = dir.x != 0.0f ? (center.x - margin) / fabsf(dir.x) : 1e9f;
        float sy = dir.y != 0.0f ? (center.y - margin) / fabsf(dir.y) : 1e9f;
        Vector2 p = Vector2Add(center, Vector2Scale(dir, fminf(sx, sy)));
        p.y = fmaxf(p.y, 110.0f);  // keep clear of the timer / boss bar
        Vector2 side{-dir.y, dir.x};
        Vector2 tip = Vector2Add(p, Vector2Scale(dir, 14.0f));
        Vector2 l = Vector2Add(p, Vector2Scale(side, 10.0f));
        Vector2 r = Vector2Subtract(p, Vector2Scale(side, 10.0f));
        DrawTriangle(tip, r, l, color);
        DrawTriangle(tip, l, r, color);
        render::DrawTextCentered(label, Vector2Subtract(p, Vector2Scale(dir, 18.0f)), 14, color);
    };

    for (const Chest& chest : game.chests) marker(chest.pos, GOLD, "CHEST");
    for (const Enemy& e : game.enemies) {
        if (e.IsBoss()) marker(e.pos, Color{240, 60, 60, 255}, "BOSS");
        else if (e.IsElite()) marker(e.pos, Color{255, 160, 60, 255}, "ELITE");
    }
}

}  // namespace ui
