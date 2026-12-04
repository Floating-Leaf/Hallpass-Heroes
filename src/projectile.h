#pragma once

#include <vector>

#include "raylib.h"

class Game;

enum class ProjectileKind {
    Pencil,
    PaperPlane,
    Staple,
    Lead,          // Mechanical Pencil Minigun
    ScissorBlade,  // flung by Running with Scissors
};

struct Projectile {
    ProjectileKind kind = ProjectileKind::Pencil;
    Vector2 pos{0.0f, 0.0f};
    Vector2 vel{0.0f, 0.0f};
    float damage = 0.0f;
    float radius = 6.0f;
    float life = 1.0f;       // seconds left
    float knockback = 0.0f;  // impulse applied to enemies hit
    int pierce = 0;          // extra enemies it can pass through, -1 = infinite
    float turnRate = 0.0f;   // rad/s the velocity rotates (spirals)
    std::vector<int> hitIds; // enemies already hit (so piercing shots hit once)
    bool alive = true;
};

// Hostile paper thrown by the boss. Hurts the player; passes through while invincible.
struct EnemyBullet {
    Vector2 pos{0.0f, 0.0f};
    Vector2 vel{0.0f, 0.0f};
    float damage = 10.0f;
    float radius = 8.0f;
    float life = 6.0f;
    float spin = 0.0f;  // visual rotation
    bool alive = true;
};

void UpdateProjectiles(Game& game, float dt);
void UpdateEnemyBullets(Game& game, float dt);
