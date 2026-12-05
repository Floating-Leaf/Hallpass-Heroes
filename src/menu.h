#pragma once

#include "raylib.h"

class Game;

// Full-screen menus: main menu, achievements and settings pages, pause and end-of-run screens.
// Layout (button rects) is shared by drawing and input so mouse clicks line up.
namespace menu {

using ButtonRectFn = Rectangle (*)(int index);

// Keyboard (arrows/WASD + Enter) and mouse navigation over `count` buttons.
// Updates `selected`; returns the index activated this frame, or -1.
int Navigate(int& selected, int count, ButtonRectFn rect);

constexpr int kMainMenuButtons = 4;  // Start, Achievements, Settings, Quit
constexpr int kPauseButtons = 4;     // Resume, Settings, Restart, Main Menu
constexpr int kEndButtons = 2;       // Play Again, Main Menu

Rectangle MainMenuButton(int index);
Rectangle PauseButton(int index);
Rectangle EndButton(int index);
Rectangle AchievementsBackButton();

void DrawMainMenu(const Game& game);
void DrawAchievements(const Game& game);
// Settings page, over the menu backdrop or (from pause) over the frozen run.
void DrawSettings(const Game& game, bool overRun);
// Overlays drawn on top of the frozen run.
void DrawPause(const Game& game);
void DrawGameOver(const Game& game);
void DrawVictory(const Game& game);

}  // namespace menu
