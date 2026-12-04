#pragma once

#include "raylib.h"

class Game;

// Only Worksheet exists in stage 1; more types are added in stage 3.
enum class EnemyType {
    Worksheet,
    Count
};

// Static per-type stats. Instances copy what they need at spawn time so
// difficulty scaling can modify them.
struct EnemyDef {
    const char* name;
    const char* label;   // short text drawn on the enemy
    float hp;
    float speed;         // px/s
    float size;          // side length of the square body
    float contactDps;    // damage per second while touching the player
    float knockbackResist;  // 0 = full knockback, 1 = immune
    int xpValue;         // gold stars dropped on death
    Color color;
};

const EnemyDef& GetEnemyDef(EnemyType type);

struct Enemy {
    int id = 0;
    EnemyType type = EnemyType::Worksheet;
    Vector2 pos{0.0f, 0.0f};
    Vector2 knockVel{0.0f, 0.0f};
    float hp = 1.0f;
    float maxHp = 1.0f;
    float speed = 0.0f;
    float size = 0.0f;
    float contactDps = 0.0f;
    float knockbackResist = 0.0f;
    float hitFlash = 0.0f;  // > 0 right after taking damage
    float burnTimer = 0.0f; // seconds of burning left
    float burnDps = 0.0f;
    float burnTick = 0.0f;  // time until the next burn damage tick
    int xpValue = 1;
    bool alive = true;

    float Radius() const { return size * 0.5f; }
    bool IsBurning() const { return burnTimer > 0.0f; }
    // Sets the enemy on fire; keeps the stronger burn if already burning.
    void Ignite(float dps, float duration) {
        if (dps > burnDps || burnTimer <= 0.0f) burnDps = dps;
        if (duration > burnTimer) burnTimer = duration;
    }
};

Enemy MakeEnemy(EnemyType type, Vector2 pos, float hpMultiplier, int id);

// Moves enemies toward the player, keeps them from stacking and applies
// contact damage to the player.
void UpdateEnemies(Game& game, float dt);
