#pragma once

// All world drawing lives here so shapes can be swapped for sprites later
// without touching gameplay code.

#include "effect.h"
#include "enemy.h"
#include "player.h"
#include "projectile.h"
#include "raylib.h"

namespace render {

inline constexpr Color kOutOfBoundsColor{38, 34, 44, 255};
inline constexpr Color kJungleOutOfBoundsColor{18, 38, 22, 255};

void DrawFloor(const Camera2D& camera);
// Secret stage map: grass, mud, ferns and palm-like trees.
void DrawJungleFloor(const Camera2D& camera);
void DrawPlayer(const Player& player);
// `detentionMark` tags Detention's extra spawns (worth bonus XP with Principal's Yardstick).
void DrawEnemy(const Enemy& enemy, bool detentionMark = false);
void DrawEffect(const VisualEffect& effect);
void DrawProjectile(const Projectile& projectile);
void DrawXpStar(Vector2 pos, int value, float time);
void DrawChest(Vector2 pos, float time);
void DrawRerollPickup(Vector2 pos, float time);
void DrawMagnetPickup(Vector2 pos, float time);
// Pull field around the player while a magnet is active (frac goes 1 -> 0).
void DrawMagnetField(Vector2 center, float frac, float time);
void DrawEnemyBullet(const EnemyBullet& bullet);
void DrawDamageNumber(const DamageNumber& number);

// Weapon visuals.
// FireTeam: Devil Dog Gone Wild squad member (military helmet + flamethrower).
enum class DogStyle { Normal, Hellhound, FireTeam };
void DrawDog(Vector2 pos, Vector2 facing, bool biting, DogStyle style);
void DrawFlameCone(Vector2 origin, Vector2 dir, float range, float halfAngle, float time);
// lifeFrac goes 1 -> 0 as the patch burns out.
void DrawFirePatch(Vector2 pos, float radius, float lifeFrac);
void DrawJet(Vector2 pos, Vector2 dir, float scale);
// rotor: main rotor angle in radians (spin it over time).
void DrawHelicopter(Vector2 pos, Vector2 dir, float rotor, float scale);
// fuseFrac goes 1 -> 0 as the bomb falls.
void DrawBomb(Vector2 pos, float fuseFrac);
void DrawSliceSegment(Vector2 a, Vector2 b, float lifeFrac, float width);
void DrawFlameAura(Vector2 center, float radius, float time);
// progress goes 0 -> 1 over the swing.
void DrawRulerSwing(Vector2 center, Vector2 dir, float range, float arc, float progress);
void DrawScissorBlade(Vector2 pos, float angle, float radius);
// lifeFrac goes 1 -> 0 as the glue dries up.
void DrawGluePuddle(Vector2 pos, float radius, float lifeFrac);
// Highlighter swipe from the player to a newly marked enemy (lifeFrac 1 -> 0).
void DrawHighlightStroke(Vector2 from, Vector2 to, float lifeFrac);

// Filled star; points are generated so it works at any size.
void DrawStar(Vector2 center, float outerRadius, float innerRadius, float rotation, Color color);

// Text centered on a point (world or screen space, depending on the active mode).
void DrawTextCentered(const char* text, Vector2 center, int fontSize, Color color);

}  // namespace render
