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

// Largest font size (up to `maxSize`) that fits `text` inside `width`.
int FitFont(const char* text, int maxSize, float width) {
    int fs = maxSize;
    while (fs > 10 && MeasureText(text, fs) > width) --fs;
    return fs;
}

constexpr Color kGold{250, 210, 80, 255};
constexpr Color kMet{120, 225, 120, 255};
constexpr Color kHint{175, 190, 230, 255};
constexpr Color kReroll{90, 220, 230, 255};

Color TierColor(ItemTier tier) {
    switch (tier) {
        case ItemTier::Combo: return kGold;
        case ItemTier::Ultimate: return Color{255, 110, 220, 255};
        case ItemTier::Base: break;
    }
    return kText;
}

}  // namespace

void DimScreen(unsigned char alpha) {
    DrawRectangle(0, 0, cfg::kScreenWidth, cfg::kScreenHeight, Color{0, 0, 0, alpha});
}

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
        std::snprintf(buf, sizeof(buf), game.InJungle() ? "JUNGLE OPS BEGINS IN %d" : "THE FINAL EXAM BEGINS IN %d",
                      secs);
        bool blink = static_cast<int>(game.runTime * 4.0f) % 2 == 0;
        render::DrawTextCentered(buf, {cfg::kScreenWidth * 0.5f, 80}, 28,
                                 blink ? Color{240, 60, 60, 255} : Color{255, 200, 80, 255});
    }

    // Kills (top-right).
    std::snprintf(buf, sizeof(buf), "Kills: %d", game.kills);
    int w = MeasureText(buf, 22);
    DrawRectangle(cfg::kScreenWidth - w - 32, 22, w + 20, 32, kPanel);
    DrawText(buf, cfg::kScreenWidth - w - 22, 28, 22, kText);

    // Stored re-rolls (under the kill count).
    std::snprintf(buf, sizeof(buf), "Re-rolls: %d", game.rerolls);
    w = MeasureText(buf, 18);
    DrawRectangle(cfg::kScreenWidth - w - 32, 58, w + 20, 26, kPanel);
    DrawText(buf, cfg::kScreenWidth - w - 22, 62, 18, game.rerolls > 0 ? kReroll : Color{150, 150, 165, 255});

    // Magnet pull time left (under the re-roll counter).
    int sideY = 90;
    if (game.magnetTimer > 0.0f) {
        Rectangle bar{static_cast<float>(cfg::kScreenWidth) - 172.0f, static_cast<float>(sideY), 156.0f, 20.0f};
        DrawBar(bar, game.magnetTimer / Game::kMagnetDuration, Color{230, 70, 80, 255}, Color{60, 20, 25, 230});
        DrawText("MAGNET", static_cast<int>(bar.x + 8), static_cast<int>(bar.y + 3), 14, kText);
        sideY += 28;
    }
    if (game.InJungle()) {
        const char* tag = "OPERATION HOMEWORK";
        int tw = MeasureText(tag, 16);
        DrawRectangle(cfg::kScreenWidth - tw - 32, sideY, tw + 20, 24, Color{30, 60, 30, 220});
        DrawText(tag, cfg::kScreenWidth - tw - 22, sideY + 4, 16, Color{170, 230, 120, 255});
    }

    // Item slots (bottom-left): weapons, combos and passives share them.
    int y = cfg::kScreenHeight - 36;
    auto slotRow = [&](const ItemInfo& info, int level, bool maxed, const char* badge, Color badgeColor) {
        if (badge) std::snprintf(buf, sizeof(buf), "%s", info.name);
        else std::snprintf(buf, sizeof(buf), "%s  Lv %d", info.name, level);
        int tw = MeasureText(buf, 18);
        int bw = badge ? MeasureText(badge, 14) + 10 : 0;
        DrawRectangle(12, y - 4, tw + bw + 26, 26, kPanel);
        DrawRectangle(16, y, 6, 18, info.color);
        DrawText(buf, 28, y, 18, maxed ? Color{255, 230, 120, 255} : kText);
        if (badge) {
            DrawRectangle(28 + tw + 6, y + 1, bw, 16, badgeColor);
            DrawText(badge, 28 + tw + 11, y + 2, 14, Color{25, 20, 30, 255});
        }
        y -= 30;
    };
    for (int i = kPassiveCount - 1; i >= 0; --i) {
        int lvl = game.passiveLevels[i];
        if (lvl <= 0 || game.passiveAbsorbed[i]) continue;
        slotRow(GetPassiveInfo(static_cast<PassiveId>(i)), lvl, lvl >= kItemMaxLevel, nullptr, kText);
    }
    for (auto it = game.weapons.rbegin(); it != game.weapons.rend(); ++it) {
        const Weapon& weapon = **it;
        ItemTier tier = GetWeaponTier(weapon.Id());
        const char* badge = tier == ItemTier::Combo ? "COMBO" : (tier == ItemTier::Ultimate ? "ULTIMATE" : nullptr);
        slotRow(GetWeaponInfo(weapon.Id()), weapon.Level(), weapon.IsMaxLevel(), badge, TierColor(tier));
    }
    std::snprintf(buf, sizeof(buf), "Slots %d/%d", game.SlotsUsed(), game.SlotCount());
    DrawRectangle(12, y + 2, MeasureText(buf, 14) + 12, 18, kPanel);
    DrawText(buf, 18, y + 4, 14, game.SlotFree() ? Color{200, 200, 210, 255} : Color{255, 170, 90, 255});

    // Merged passives keep working without a slot (bottom-right).
    y = cfg::kScreenHeight - 36;
    auto bonusRow = [&](const char* text, Color accent) {
        int tw = MeasureText(text, 16);
        int x = cfg::kScreenWidth - tw - 28;
        DrawRectangle(x - 14, y - 4, tw + 30, 24, kPanel);
        DrawRectangle(x - 10, y, 6, 16, accent);
        DrawText(text, x + 2, y, 16, Color{200, 200, 215, 255});
        y -= 28;
    };
    bool anyBonus = false;
    if (game.extraCredit > 0) {
        std::snprintf(buf, sizeof(buf), "Extra Credit x%d  (+%d%% dmg)", game.extraCredit,
                      static_cast<int>(game.extraCredit * kExtraCreditDamage * 100.0f + 0.5f));
        bonusRow(buf, Color{255, 200, 90, 255});
        anyBonus = true;
    }
    for (int i = 0; i < kPassiveCount; ++i) {
        if (!game.passiveAbsorbed[i]) continue;
        const ItemInfo& info = GetPassiveInfo(static_cast<PassiveId>(i));
        std::snprintf(buf, sizeof(buf), "%s Lv %d (merged)", info.name, game.passiveLevels[i]);
        bonusRow(buf, info.color);
        anyBonus = true;
    }
    if (anyBonus) {
        const char* hdr = "Bonuses (no slot)";
        int hw = MeasureText(hdr, 14);
        DrawRectangle(cfg::kScreenWidth - hw - 28, y + 2, hw + 12, 18, kPanel);
        DrawText(hdr, cfg::kScreenWidth - hw - 22, y + 4, 14, Color{200, 200, 210, 255});
    }
}

