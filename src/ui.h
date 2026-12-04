#pragma once

#include <string>

class Game;

// Screen-space UI: HUD and overlay screens.
namespace ui {

std::string FormatTime(float seconds);

void DrawHud(const Game& game);
void DrawPauseOverlay();
void DrawGameOver(const Game& game);

}  // namespace ui
