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
void DrawXpStar(Vector2 pos, int value, float time);
void DrawChest(Vector2 pos, float time);
void DrawEnemyBullet(const EnemyBullet& bullet);

// Weapon visuals.
void DrawDog(Vector2 pos, Vector2 facing, bool biting);
void DrawFlameAura(Vector2 center, float radius, float time);
// progress goes 0 -> 1 over the swing.
void DrawRulerSwing(Vector2 center, Vector2 dir, float range, float arc, float progress);
void DrawScissorBlade(Vector2 pos, float angle, float radius);

// Filled star; points are generated so it works at any size.
void DrawStar(Vector2 center, float outerRadius, float innerRadius, float rotation, Color color);

// Text centered on a point (world or screen space, depending on the active mode).
void DrawTextCentered(const char* text, Vector2 center, int fontSize, Color color);

}  // namespace render