Rectangle LevelUpCardRect(int index, int count) {
    const float w = 320.0f;
    const float h = 440.0f;
    const float gap = 30.0f;
    float total = count * w + (count - 1) * gap;
    float x0 = (cfg::kScreenWidth - total) * 0.5f;
    return {x0 + index * (w + gap), 150.0f, w, h};
}

Rectangle LevelUpSkipRect() { return {cfg::kScreenWidth * 0.5f - 300.0f, 640.0f, 280.0f, 46.0f}; }
Rectangle LevelUpRerollRect() { return {cfg::kScreenWidth * 0.5f + 20.0f, 640.0f, 280.0f, 46.0f}; }

namespace {

// Bottom panel of a card. Combo cards list what gets merged (the combo is
// already ready, so nothing is spoiled). Item cards show their flavor hint,
// never a recipe or ingredient progress.
void DrawCardBottomPanel(const LevelUpChoice& choice, Rectangle r) {
    Rectangle panel{r.x + 12, r.y + 282, r.width - 24, r.height - 294};
    const float textW = panel.width - 16;
    const float x = panel.x + 8;
    float y = panel.y + 8;

    if (choice.kind == LevelUpChoice::Kind::Combo) {
        int recipeCount = 0;
        const Recipe& recipe = GetRecipes(&recipeCount)[choice.id];
        DrawRectangleRec(panel, Color{60, 50, 20, 200});
        char buf[128];
        std::snprintf(buf, sizeof(buf), "Merges %s + %s", GetIngredientInfo(recipe.a).name,
                      GetIngredientInfo(recipe.b).name);
        DrawText(buf, static_cast<int>(x), static_cast<int>(y), FitFont(buf, 16, textW), kGold);
        y += 22;
        const char* note = recipe.b.passive ? "Frees 1 slot. Passive keeps its effect." : "Frees up 1 item slot.";
        DrawText(note, static_cast<int>(x), static_cast<int>(y), FitFont(note, 16, textW), kMet);
        y += 30;
        // A combo's own hint points toward its ultimate.
        if (const char* hint = GetWeaponInfo(recipe.result).hint) {
            std::snprintf(buf, sizeof(buf), "\"%s\"", hint);
            DrawWrappedText(buf, {x, y, textW, panel.y + panel.height - y}, 16, kHint);
        }
        return;
    }

    if (const char* hint = GetChoiceHint(choice)) {
        DrawRectangleRec(panel, Color{20, 20, 32, 200});
        char quote[200];
        std::snprintf(quote, sizeof(quote), "\"%s\"", hint);
        DrawWrappedText(quote, {x, y + 10, textW, panel.height - 20}, 17, kHint);
    }
}

// One Skip / Re-roll button.
void DrawPickerButton(Rectangle r, const char* label, bool enabled, Color accent) {
    const bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, hover ? Color{55, 55, 80, 245} : Color{32, 32, 48, 240});
    DrawRectangleLinesEx(r, hover ? 3.0f : 2.0f, enabled ? accent : Color{70, 70, 85, 255});
    render::DrawTextCentered(label, {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, FitFont(label, 20, r.width - 16),
                             enabled ? kText : Color{110, 110, 125, 255});
}

}  // namespace

