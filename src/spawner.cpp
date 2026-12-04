#include "spawner.h"

#include <cmath>

#include "config.h"
#include "game.h"
#include "util.h"

namespace {

int MinutesElapsed(float runTime) { return static_cast<int>(runTime / 60.0f); }

}  // namespace

Vector2 Spawner::PickSpawnPoint(Vector2 center) {
    // Tries several angles so a player standing near a wall still gets
    // enemies from the open side.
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

void Spawner::Reset() {
    timer_ = 0.5f;
    nextEliteTime_ = kFirstEliteTime;
    bossSpawned_ = false;
    nextId_ = 1;
}

float Spawner::HpMultiplier(float runTime) { return 1.0f + 0.25f * MinutesElapsed(runTime); }

float Spawner::SpawnInterval(float runTime) {
    return fmaxf(0.2f, 1.3f * powf(0.87f, static_cast<float>(MinutesElapsed(runTime))));
}

int Spawner::WaveSize(float runTime) { return 1 + MinutesElapsed(runTime) / 2; }

EnemyType Spawner::PickType(float runTime) const {
    struct Option {
        EnemyType type;
        float unlockAt;
        int weight;
    };
    static const Option kOptions[] = {
        {EnemyType::Worksheet, 0.0f, 10},
        {EnemyType::PopQuiz, 60.0f, 3},
        {EnemyType::Essay, 180.0f, 3},
        {EnemyType::Textbook, 300.0f, 2},
    };
    int total = 0;
    for (const Option& o : kOptions) {
        if (runTime >= o.unlockAt) total += o.weight;
    }
    int roll = util::RandInt(0, total - 1);
    for (const Option& o : kOptions) {
        if (runTime < o.unlockAt) continue;
        if (roll < o.weight) return o.type;
        roll -= o.weight;
    }
    return EnemyType::Worksheet;
}

void Spawner::SpawnWave(Game& game) {
    int count = WaveSize(game.runTime);
    // Share of spawns that only happen because of Detention's extra spawn rate.
    const float detentionShare = 1.0f - 1.0f / game.SpawnRateMultiplier();
    for (int i = 0; i < count; ++i) {
        Vector2 pos = PickSpawnPoint(game.player.pos);
        EnemyType type = PickType(game.runTime);
        const bool detention = util::RandFloat(0.0f, 1.0f) < detentionShare;
        if (type == EnemyType::PopQuiz) {
            // Pop Quizzes arrive as a pack.
            int pack = util::RandInt(4, 6);
            for (int j = 0; j < pack; ++j) {
                Vector2 offset{util::RandFloat(-40.0f, 40.0f), util::RandFloat(-40.0f, 40.0f)};
                game.SpawnEnemy(type, Vector2Add(pos, offset), detention);
            }
        } else {
            game.SpawnEnemy(type, pos, detention);
        }
    }
}

void Spawner::Update(Game& game, float dt) {
    if (!bossSpawned_ && game.runTime >= kBossTime) {
        bossSpawned_ = true;
        // Operation Homework swaps the boss for its jungle version.
        game.SpawnEnemy(game.InJungle() ? EnemyType::JungleOps : EnemyType::FinalExam, PickSpawnPoint(game.player.pos));
    }

    if (game.runTime >= nextEliteTime_) {
        nextEliteTime_ += kEliteInterval;
        game.SpawnEnemy(EnemyType::GroupProject, PickSpawnPoint(game.player.pos));
    }

    // Regular waves slow down while the boss is on the field.
    float rate = game.SpawnRateMultiplier() * (game.IsBossAlive() ? 0.5f : 1.0f);
    timer_ -= dt * rate;
    if (timer_ > 0.0f) return;
    timer_ += SpawnInterval(game.runTime);
    SpawnWave(game);
}
