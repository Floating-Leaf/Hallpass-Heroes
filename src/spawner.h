#pragma once

#include "config.h"
#include "enemy.h"
#include "raylib.h"

class Game;

// Decides when, where and what to spawn.
// Difficulty steps up every minute (spawn rate, wave size, enemy HP) and new
// enemy types unlock over time:
//   0:00 Worksheet, 1:00 Pop Quiz, 3:00 Essay, 5:00 Textbook,
//   Group Project every 2 min from 4:00, The Final Exam (boss) at cfg::kBossSpawnTime.
// In the secret stage the boss is The Final Exam: Jungle Ops instead.
class Spawner {
public:
    static constexpr float kBossTime = cfg::kBossSpawnTime;
    static constexpr float kFirstEliteTime = 240.0f;
    static constexpr float kEliteInterval = 120.0f;

    void Reset();
    void Update(Game& game, float dt);

    int NextId() { return nextId_++; }
    bool BossSpawned() const { return bossSpawned_; }

    // Multiplier applied to newly spawned enemy HP.
    static float HpMultiplier(float runTime);
    // Seconds between spawn waves.
    static float SpawnInterval(float runTime);
    // Enemies per wave.
    static int WaveSize(float runTime);
    // Off-screen point inside the map around `center`.
    static Vector2 PickSpawnPoint(Vector2 center);

private:
    EnemyType PickType(float runTime) const;
    void SpawnWave(Game& game);

    float timer_ = 0.0f;
    float nextEliteTime_ = kFirstEliteTime;
    bool bossSpawned_ = false;
    int nextId_ = 1;
};