void DrawLevelUp(const Game& game) {
    DimScreen(170);
    render::DrawTextCentered("LEVEL UP!", {cfg::kScreenWidth * 0.5f, 70}, 56, kGold);
    render::DrawTextCentered("Pick one:  1 / 2 / 3,  arrows + Enter,  or click", {cfg::kScreenWidth * 0.5f, 118},
                             20, Color{210, 210, 220, 255});

    const float time = static_cast<float>(GetTime());
    const int count = static_cast<int>(game.choices.size());
    for (int i = 0; i < count; ++i) {
        const LevelUpChoice& choice = game.choices[i];
        const ItemInfo& info = GetChoiceInfo(choice);
        const bool isCombo = choice.kind == LevelUpChoice::Kind::Combo;
        const bool isFiller =
            choice.kind == LevelUpChoice::Kind::Snack || choice.kind == LevelUpChoice::Kind::ExtraCredit;
        ItemTier tier = ItemTier::Base;
        if (isCombo) {
            int n = 0;
            tier = GetWeaponTier(GetRecipes(&n)[choice.id].result);
        }

        Rectangle r = LevelUpCardRect(i, count);
        bool selected = i == game.selectedChoice;
        if (selected) r = {r.x - 6, r.y - 10, r.width + 12, r.height + 12};

        if (isCombo) {
            // Pulsing glow so combos stand out.
            float pulse = 0.5f + 0.5f * sinf(time * 6.0f);
            Color glow = ColorAlpha(TierColor(tier), 0.25f + 0.35f * pulse);
            DrawRectangleRec({r.x - 10, r.y - 10, r.width + 20, r.height + 20}, glow);
        }
        DrawRectangleRec(r, selected ? Color{50, 50, 75, 245} : Color{32, 32, 48, 240});
        DrawRectangleRec({r.x, r.y, r.width, 10}, info.color);
        Color border = selected ? kGold : Color{90, 90, 110, 255};
        if (isCombo) border = TierColor(tier);
        DrawRectangleLinesEx(r, selected || isCombo ? 4.0f : 2.0f, border);

        // Hotkey number.
        char key[12];
        std::snprintf(key, sizeof(key), "%d", i + 1);
        DrawText(key, static_cast<int>(r.x + 12), static_cast<int>(r.y + 18), 20, Color{150, 150, 170, 255});

        // Icon placeholder: colored badge with initials (swap for a sprite later).
        Vector2 iconC{r.x + r.width * 0.5f, r.y + 64};
        if (isCombo) DrawCircleV(iconC, 42, TierColor(tier));
        DrawCircleV(iconC, 36, info.color);
        DrawCircleLinesV(iconC, 36, Color{15, 15, 20, 255});
        char initials[3] = {info.name[0], 0, 0};
        const char* space = std::strchr(info.name, ' ');
        if (space && space[1]) initials[1] = space[1];
        render::DrawTextCentered(initials, iconC, 30, Color{20, 20, 30, 255});

        render::DrawTextCentered(info.name, {iconC.x, r.y + 122}, FitFont(info.name, 26, r.width - 24), kText);

        const char* tag;
        char lvlBuf[32];
        Color tagColor = kMet;
        if (isCombo) {
            tag = tier == ItemTier::Ultimate ? "ULTIMATE UNLOCKED!" : "COMBO UNLOCKED!";
            tagColor = TierColor(tier);
        } else if (choice.kind == LevelUpChoice::Kind::Snack) {
            tag = "HEAL";
        } else if (choice.kind == LevelUpChoice::Kind::ExtraCredit) {
            tag = "BONUS";
            tagColor = kGold;
        } else if (choice.nextLevel == 1) {
            tag = choice.kind == LevelUpChoice::Kind::Weapon ? "NEW WEAPON" : "NEW PASSIVE";
            tagColor = kGold;
        } else {
            const char* maxNote = choice.nextLevel >= kItemMaxLevel ? "  MAX" : "";
            std::snprintf(lvlBuf, sizeof(lvlBuf), "Lv %d  >  Lv %d%s", choice.nextLevel - 1, choice.nextLevel, maxNote);
            tag = lvlBuf;
        }
        if (info.cursed) tagColor = Color{220, 90, 220, 255};
        render::DrawTextCentered(tag, {iconC.x, r.y + 152}, isCombo ? 22 : 20, tagColor);

        DrawWrappedText(GetChoiceDescription(choice), {r.x + 20, r.y + 176, r.width - 40, 100}, 18,
                        Color{215, 215, 225, 255});

        if (isFiller) {
            DrawWrappedText("Everything you own is maxed out.", {r.x + 20, r.y + 300, r.width - 40, 60}, 16,
                            Color{160, 160, 175, 255});
        } else {
            DrawCardBottomPanel(choice, r);
        }
    }

    // Slot status under the cards.
    char buf[96];
    if (game.SlotFree()) {
        std::snprintf(buf, sizeof(buf), "Item slots: %d / %d", game.SlotsUsed(), game.SlotCount());
        render::DrawTextCentered(buf, {cfg::kScreenWidth * 0.5f, 614}, 18, Color{200, 200, 210, 255});
    } else {
        std::snprintf(buf, sizeof(buf), "Item slots full (%d / %d): only upgrades and combos are offered",
                      game.SlotsUsed(), game.SlotCount());
        render::DrawTextCentered(buf, {cfg::kScreenWidth * 0.5f, 614}, 18, Color{255, 170, 90, 255});
    }

    // Skip and Re-roll.
    std::snprintf(buf, sizeof(buf), "[X] Skip  (%d left)", game.skipsLeft);
    DrawPickerButton(LevelUpSkipRect(), buf, game.CanSkip(), Color{230, 120, 110, 255});
    std::snprintf(buf, sizeof(buf), "[R] Re-roll  (%d)", game.rerolls);
    DrawPickerButton(LevelUpRerollRect(), buf, game.CanReroll(), kReroll);
    render::DrawTextCentered("Skipping gives nothing. Re-rolls are rare drops.", {cfg::kScreenWidth * 0.5f, 702}, 14,
                             Color{150, 150, 165, 255});
}

