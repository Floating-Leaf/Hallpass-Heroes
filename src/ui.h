#pragma once

#include <string>

#include "raylib.h"

class Game;

// Screen-space UI: HUD and overlay screens.
namespace ui {

std::string FormatTime(float seconds);

void DrawHud(const Game& game);
void DrawLevelUp(const Game& game);
// Screen rect of level-up card `index` out of `count` (shared by drawing and mouse input).
Rectangle LevelUpCardRect(int index, int count);
// Skip / Re-roll buttons under the cards.
Rectangle LevelUpSkipRect();
Rectangle LevelUpRerollRect();
// "COMBO UNLOCKED" banner shown for a few seconds after a combo forms.
void DrawComboBanner(const Game& game);
// Full-screen "OPERATION HOMEWORK" fade into the jungle.
void DrawSecretTransition(const Game& game);
// Mission briefing banner once the jungle stage starts.
void DrawSecretBanner(const Game& game);
// Time, kills, level and owned items in a panel whose title line sits at `top`.
void DrawRunStats(const Game& game, float top);
// Darkens the whole screen.
void DimScreen(unsigned char alpha);
// Menu button; `selected` draws it highlighted.
void DrawButton(Rectangle r, const char* label, bool selected);
// Red screen-edge pulse after the player takes damage.
void DrawHurtFlash(const Game& game);
// "ACHIEVEMENT UNLOCKED" toast (top-right), shown over any screen.
void DrawAchievementToast(const Game& game);
// Edge-of-screen arrows pointing at off-screen chests, elites and the boss.
void DrawOffscreenMarkers(const Game& game);

}  // namespace ui
