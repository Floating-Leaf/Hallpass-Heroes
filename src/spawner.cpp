#include "spawner.h"

#include "config.h"
#include "enemy.h"
#include "game.h"
#include "util.h"

namespace {

// Finds an off-screen point inside the map. Tries several angles so the
// player standing near a wall still gets enemies from the open side.
Vector2 PickSpawnPoint(Vector2 center) {
    const float limit = cfg::kMapHalfExtent - 20.0f;
    Vector2 p{};
    for (int attempt = 0; attempt < 10; ++attempt) {
        float angle = util::RandFloat(0.0f, 2.0f * PI);
        float dist = cfg::kSpawnDistance + util::RandFloat(0.0f, 120.0f);
        p = Vector2Add(center, Vector2Scale(util::FromAngle(angle), dist));
        if (p.x > -limit && p.x < limit && p.y > -limit && p.y < limit) return p;
    }
    p.x = Clamp(p.x, -limit, limit);
    p.y = Clamp(p.y, -limit, limit);
    return p;
}

}  // namespace

void Spawner::Reset() {
    timer_ = 0.5f;
    nextId_ = 1;
}

float Spawner::HpMultiplier(float runTime) {
    float minutes = runTime / 60.0f;
    return 1.0f + 0.25f * static_cast<int>(minutes);
}

float Spawner::SpawnInterval(float runTime) {
    float minutes = runTime / 60.0f;
    return fmaxf(0.25f, 1.4f - 0.15f * minutes);
}

int Spawner::WaveSize(float runTime) {
    int minutes = static_cast<int>(runTime / 60.0f);
    return 1 + minutes / 2;
}

void Spawner::Update(Game& game, float dt) {
    timer_ -= dt * game.SpawnRateMultiplier();
    if (timer_ > 0.0f) return;
    timer_ += SpawnInterval(game.runTime);

    float hpMult = HpMultiplier(game.runTime);
    int count = WaveSize(game.runTime);
    for (int i = 0; i < count; ++i) {
        if (static_cast<int>(game.enemies.size()) >= cfg::kMaxEnemies) return;
        Vector2 pos = PickSpawnPoint(game.player.pos);
        game.enemies.push_back(MakeEnemy(EnemyType::Worksheet, pos, hpMult, nextId_++));
    }
}