void DrawComboBanner(const Game& game) {
    const float t = game.banner.timer;
    if (t <= 0.0f) return;
    const float elapsed = Game::kBannerDuration - t;
    // Fade in quickly, fade out over the last half second.
    float alpha = fminf(1.0f, fminf(elapsed / 0.2f, t / 0.5f));
    float slide = (1.0f - fminf(1.0f, elapsed / 0.25f)) * -40.0f;

    const ItemInfo& info = GetWeaponInfo(game.banner.id);
    const bool ultimate = GetWeaponTier(game.banner.id) == ItemTier::Ultimate;
    const Color accent = TierColor(ultimate ? ItemTier::Ultimate : ItemTier::Combo);
    const float cx = cfg::kScreenWidth * 0.5f;
    Rectangle box{cx - 380, 120 + slide, 760, info.flavor ? 128.0f : 100.0f};

    DrawRectangleRec(box, ColorAlpha(Color{20, 15, 30, 255}, 0.88f * alpha));
    DrawRectangleRec({box.x, box.y, box.width, 6}, ColorAlpha(accent, alpha));
    DrawRectangleLinesEx(box, 3.0f, ColorAlpha(accent, alpha));
    render::DrawTextCentered(ultimate ? "ULTIMATE UNLOCKED!" : "COMBO UNLOCKED!", {cx, box.y + 26}, 24,
                             ColorAlpha(accent, alpha));
    render::DrawTextCentered(info.name, {cx, box.y + 62}, FitFont(info.name, 40, box.width - 40),
                             ColorAlpha(info.color, alpha));
    if (info.flavor) {
        char quote[160];
        std::snprintf(quote, sizeof(quote), "\"%s\"", info.flavor);
        render::DrawTextCentered(quote, {cx, box.y + 104}, FitFont(quote, 20, box.width - 40),
                                 ColorAlpha(Color{230, 230, 240, 255}, alpha));
    }
}

