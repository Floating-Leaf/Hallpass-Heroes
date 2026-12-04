#include "enemy.h"

#include <cmath>
#include <unordered_map>
#include <vector>

#include "config.h"
#include "game.h"
#include "spawner.h"
#include "util.h"

namespace {

const EnemyDef kEnemyDefs[] = {
    // name            label         hp        speed   size    dps    kbRes  xp  scales color
    {"Worksheet",      "HW",         12.0f,    70.0f,  30.0f,  8.0f,  0.0f,  1,  true,  {245, 245, 235, 255}},
    {"Pop Quiz",       "QUIZ",       5.0f,     165.0f, 22.0f,  6.0f,  0.0f,  1,  true,  {250, 225, 90, 255}},
    {"Textbook",       "TXT",        90.0f,    50.0f,  46.0f,  14.0f, 0.7f,  5,  true,  {150, 60, 50, 255}},
    {"Essay",          "ESSAY",      35.0f,    85.0f,  38.0f,  10.0f, 0.2f,  2,  true,  {225, 235, 250, 255}},
    {"Page",           "pg",         6.0f,     115.0f, 18.0f,  5.0f,  0.0f,  1,  true,  {250, 250, 250, 255}},
    {"Group Project",  "GROUP",      450.0f,   55.0f,  72.0f,  20.0f, 0.9f,  15, true,  {240, 150, 60, 255}},
    {"The Final Exam", "FINAL EXAM", 15000.0f, 48.0f,  140.0f, 30.0f, 1.0f,  0,  false, {250, 245, 240, 255}},
    {"The Final Exam: Jungle Ops", "FINAL EXAM", 300000.0f, 60.0f, 160.0f, 40.0f, 1.0f, 0, false, {232, 236, 210, 255}},
};
static_assert(sizeof(kEnemyDefs) / sizeof(kEnemyDefs[0]) == static_cast<size_t>(EnemyType::Count),
              "Every EnemyType needs an EnemyDef");

constexpr float kCellSize = 48.0f;
constexpr float kRecycleDistance = 1500.0f;

long long CellKey(int cx, int cy) {
    // Shift as unsigned: left-shifting a negative value is undefined.
    return static_cast<long long>((static_cast<unsigned long long>(static_cast<unsigned int>(cx)) << 32) |
                                  static_cast<unsigned int>(cy));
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

constexpr float kBulletDamage = 10.0f;

void FireRing(Game& game, Vector2 from, int count, float speed, float angleOffset, float damage = kBulletDamage) {
    for (int i = 0; i < count; ++i) {
        float a = angleOffset + i * (2.0f * PI / count);
        game.SpawnEnemyBullet(from, Vector2Scale(util::FromAngle(a), speed), damage);
    }
}

// The Final Exam cycles through three paper patterns and periodically summons Pop Quizzes.
// Below half HP it attacks faster.
void UpdateBoss(Game& game, Enemy& boss, float dt) {
    const bool enraged = boss.hp < boss.maxHp * 0.5f;

    boss.summonTimer -= dt;
    if (boss.summonTimer <= 0.0f) {
        boss.summonTimer = enraged ? 6.0f : 8.0f;
        int n = enraged ? 8 : 6;
        for (int i = 0; i < n; ++i) {
            Vector2 offset = Vector2Scale(util::FromAngle(i * 2.0f * PI / n), boss.Radius() + 30.0f);
            game.SpawnEnemy(EnemyType::PopQuiz, Vector2Add(boss.pos, offset));
        }
    }

    // Spiral burst in progress.
    if (boss.burstTimer > 0.0f) {
        boss.burstTimer -= dt;
        boss.burstEmit -= dt;
        while (boss.burstEmit <= 0.0f) {
            boss.burstEmit += 0.07f;
            boss.spiralAngle += 0.35f;
            for (int arm = 0; arm < 3; ++arm) {
                float a = boss.spiralAngle + arm * (2.0f * PI / 3.0f);
                game.SpawnEnemyBullet(boss.pos, Vector2Scale(util::FromAngle(a), 210.0f), kBulletDamage);
            }
        }
        return;
    }

    boss.attackTimer -= dt;
    if (boss.attackTimer > 0.0f) return;
    boss.attackTimer = enraged ? 1.8f : 2.6f;

    Vector2 toPlayer = util::SafeNormalize(Vector2Subtract(game.player.pos, boss.pos));
    switch (boss.patternIndex % 3) {
        case 0:  // Ring of papers.
            FireRing(game, boss.pos, enraged ? 28 : 20, 190.0f, util::RandFloat(0.0f, PI));
            break;
        case 1:  // Spiral.
            boss.burstTimer = 1.8f;
            boss.burstEmit = 0.0f;
            break;
        case 2: {  // Aimed fan at the player.
            int n = enraged ? 9 : 7;
            for (int i = 0; i < n; ++i) {
                float offset = (static_cast<float>(i) - (n - 1) * 0.5f) * 0.14f;
                game.SpawnEnemyBullet(boss.pos, Vector2Scale(Vector2Rotate(toPlayer, offset), 270.0f), kBulletDamage);
            }
            break;
        }
    }
    ++boss.patternIndex;
}

// The Final Exam: Jungle Ops (secret stage). Same idea as the regular boss but
// faster and denser: four patterns, volleys of aimed fans, and it calls in
// bandana'd Group Projects as backup.
constexpr float kJungleBulletDamage = 12.0f;
constexpr int kMaxJungleElites = 4;

void UpdateJungleBoss(Game& game, Enemy& boss, float dt) {
    const bool enraged = boss.hp < boss.maxHp * 0.5f;

    boss.summonTimer -= dt;
    if (boss.summonTimer <= 0.0f) {
        boss.summonTimer = enraged ? 9.0f : 12.0f;
        int elites = 0;
        for (const Enemy& e : game.enemies) elites += (e.alive && e.IsElite()) ? 1 : 0;
        for (int i = 0; i < 2 && elites < kMaxJungleElites; ++i, ++elites) {
            Vector2 offset = Vector2Scale(util::FromAngle(util::RandFloat(0.0f, 2.0f * PI)), boss.Radius() + 70.0f);
            game.SpawnEnemy(EnemyType::GroupProject, Vector2Add(boss.pos, offset));
        }
        const int n = enraged ? 10 : 8;
        for (int i = 0; i < n; ++i) {
            Vector2 offset = Vector2Scale(util::FromAngle(i * 2.0f * PI / n), boss.Radius() + 30.0f);
            game.SpawnEnemy(EnemyType::PopQuiz, Vector2Add(boss.pos, offset));
        }
    }

    Vector2 toPlayer = util::SafeNormalize(Vector2Subtract(game.player.pos, boss.pos));

    // Follow-up volleys of an aimed fan.
    if (boss.volleys > 0) {
        boss.volleyTimer -= dt;
        if (boss.volleyTimer <= 0.0f) {
            boss.volleyTimer = 0.28f;
            --boss.volleys;
            const int n = enraged ? 15 : 11;
            for (int i = 0; i < n; ++i) {
                float offset = (static_cast<float>(i) - (n - 1) * 0.5f) * 0.11f;
                game.SpawnEnemyBullet(boss.pos, Vector2Scale(Vector2Rotate(toPlayer, offset), 330.0f),
                                      kJungleBulletDamage);
            }
        }
    }

    // Spiral burst: five arms (enraged: a second, counter-rotating set).
    if (boss.burstTimer > 0.0f) {
        boss.burstTimer -= dt;
        boss.burstEmit -= dt;
        while (boss.burstEmit <= 0.0f) {
            boss.burstEmit += 0.06f;
            boss.spiralAngle += 0.3f;
            for (int arm = 0; arm < 5; ++arm) {
                float a = boss.spiralAngle + arm * (2.0f * PI / 5.0f);
                game.SpawnEnemyBullet(boss.pos, Vector2Scale(util::FromAngle(a), 250.0f), kJungleBulletDamage);
                if (enraged) {
                    game.SpawnEnemyBullet(boss.pos, Vector2Scale(util::FromAngle(-a), 200.0f), kJungleBulletDamage);
                }
            }
        }
        return;
    }

    boss.attackTimer -= dt;
    if (boss.attackTimer > 0.0f) return;
    boss.attackTimer = enraged ? 1.15f : 1.6f;

    switch (boss.patternIndex % 4) {
        case 0:  // Double ring: a fast one and a slow one, offset.
            FireRing(game, boss.pos, enraged ? 40 : 32, 260.0f, util::RandFloat(0.0f, PI), kJungleBulletDamage);
            FireRing(game, boss.pos, enraged ? 40 : 32, 170.0f, util::RandFloat(0.0f, PI), kJungleBulletDamage);
            break;
        case 1:  // Spiral.
            boss.burstTimer = 2.2f;
            boss.burstEmit = 0.0f;
            break;
        case 2:  // Three volleys of aimed fans.
            boss.volleys = 3;
            boss.volleyTimer = 0.0f;
            break;
        case 3: {  // Streams: 8 lanes of paper, each lane a line of faster and faster balls.
            float base = util::RandFloat(0.0f, PI);
            for (int lane = 0; lane < 8; ++lane) {
                Vector2 dir = util::FromAngle(base + lane * (PI / 4.0f));
                for (int k = 0; k < 5; ++k) {
                    game.SpawnEnemyBullet(boss.pos, Vector2Scale(dir, 170.0f + 45.0f * k), kJungleBulletDamage);
                }
            }
            break;
        }
    }
    ++boss.patternIndex;
}

// Secret stage: bandana'd shooters throw crumpled paper at the player.
void UpdateShooter(Game& game, Enemy& e, float dt) {
    constexpr float kRange = 620.0f;
    e.shootTimer -= dt;
    if (e.shootTimer > 0.0f) return;
    Vector2 to = Vector2Subtract(game.player.pos, e.pos);
    if (Vector2LengthSqr(to) > kRange * kRange) {
        e.shootTimer = 0.5f;
        return;
    }
    Vector2 dir = util::SafeNormalize(to);
    if (e.IsElite()) {
        // Elites throw a ring of paper.
        e.shootTimer = util::RandFloat(4.0f, 5.5f);
        FireRing(game, e.pos, 10, 175.0f, util::RandFloat(0.0f, PI), 6.0f);
    } else {
        e.shootTimer = util::RandFloat(4.0f, 7.0f);
        game.SpawnEnemyBullet(e.pos, Vector2Scale(dir, 190.0f), 5.0f);
    }
}

// Group Projects keep "delegating" Worksheets around themselves.
void UpdateGroupProject(Game& game, Enemy& e, float dt) {
    e.summonTimer -= dt;
    if (e.summonTimer > 0.0f) return;
    e.summonTimer = 5.0f;
    const int n = 4;
    float start = util::RandFloat(0.0f, PI);
    for (int i = 0; i < n; ++i) {
        Vector2 offset = Vector2Scale(util::FromAngle(start + i * 2.0f * PI / n), e.Radius() + 25.0f);
        game.SpawnEnemy(EnemyType::Worksheet, Vector2Add(e.pos, offset));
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
    e.maxHp = def.hp * (def.scalesWithTime ? hpMultiplier : 1.0f);
    e.hp = e.maxHp;
    e.speed = def.speed * util::RandFloat(0.9f, 1.1f);
    e.size = def.size;
    e.contactDps = def.contactDps;
    e.knockbackResist = def.knockbackResist;
    e.xpValue = def.xpValue;
    if (e.IsBoss()) {
        e.speed = def.speed;
        e.attackTimer = 2.0f;
        e.summonTimer = 6.0f;
    }
    if (e.IsElite()) e.summonTimer = 3.0f;
    return e;
}

void GiveBandana(Enemy& e) {
    if (e.bandana) return;
    e.bandana = true;
    if (e.IsBoss()) return;  // the boss has its own patterns
    const bool canShoot =
        e.type == EnemyType::Worksheet || e.type == EnemyType::Essay || e.type == EnemyType::Textbook;
    e.shooter = e.IsElite() || (canShoot && util::RandFloat(0.0f, 1.0f) < 0.3f);
    e.shootTimer = util::RandFloat(2.0f, 6.0f);
}

void SlowEnemy(Enemy& e, float amount, float duration) {
    if (e.IsBoss()) amount *= 0.4f;
    else if (e.IsElite()) amount *= 0.7f;
    if (amount > e.slowAmount || e.slowTimer <= 0.0f) e.slowAmount = amount;
    if (duration > e.slowTimer) e.slowTimer = duration;
}

void UpdateEnemies(Game& game, float dt) {
    Player& player = game.player;

    for (Enemy& e : game.enemies) {
        if (!e.alive) continue;

        Vector2 toPlayer = Vector2Subtract(player.pos, e.pos);
        float distToPlayer = Vector2Length(toPlayer);

        // Regular enemies left far behind get recycled to the spawn ring so the
        // horde stays around the player.
        if (!e.IsBoss() && !e.IsElite() && distToPlayer > kRecycleDistance) {
            e.pos = Spawner::PickSpawnPoint(player.pos);
            e.knockVel = {0.0f, 0.0f};
            continue;
        }

        if (e.type == EnemyType::JungleOps) UpdateJungleBoss(game, e, dt);
        else if (e.IsBoss()) UpdateBoss(game, e, dt);
        else if (e.IsElite()) UpdateGroupProject(game, e, dt);
        if (e.shooter) UpdateShooter(game, e, dt);

        if (e.markTimer > 0.0f) e.markTimer -= dt;
        float speed = e.speed;
        if (e.slowTimer > 0.0f) {
            e.slowTimer -= dt;
            speed *= 1.0f - e.slowAmount;
        }

        Vector2 dir = util::SafeNormalize(toPlayer, {0.0f, 0.0f});
        Vector2 velocity = Vector2Add(Vector2Scale(dir, speed), e.knockVel);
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
        if (e.attackTimer > 0.0f && e.type == EnemyType::Textbook) e.attackTimer -= dt;
        Vector2 toPlayerNow = Vector2Subtract(player.pos, e.pos);
        if (Vector2LengthSqr(toPlayerNow) < touchDist * touchDist) {
            player.TakeDamage(e.contactDps * dt);
            // Textbooks shove the player away.
            if (e.type == EnemyType::Textbook && e.attackTimer <= 0.0f && !player.IsInvulnerable()) {
                e.attackTimer = 0.8f;
                player.ApplyKnockback(Vector2Scale(util::SafeNormalize(toPlayerNow), 520.0f));
                player.TakeDamage(4.0f);
            }
        }
    }

    SeparateEnemies(game.enemies, dt);
}
