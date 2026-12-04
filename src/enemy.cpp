#include "enemy.h"

#include <cmath>
#include <unordered_map>
#include <vector>

#include "config.h"
#include "game.h"
#include "util.h"

namespace {

const EnemyDef kEnemyDefs[] = {
    // name        label  hp     speed  size   dps    kbResist  xp  color
    {"Worksheet", "HW", 12.0f, 70.0f, 30.0f, 8.0f,  0.0f,     1,  {245, 245, 235, 255}},
};
static_assert(sizeof(kEnemyDefs) / sizeof(kEnemyDefs[0]) == static_cast<size_t>(EnemyType::Count),
              "Every EnemyType needs an EnemyDef");

constexpr float kCellSize = 48.0f;

long long CellKey(int cx, int cy) {
    return (static_cast<long long>(cx) << 32) ^ static_cast<unsigned int>(cy);
}

// Pushes overlapping enemies apart using a uniform grid so large hordes stay cheap.
void SeparateEnemies(std::vector<Enemy>& enemies, float dt) {
    std::unordered_map<long long, std::vector<int>> grid;
    grid.reserve(enemies.size());
    for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
        const Enemy& e = enemies[i];
        if (!e.alive) continue;
        int cx = static_cast<int>(std::floor(e.pos.x / kCellSize));
        int cy = static_cast<int>(std::floor(e.pos.y / kCellSize));
        grid[CellKey(cx, cy)].push_back(i);
    }

    std::vector<Vector2> push(enemies.size(), Vector2{0.0f, 0.0f});
    for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
        const Enemy& a = enemies[i];
        if (!a.alive) continue;
        int cx = static_cast<int>(std::floor(a.pos.x / kCellSize));
        int cy = static_cast<int>(std::floor(a.pos.y / kCellSize));
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                auto it = grid.find(CellKey(cx + dx, cy + dy));
                if (it == grid.end()) continue;
                for (int j : it->second) {
                    if (j <= i) continue;
                    const Enemy& b = enemies[j];
                    Vector2 delta = Vector2Subtract(a.pos, b.pos);
                    float minDist = (a.Radius() + b.Radius()) * 0.85f;
                    float distSq = Vector2LengthSqr(delta);
                    if (distSq >= minDist * minDist) continue;
                    float dist = std::sqrt(distSq);
                    Vector2 dir = dist > 0.001f ? Vector2Scale(delta, 1.0f / dist)
                                                : util::FromAngle(util::RandFloat(0.0f, 2.0f * PI));
                    float overlap = minDist - dist;
                    // Heavier (bigger) enemies get pushed less.
                    float wa = b.size / (a.size + b.size);
                    float wb = 1.0f - wa;
                    push[i] = Vector2Add(push[i], Vector2Scale(dir, overlap * wa));
                    push[j] = Vector2Subtract(push[j], Vector2Scale(dir, overlap * wb));
                }
            }
        }
    }

    const float strength = fminf(1.0f, 12.0f * dt);
    for (size_t i = 0; i < enemies.size(); ++i) {
        enemies[i].pos = Vector2Add(enemies[i].pos, Vector2Scale(push[i], strength));
    }
}

}  // namespace

const EnemyDef& GetEnemyDef(EnemyType type) { return kEnemyDefs[static_cast<int>(type)]; }

Enemy MakeEnemy(EnemyType type, Vector2 pos, float hpMultiplier, int id) {
    const EnemyDef& def = GetEnemyDef(type);
    Enemy e;
    e.id = id;
    e.type = type;
    e.pos = pos;
    e.maxHp = def.hp * hpMultiplier;
    e.hp = e.maxHp;
    e.speed = def.speed * util::RandFloat(0.9f, 1.1f);
    e.size = def.size;
    e.contactDps = def.contactDps;
    e.knockbackResist = def.knockbackResist;
    e.xpValue = def.xpValue;
    return e;
}

void UpdateEnemies(Game& game, float dt) {
    Player& player = game.player;

    for (Enemy& e : game.enemies) {
        if (!e.alive) continue;

        Vector2 toPlayer = Vector2Subtract(player.pos, e.pos);
        Vector2 dir = util::SafeNormalize(toPlayer, {0.0f, 0.0f});
        Vector2 velocity = Vector2Add(Vector2Scale(dir, e.speed), e.knockVel);
        e.pos = Vector2Add(e.pos, Vector2Scale(velocity, dt));
        e.knockVel = util::Damp(e.knockVel, 8.0f, dt);

        if (e.hitFlash > 0.0f) e.hitFlash -= dt;

        if (e.burnTimer > 0.0f) {
            constexpr float kBurnTickInterval = 0.25f;
            e.burnTimer -= dt;
            e.burnTick -= dt;
            if (e.burnTick <= 0.0f) {
                e.burnTick += kBurnTickInterval;
                game.DamageEnemy(e, e.burnDps * kBurnTickInterval, {0.0f, 0.0f}, 0.0f);
                if (!e.alive) continue;
            }
        }

        float touchDist = e.Radius() + player.radius;
        if (Vector2LengthSqr(Vector2Subtract(player.pos, e.pos)) < touchDist * touchDist) {
            player.TakeDamage(e.contactDps * dt);
        }
    }

    SeparateEnemies(game.enemies, dt);
}
