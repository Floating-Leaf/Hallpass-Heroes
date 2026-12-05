#include "spawner.h"

#include <algorithm>
#include <cmath>

#include "config.h"
#include "game.h"
#include "util.h"

namespace {

int MinutesElapsed(float runTime) { return static_cast<int>(runTime / 60.0f); }

constexpr int kLateMinute = static_cast<int>(cfg::kLateGameStart / 60.0f);

// Full minutes spent in the late game (0 before it starts).
int LateMinutes(float runTime) { return runTime < cfg::kLateGameStart ? 0 : MinutesElapsed(runTime) - kLateMinute; }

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
    nextRushTime_ = cfg::kLateGameStart + 20.0f;
    bossSpawned_ = false;
    nextId_ = 1;
}

// HP: +18% per minute until the late game, then +40% per minute.
// 1.0x at 0:00, 2.8x at 10:00, 4.8x at 15:00.
float Spawner::HpMultiplier(float runTime) {
    const int early = std::min(MinutesElapsed(runTime), kLateMinute);
    return 1.0f + 0.18f * early + 0.4f * LateMinutes(runTime);
}

// 1.3s at 0:00, ~0.45s at 10:00, then 15% faster each late minute (floor 0.18s).
float Spawner::SpawnInterval(float runTime) {
    const int early = std::min(MinutesElapsed(runTime), kLateMinute);
    const float interval = 1.3f * powf(0.9f, static_cast<float>(early)) *
                           powf(0.85f, static_cast<float>(LateMinutes(runTime)));
    return fmaxf(0.18f, interval);
}

// +1 every two minutes, then +1 every late minute (6 at 10:00, 10 at 14:00).
int Spawner::WaveSize(float runTime) {
    const int early = std::min(MinutesElapsed(runTime), kLateMinute);
    return 1 + early / 2 + LateMinutes(runTime);
}

EnemyType Spawner::PickType(float runTime) const {
    struct Option {
        EnemyType type;
        float unlockAt;
        int weight;
        int lateWeight;  // weight from cfg::kLateGameStart: fewer Worksheets, more heavies
    };
    static const Option kOptions[] = {
        {EnemyType::Worksheet, 0.0f, 10, 6},
        {EnemyType::PopQuiz, 60.0f, 3, 3},
        {EnemyType::Essay, 180.0f, 3, 4},
        {EnemyType::Textbook, 300.0f, 2, 4},
    };
    const bool late = runTime >= cfg::kLateGameStart;
    int total = 0;
    for (const Option& o : kOptions) {
        if (runTime >= o.unlockAt) total += late ? o.lateWeight : o.weight;
    }
    int roll = util::RandInt(0, total - 1);
    for (const Option& o : kOptions) {
        if (runTime < o.unlockAt) continue;
        const int weight = late ? o.lateWeight : o.weight;
        if (roll < weight) return o.type;
        roll -= weight;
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

void Spawner::SpawnRush(Game& game) {
    // A closing ring: harder to kite away from than a normal wave.
    const int late = LateMinutes(game.runTime);
    const int count = 16 + 3 * late;
    const float radius = cfg::kSpawnDistance;
    const float spin = util::RandFloat(0.0f, 2.0f * PI);
    for (int i = 0; i < count; ++i) {
        float angle = spin + i * 2.0f * PI / count;
        Vector2 pos = Vector2Add(game.player.pos, Vector2Scale(util::FromAngle(angle), radius));
        const float limit = cfg::kMapHalfExtent - 20.0f;
        if (pos.x < -limit || pos.x > limit || pos.y < -limit || pos.y > limit) continue;  // wall side
        EnemyType type = EnemyType::Worksheet;
        if (i % 4 == 1) type = EnemyType::PopQuiz;
        else if (late >= 2 && i % 4 == 3) type = EnemyType::Essay;
        game.SpawnEnemy(type, pos);
    }
}

void Spawner::Update(Game& game, float dt) {
    if (!bossSpawned_ && game.runTime >= kBossTime) {
        bossSpawned_ = true;
        // Operation Homework swaps the boss for its jungle version.
        game.SpawnEnemy(game.InJungle() ? EnemyType::JungleOps : EnemyType::FinalExam, PickSpawnPoint(game.player.pos));
    }

    if (game.runTime >= nextEliteTime_) {
        const int squad = game.runTime >= kEliteSquadTime ? 2 : 1;
        for (int i = 0; i < squad; ++i) game.SpawnEnemy(EnemyType::GroupProject, PickSpawnPoint(game.player.pos));
        nextEliteTime_ += nextEliteTime_ >= cfg::kLateGameStart ? kLateEliteInterval : kEliteInterval;
    }

    // Rushes stop once the boss arrives; the boss brings its own pressure.
    if (!bossSpawned_ && game.runTime >= nextRushTime_) {
        nextRushTime_ += kRushInterval;
        SpawnRush(game);
    }

    // Regular waves slow down while the boss is on the field.
    float rate = game.SpawnRateMultiplier() * (game.IsBossAlive() ? 0.5f : 1.0f);
    timer_ -= dt * rate;
    if (timer_ > 0.0f) return;
    timer_ += SpawnInterval(game.runTime);
    SpawnWave(game);
}
