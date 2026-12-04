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
constexpr Color kPartial{240, 200, 90, 255};
constexpr Color kMissing{150, 150, 165, 255};

Color TierColor(ItemTier tier) {
    switch (tier) {
        case ItemTier::Combo: return kGold;
        case ItemTier::Ultimate: return Color{255, 110, 220, 255};
        case ItemTier::Base: break;
    }
    return kText;
}

// Level an ingredient will have once `choice` is picked.
int LevelAfterPick(const Game& game, const Ingredient& ing, const LevelUpChoice& choice) {
    const bool sameKind = (choice.kind == LevelUpChoice::Kind::Passive && ing.passive) ||
                          (choice.kind == LevelUpChoice::Kind::Weapon && !ing.passive);
    if (sameKind && choice.id == ing.id) return choice.nextLevel;
    return game.IngredientLevel(ing);
}

bool IsIngredientOf(const Ingredient& ing, const LevelUpChoice& choice) {
    if (choice.kind == LevelUpChoice::Kind::Weapon) return !ing.passive && ing.id == choice.id;
    if (choice.kind == LevelUpChoice::Kind::Passive) return ing.passive && ing.id == choice.id;
    return false;
}

// "+ Dog  Lv 3/5" style line, green when met, yellow when partly there, grey when missing.
void DrawIngredientLine(const Ingredient& ing, int level, Vector2 pos, float width) {
    const ItemInfo& info = GetIngredientInfo(ing);
    char buf[96];
    Color color;
    const char* status;
    if (level >= ing.minLevel) {
        color = kMet;
        status = "OK";
    } else if (level > 0) {
        color = kPartial;
        status = "";
    } else {
        color = kMissing;
        status = "need";
    }
    if (ing.minLevel > 1) {
        if (level > 0 && level < ing.minLevel) {
            std::snprintf(buf, sizeof(buf), "+ %s Lv%d  (%d/%d)", info.name, ing.minLevel, level, ing.minLevel);
        } else {
            std::snprintf(buf, sizeof(buf), "+ %s Lv%d  %s", info.name, ing.minLevel, status);
        }
    } else {
        std::snprintf(buf, sizeof(buf), "+ %s  %s", info.name, status);
    }
    DrawText(buf, static_cast<int>(pos.x), static_cast<int>(pos.y), FitFont(buf, 16, width), color);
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

    // Combo-ready reminder next to the level badge.
    if (game.AnyComboReady()) {
        bool blink = static_cast<int>(GetTime() * 3.0) % 2 == 0;
        const char* msg = "COMBO READY - next level-up!";
        int x = p.canDash ? 240 : 110;
        DrawRectangle(x - 6, 54, MeasureText(msg, 16) + 12, 22, kPanel);
        DrawText(msg, x, 57, 16, blink ? kGold : Color{255, 150, 60, 255});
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
        const Weapon& w = **it;
        ItemTier tier = GetWeaponTier(w.Id());
        const char* badge = tier == ItemTier::Combo ? "COMBO" : (tier == ItemTier::Ultimate ? "ULTIMATE" : nullptr);
        slotRow(GetWeaponInfo(w.Id()), w.Level(), w.IsMaxLevel(), badge, TierColor(tier));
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

namespace {

// Bottom panel of a card: what combo this pick feeds into (or, on a combo
// card, what it merges), with each ingredient's progress.
void DrawCardComboPanel(const Game& game, const LevelUpChoice& choice, Rectangle r) {
    Rectangle panel{r.x + 12, r.y + 282, r.width - 24, r.height - 294};
    const float textW = panel.width - 16;
    float y = panel.y + 8;
    const float x = panel.x + 8;
    int recipeCount = 0;
    const Recipe* recipes = GetRecipes(&recipeCount);

    if (choice.kind == LevelUpChoice::Kind::Combo) {
        const Recipe& recipe = recipes[choice.id];
        DrawRectangleRec(panel, Color{60, 50, 20, 200});
        DrawText("MERGES INTO ONE SLOT:", static_cast<int>(x), static_cast<int>(y), 16, kGold);
        y += 24;
        DrawIngredientLine(recipe.a, game.IngredientLevel(recipe.a), {x, y}, textW);
        y += 22;
        DrawIngredientLine(recipe.b, game.IngredientLevel(recipe.b), {x, y}, textW);
        y += 30;
        DrawText("Frees up 1 item slot", static_cast<int>(x), static_cast<int>(y), 16, kMet);
        y += 22;
        if (recipe.b.passive) {
            DrawText("Merged passive keeps its effect", static_cast<int>(x), static_cast<int>(y),
                     FitFont("Merged passive keeps its effect", 16, textW), Color{200, 200, 215, 255});
        }
        return;
    }

    // Recipes this item is part of that haven't been made yet.
    int shown = 0;
    for (int i = 0; i < recipeCount && shown < 2; ++i) {
        const Recipe& recipe = recipes[i];
        if (game.RecipeDone(recipe)) continue;
        if (!IsIngredientOf(recipe.a, choice) && !IsIngredientOf(recipe.b, choice)) continue;
        if (shown == 0) DrawRectangleRec(panel, Color{20, 20, 32, 200});
        ++shown;

        const ItemInfo& result = GetWeaponInfo(recipe.result);
        int la = LevelAfterPick(game, recipe.a, choice);
        int lb = LevelAfterPick(game, recipe.b, choice);
        bool readyAfter = la >= recipe.a.minLevel && lb >= recipe.b.minLevel;

        char buf[96];
        const char* kind = GetWeaponTier(recipe.result) == ItemTier::Ultimate ? "ULTIMATE" : "COMBO";
        std::snprintf(buf, sizeof(buf), "%s: %s", kind, result.name);
        DrawText(buf, static_cast<int>(x), static_cast<int>(y), FitFont(buf, 18, textW), TierColor(GetWeaponTier(recipe.result)));
        y += 24;
        DrawIngredientLine(recipe.a, la, {x, y}, textW);
        y += 21;
        DrawIngredientLine(recipe.b, lb, {x, y}, textW);
        y += 24;
        if (readyAfter) {
            bool blink = static_cast<int>(GetTime() * 4.0) % 2 == 0;
            DrawText(">> Combo ready next level-up!", static_cast<int>(x), static_cast<int>(y),
                     FitFont(">> Combo ready next level-up!", 16, textW), blink ? kGold : Color{255, 150, 60, 255});
            y += 24;
        }
        y += 6;
    }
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
            DrawCardComboPanel(game, choice, r);
        }
    }

    // Slot status under the cards.
    char buf[96];
    if (game.SlotFree()) {
        std::snprintf(buf, sizeof(buf), "Item slots: %d / %d", game.SlotsUsed(), game.SlotCount());
        render::DrawTextCentered(buf, {cfg::kScreenWidth * 0.5f, 625}, 20, Color{200, 200, 210, 255});
    } else {
        std::snprintf(buf, sizeof(buf), "Item slots full (%d / %d): only upgrades and combos are offered",
                      game.SlotsUsed(), game.SlotCount());
        render::DrawTextCentered(buf, {cfg::kScreenWidth * 0.5f, 625}, 20, Color{255, 170, 90, 255});
    }
    render::DrawTextCentered("Combos merge their ingredients into one slot, freeing the rest.",
                             {cfg::kScreenWidth * 0.5f, 652}, 16, Color{170, 170, 185, 255});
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
