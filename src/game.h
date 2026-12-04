#pragma once

#include <array>
#include <memory>
#include <vector>

#include "enemy.h"
#include "items.h"
#include "pickup.h"
#include "player.h"
#include "projectile.h"
#include "raylib.h"
#include "spawner.h"
#include "weapon.h"

enum class GameState {
    Playing,
    Paused,
    LevelUp,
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
    // Returns true if this hit killed the enemy.
    bool DamageEnemy(Enemy& enemy, float damage, Vector2 knockDir, float knockForce);

    // --- Items ----------------------------------------------------------------
    Weapon* FindWeapon(WeaponId id) const;
    int PassiveLevel(PassiveId id) const { return passiveLevels[static_cast<int>(id)]; }
    int OwnedPassiveCount() const;
    int WeaponSlots() const;

    // Global modifiers from passives.
    float DamageMultiplier() const;
    float AttackSpeedMultiplier() const;
    float SpawnRateMultiplier() const;

    // --- State ----------------------------------------------------------------
    GameState state = GameState::Playing;
    Player player;
    std::vector<Enemy> enemies;
    std::vector<Projectile> projectiles;
    std::vector<XpStar> xpStars;
    std::vector<std::unique_ptr<Weapon>> weapons;
    std::array<int, kPassiveCount> passiveLevels{};  // 0 = not owned
    Spawner spawner;
    Camera2D camera{};

    // Level-up picker.
    int pendingLevelUps = 0;
    std::vector<LevelUpChoice> choices;
    int selectedChoice = 0;
    float levelUpInputDelay = 0.0f;  // ignore input briefly so held keys don't auto-pick

    float runTime = 0.0f;  // seconds survived
    int kills = 0;

private:
    void UpdatePlaying(float dt);
    void UpdateLevelUp(float dt);
    void ApplyPassiveStats();
    void OpenLevelUp();
    void GenerateChoices();
    void ApplyChoice(const LevelUpChoice& choice);
    void OnEnemyKilled(Enemy& enemy);
    void RemoveDead();
};
