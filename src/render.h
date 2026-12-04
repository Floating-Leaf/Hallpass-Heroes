#pragma once

// All world drawing lives here so shapes can be swapped for sprites later
// without touching gameplay code.

#include "enemy.h"
#include "player.h"
#include "projectile.h"
#include "raylib.h"

namespace render {

inline constexpr Color kOutOfBoundsColor{38, 34, 44, 255};

void DrawFloor(const Camera2D& camera);
void DrawPlayer(const Player& player);
void DrawEnemy(const Enemy& enemy);
void DrawProjectile(const Projectile& projectile);

// Text centered on a point (world or screen space, depending on the active mode).
void DrawTextCentered(const char* text, Vector2 center, int fontSize, Color color);

}  // namespace render
