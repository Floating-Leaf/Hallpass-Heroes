#include "weapon.h"

#include <vector>

#include "game.h"
#include "util.h"

void Weapon::LevelUp() {
    if (IsMaxLevel()) return;
    ++level_;
    OnLevelUp(level_);
}

// ---------------------------------------------------------------------------
// Pencil
// ---------------------------------------------------------------------------

void PencilWeapon::Update(Game& game, float dt) {
    timer_ -= dt * game.AttackSpeedMultiplier();
    if (timer_ > 0.0f) return;

    std::vector<Enemy*> targets = game.FindNearestEnemies(game.player.pos, range_, count_);
    if (targets.empty()) {
        timer_ = 0.0f;  // stay ready, fire as soon as something is in range
        return;
    }
    timer_ = cooldown_;

    for (int i = 0; i < count_; ++i) {
        Enemy* target = targets[i % targets.size()];
        Vector2 dir = util::SafeNormalize(Vector2Subtract(target->pos, game.player.pos), game.player.facing);
        // Extra pencils aimed at an already-targeted enemy fan out slightly.
        if (i >= static_cast<int>(targets.size())) {
            float spread = 0.12f * static_cast<float>(i / targets.size());
            dir = Vector2Rotate(dir, (i % 2 == 0) ? spread : -spread);
        }

        Projectile p;
        p.kind = ProjectileKind::Pencil;
        p.pos = game.player.pos;
        p.vel = Vector2Scale(dir, speed_);
        p.damage = damage_ * game.DamageMultiplier();
        p.radius = 6.0f;
        p.life = 1.4f;
        p.knockback = 60.0f;
        p.pierce = 0;
        game.projectiles.push_back(p);
    }
}

void PencilWeapon::OnLevelUp(int newLevel) {
    damage_ += 4.0f;
    switch (newLevel) {
        case 2: count_ += 1; break;
        case 3: cooldown_ *= 0.8f; break;
        case 4: speed_ *= 1.25f; break;
        case 5: count_ += 1; break;
        default: break;
    }
}

// ---------------------------------------------------------------------------

std::unique_ptr<Weapon> CreateWeapon(WeaponId id) {
    switch (id) {
        case WeaponId::Pencil: return std::make_unique<PencilWeapon>();
    }
    return nullptr;
}
