#pragma once

class Game;

// Decides when, where and what to spawn. Difficulty ramps every minute.
class Spawner {
public:
    void Reset();
    void Update(Game& game, float dt);

    // Multiplier applied to newly spawned enemy HP.
    static float HpMultiplier(float runTime);
    // Seconds between spawn waves.
    static float SpawnInterval(float runTime);
    // Enemies per wave.
    static int WaveSize(float runTime);

private:
    float timer_ = 0.0f;
    int nextId_ = 1;
};