void DrawSecretTransition(const Game& game) {
    if (!game.SecretTransitionActive()) return;
    const float total = Game::kSecretTransitionDuration;
    const float elapsed = total - game.secretTransition;
    // Fade to jungle green, hold, fade back in on the new map.
    float cover;
    if (elapsed < total * 0.4f) cover = elapsed / (total * 0.4f);
    else if (elapsed < total * 0.6f) cover = 1.0f;
    else cover = 1.0f - (elapsed - total * 0.6f) / (total * 0.4f);
    cover = fmaxf(0.0f, fminf(1.0f, cover));

    DrawRectangle(0, 0, cfg::kScreenWidth, cfg::kScreenHeight, ColorAlpha(Color{14, 34, 18, 255}, cover));
    // Foliage closing in from both sides.
    const float cy = cfg::kScreenHeight * 0.5f;
    for (int i = 0; i < 9; ++i) {
        float y = i * (cfg::kScreenHeight / 8.0f);
        float reach = cover * (cfg::kScreenWidth * 0.32f) + (i % 2) * 30.0f * cover;
        Color leaf = (i % 2) ? Color{40, 110, 50, 255} : Color{60, 140, 60, 255};
        DrawTriangle({0, y - 70}, {0, y + 70}, {reach, y}, leaf);
        DrawTriangle({static_cast<float>(cfg::kScreenWidth), y - 70}, {cfg::kScreenWidth - reach, y},
                     {static_cast<float>(cfg::kScreenWidth), y + 70}, leaf);
    }

    const float textA = fmaxf(0.0f, fminf(1.0f, (cover - 0.3f) / 0.5f));
    const float cx = cfg::kScreenWidth * 0.5f;
    const float pulse = 1.0f + 0.04f * sinf(static_cast<float>(GetTime()) * 8.0f);
    render::DrawTextCentered("OPERATION HOMEWORK", {cx + 4, cy - 26 + 4}, static_cast<int>(72 * pulse),
                             ColorAlpha(BLACK, textA * 0.6f));
    render::DrawTextCentered("OPERATION HOMEWORK", {cx, cy - 26}, static_cast<int>(72 * pulse),
                             ColorAlpha(Color{170, 230, 110, 255}, textA));
    render::DrawTextCentered("SECRET STAGE UNLOCKED", {cx, cy + 40}, 28, ColorAlpha(Color{255, 215, 90, 255}, textA));
}

