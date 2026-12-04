#pragma once

#include <vector>

#include "raylib.h"

class Game;

enum class ProjectileKind {
    Pencil,
    PaperPlane,
    Staple,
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
    std::vector<int> hitIds; // enemies already hit (so piercing shots hit once)
    bool alive = true;
};

void UpdateProjectiles(Game& game, float dt);
