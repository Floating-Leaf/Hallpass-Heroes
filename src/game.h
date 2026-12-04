#pragma once

#include <memory>
#include <vector>

#include "enemy.h"
#include "player.h"
#include "projectile.h"
#include "raylib.h"
#include "spawner.h"
#include "weapon.h"

enum class GameState {
    Playing,
    Paused,
    GameOver,
};

// Owns the whole run: player, enemies, projectiles, weapons and the camera.
class Game {
public:
    Game();

    void Reset();
    void Update(float dt);
    void Draw() const;

    // --- Queries / actions used by weapons and systems ---------------------
    // Up to `maxCount` living enemies within `maxRange` of `from`, closest first.
    std::vector<Enemy*> FindNearestEnemies(Vector2 from, float maxRange, int maxCount);
    void DamageEnemy(Enemy& enemy, float damage, Vector2 knockDir, float knockForce);

    // Global modifiers (passives hook in here in stage 2).
    float DamageMultiplier() const { return 1.0f; }
    float AttackSpeedMultiplier() const { return 1.0f; }

    // --- State ----------------------------------------------------------------
    GameState state = GameState::Playing;
    Player player;
    std::vector<Enemy> enemies;
    std::vector<Projectile> projectiles;
    std::vector<std::unique_ptr<Weapon>> weapons;
    Spawner spawner;
    Camera2D camera{};

    float runTime = 0.0f;  // seconds survived
    int kills = 0;

private:
    void UpdatePlaying(float dt);
    void OnEnemyKilled(Enemy& enemy);
    void RemoveDead();
};
