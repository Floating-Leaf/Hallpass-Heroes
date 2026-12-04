#pragma once

#include <string>

#include "raylib.h"

class Game;

// Screen-space UI: HUD and overlay screens.
namespace ui {

std::string FormatTime(float seconds);

void DrawHud(const Game& game);
void DrawPauseOverlay();
void DrawLevelUp(const Game& game);
// Screen rect of level-up card `index` out of `count` (shared by drawing and mouse input).
Rectangle LevelUpCardRect(int index, int count);
void DrawGameOver(const Game& game);
void DrawVictory(const Game& game);
// Edge-of-screen arrows pointing at off-screen chests, elites and the boss.
void DrawOffscreenMarkers(const Game& game);

}  // namespace ui