void DrawSecretBanner(const Game& game) {
    const float t = game.secretBannerTimer;
    if (t <= 0.0f) return;
    const float elapsed = Game::kSecretBannerDuration - t;
    float alpha = fminf(1.0f, fminf(elapsed / 0.3f, t / 0.6f));
    const float cx = cfg::kScreenWidth * 0.5f;
    Rectangle box{cx - 400, 112, 800, 120};
    DrawRectangleRec(box, ColorAlpha(Color{16, 36, 20, 255}, 0.9f * alpha));
    DrawRectangleRec({box.x, box.y, box.width, 6}, ColorAlpha(Color{120, 200, 80, 255}, alpha));
    DrawRectangleLinesEx(box, 3.0f, ColorAlpha(Color{120, 200, 80, 255}, alpha));
    render::DrawTextCentered("MISSION: SURVIVE THE JUNGLE", {cx, box.y + 30}, 32,
                             ColorAlpha(Color{170, 230, 110, 255}, alpha));
    render::DrawTextCentered("The homework is armed with paper and wearing bandanas.", {cx, box.y + 68}, 20,
                             ColorAlpha(kText, alpha));
    char buf[96];
    std::string when = FormatTime(Spawner::kBossTime);
    std::snprintf(buf, sizeof(buf), "The Final Exam: Jungle Ops arrives at %s.", when.c_str());
    render::DrawTextCentered(buf, {cx, box.y + 96}, 20, ColorAlpha(Color{255, 200, 90, 255}, alpha));
}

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
        if (GetWeaponTier(w->Id()) == ItemTier::Base) std::snprintf(buf, sizeof(buf), "%s  Lv %d", w->Name(), w->Level());
        else std::snprintf(buf, sizeof(buf), "%s  (%s)", w->Name(),
                           GetWeaponTier(w->Id()) == ItemTier::Ultimate ? "ULTIMATE" : "COMBO");
        render::DrawTextCentered(buf, {cx - 170, wy}, FitFont(buf, 20, 330), GetWeaponInfo(w->Id()).color);
        wy += 24;
    }
    float py = y + 28;
    for (int i = 0; i < kPassiveCount; ++i) {
        if (game.passiveLevels[i] <= 0) continue;
        const ItemInfo& info = GetPassiveInfo(static_cast<PassiveId>(i));
        std::snprintf(buf, sizeof(buf), "%s  Lv %d%s", info.name, game.passiveLevels[i],
                      game.passiveAbsorbed[i] ? " (merged)" : "");
        render::DrawTextCentered(buf, {cx + 170, py}, 20, info.color);
        py += 24;
    }
    if (py == y + 28) render::DrawTextCentered("(none)", {cx + 170, py}, 20, Color{150, 150, 160, 255});
}

void DrawButton(Rectangle r, const char* label, bool selected) {
    const Color accent{250, 210, 80, 255};
    DrawRectangleRec(r, selected ? Color{60, 50, 25, 245} : Color{28, 28, 40, 235});
    DrawRectangleLinesEx(r, selected ? 3.0f : 2.0f, selected ? accent : Color{95, 95, 115, 255});
    if (selected) {
        // Little pencil-tip arrow pointing at the highlighted button.
        float cy = r.y + r.height * 0.5f;
        DrawTriangle({r.x - 22, cy - 9}, {r.x - 22, cy + 9}, {r.x - 8, cy}, accent);
    }
    int fs = FitFont(label, 26, r.width - 20);
    render::DrawTextCentered(label, {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, fs,
                             selected ? accent : kText);
}

void DrawHurtFlash(const Game& game) {
    if (game.hurtFlash <= 0.0f) return;
    const float a = fminf(1.0f, game.hurtFlash / 0.3f) * 0.45f;
    const Color edge = ColorAlpha(Color{220, 20, 20, 255}, a);
    const Color clear{220, 20, 20, 0};
    const int w = cfg::kScreenWidth;
    const int h = cfg::kScreenHeight;
    const int t = 90;
    DrawRectangleGradientV(0, 0, w, t, edge, clear);
    DrawRectangleGradientV(0, h - t, w, t, clear, edge);
    DrawRectangleGradientH(0, 0, t, h, edge, clear);
    DrawRectangleGradientH(w - t, 0, t, h, clear, edge);
}

void DrawAchievementToast(const Game& game) {
    if (game.toastQueue.empty()) return;
    const AchievementDef& def = GetAchievementDef(game.toastQueue.front());
    const float t = game.toastTimer;
    const float left = Game::kToastDuration - t;
    // Slide in from the right, slide back out at the end.
    float in = fminf(1.0f, fminf(t / 0.25f, left / 0.25f));
    const float w = 360.0f;
    // Under the kill / re-roll counters in play; top corner over menus and end screens.
    const float top = game.state == GameState::Playing ? 96.0f : 12.0f;
    Rectangle box{cfg::kScreenWidth - (w + 16.0f) * in, top, w, 66.0f};
    DrawRectangleRec(box, Color{25, 22, 35, 240});
    DrawRectangleLinesEx(box, 2.0f, kGold);
    render::DrawStar({box.x + 32, box.y + 33}, 20.0f, 9.0f, static_cast<float>(GetTime()), kGold);
    DrawText(def.secret ? "SECRET ACHIEVEMENT!" : "ACHIEVEMENT UNLOCKED", static_cast<int>(box.x + 62),
             static_cast<int>(box.y + 10), 16, def.secret ? Color{255, 110, 220, 255} : kGold);
    DrawText(def.name, static_cast<int>(box.x + 62), static_cast<int>(box.y + 32), FitFont(def.name, 24, w - 76),
             kText);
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
