#include "weapon.h"

#include <algorithm>
#include <cmath>

#include "combo_weapon.h"
#include "game.h"
#include "render.h"
#include "util.h"

void Weapon::LevelUp() {
    if (IsMaxLevel()) return;
    ++level_;
    OnLevelUp(level_);
}

bool HitCooldowns::TryHit(int enemyId, float now, float cooldown) {
    auto it = readyAt_.find(enemyId);
    if (it != readyAt_.end() && now < it->second) return false;
    readyAt_[enemyId] = now + cooldown;
    return true;
}

void HitCooldowns::Prune(float now) {
    for (auto it = readyAt_.begin(); it != readyAt_.end();) {
        if (now >= it->second) it = readyAt_.erase(it);
        else ++it;
    }
}

namespace {

// Direction the player is moving, or the last direction they moved in.
Vector2 AimDirection(const Game& game) { return game.player.facing; }

}  // namespace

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
// Paper Plane
// ---------------------------------------------------------------------------

void PaperPlaneWeapon::Update(Game& game, float dt) {
    timer_ -= dt * game.AttackSpeedMultiplier();
    if (timer_ > 0.0f) return;
    timer_ = cooldown_;

    Vector2 aim = AimDirection(game);
    const float spread = 0.2f;
    for (int i = 0; i < count_; ++i) {
        float offset = (static_cast<float>(i) - (count_ - 1) * 0.5f) * spread;
        Projectile p;
        p.kind = ProjectileKind::PaperPlane;
        p.pos = game.player.pos;
        p.vel = Vector2Scale(Vector2Rotate(aim, offset), speed_);
        p.damage = damage_ * game.DamageMultiplier();
        p.radius = size_;
        p.life = 2.2f;
        p.knockback = 40.0f;
        p.pierce = -1;
        game.projectiles.push_back(p);
    }
}

void PaperPlaneWeapon::OnLevelUp(int newLevel) {
    damage_ += 5.0f;
    switch (newLevel) {
        case 2: count_ += 1; break;
        case 3: size_ *= 1.4f; break;
        case 4: cooldown_ *= 0.75f; break;
        case 5: count_ += 1; break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
// Stapler
// ---------------------------------------------------------------------------

void StaplerWeapon::Update(Game& game, float dt) {
    timer_ -= dt * game.AttackSpeedMultiplier();
    if (timer_ > 0.0f) return;
    timer_ = cooldown_;

    Vector2 aim = AimDirection(game);
    const float cone = 0.9f;  // total cone width in radians (~50 degrees)
    for (int i = 0; i < count_; ++i) {
        float t = count_ > 1 ? static_cast<float>(i) / (count_ - 1) : 0.5f;
        float angle = (t - 0.5f) * cone + util::RandFloat(-0.05f, 0.05f);
        Projectile p;
        p.kind = ProjectileKind::Staple;
        p.pos = game.player.pos;
        p.vel = Vector2Scale(Vector2Rotate(aim, angle), speed_ * util::RandFloat(0.9f, 1.1f));
        p.damage = damage_ * game.DamageMultiplier();
        p.radius = 5.0f;
        p.life = life_;
        p.knockback = 90.0f;
        p.pierce = 0;
        game.projectiles.push_back(p);
    }
}

void StaplerWeapon::OnLevelUp(int newLevel) {
    damage_ += 2.5f;
    switch (newLevel) {
        case 2: count_ += 2; break;
        case 3: cooldown_ *= 0.75f; break;
        case 4: life_ *= 1.4f; break;
        case 5: count_ += 3; break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
// Dog
// ---------------------------------------------------------------------------

namespace {
constexpr float kDogLeashRange = 420.0f;  // dogs only chase enemies this close to the player
constexpr float kDogLoseRange = 520.0f;   // a locked target is dropped beyond this (hysteresis)
}  // namespace

void DogPack::EnsureCount(Vector2 near, int count) {
    while (static_cast<int>(dogs.size()) < count) {
        Dog d;
        d.pos = Vector2Add(near, {util::RandFloat(-30.0f, 30.0f), util::RandFloat(-30.0f, 30.0f)});
        dogs.push_back(d);
    }
}

bool DogPack::TargetSharedWithEarlierDog(size_t dogIndex) const {
    int id = dogs[dogIndex].targetId;
    if (id == 0) return false;
    for (size_t j = 0; j < dogIndex; ++j) {
        if (dogs[j].targetId == id) return true;
    }
    return false;
}

Enemy* DogPack::PickTarget(Game& game, const Dog& dog, size_t dogIndex, bool* isFree) const {
    Enemy* bestFree = nullptr;
    Enemy* bestAny = nullptr;
    float bestFreeDist = 0.0f;
    float bestAnyDist = 0.0f;
    for (Enemy& e : game.enemies) {
        if (!e.alive) continue;
        if (Vector2DistanceSqr(e.pos, game.player.pos) > kDogLeashRange * kDogLeashRange) continue;
        float d = Vector2DistanceSqr(e.pos, dog.pos);
        if (!bestAny || d < bestAnyDist) {
            bestAny = &e;
            bestAnyDist = d;
        }
        bool taken = false;
        for (size_t j = 0; j < dogs.size(); ++j) {
            if (j != dogIndex && dogs[j].targetId == e.id) taken = true;
        }
        if (!taken && (!bestFree || d < bestFreeDist)) {
            bestFree = &e;
            bestFreeDist = d;
        }
    }
    if (isFree) *isFree = bestFree != nullptr;
    return bestFree ? bestFree : bestAny;
}

void DogPack::Steer(Game& game, float dt, float speed, float standoff, std::vector<Enemy*>& targets) {
    targets.assign(dogs.size(), nullptr);
    for (size_t i = 0; i < dogs.size(); ++i) {
        Dog& dog = dogs[i];

        // Stay locked on the current target until it dies or strays too far from the player.
        Enemy* target = dog.targetId ? game.FindEnemyById(dog.targetId) : nullptr;
        if (target && Vector2Distance(target->pos, game.player.pos) > kDogLoseRange) target = nullptr;
        if (!target) {
            target = PickTarget(game, dog, i);
        } else if (TargetSharedWithEarlierDog(i)) {
            // Two dogs on one enemy (e.g. it was the only one around): spread out
            // as soon as there is an unclaimed enemy. The new lock is unshared, so this never flip-flops.
            bool isFree = false;
            Enemy* other = PickTarget(game, dog, i, &isFree);
            if (other && isFree) target = other;
        }
        dog.targetId = target ? target->id : 0;
        targets[i] = target;

        Vector2 goal;
        if (target) {
            goal = target->pos;
        } else {
            // Heel: trot back beside the player.
            Vector2 side = Vector2Scale(Vector2Rotate(game.player.facing, 2.3f + i * 0.8f), 40.0f);
            goal = Vector2Add(game.player.pos, side);
        }

        Vector2 toGoal = Vector2Subtract(goal, dog.pos);
        float dist = Vector2Length(toGoal);
        float stopDist = target ? target->Radius() + standoff : 6.0f;
        if (target && dist > 0.001f) dog.facing = Vector2Scale(toGoal, 1.0f / dist);
        if (dist > stopDist) {
            Vector2 dir = Vector2Scale(toGoal, 1.0f / dist);
            // Sprint to catch up if far behind.
            float s = speed * (dist > 300.0f ? 1.8f : 1.0f);
            dog.pos = Vector2Add(dog.pos, Vector2Scale(dir, fminf(s * dt, dist - stopDist)));
            dog.facing = dir;
        }
    }
}

DogWeapon::DogWeapon() : Weapon(WeaponId::Dog) {}

void DogWeapon::Update(Game& game, float dt) {
    pack_.EnsureCount(game.player.pos, dogCount_);
    const float reach = 18.0f;
    pack_.Steer(game, dt, speed_, reach * 0.5f, targets_);

    for (size_t i = 0; i < pack_.dogs.size(); ++i) {
        DogPack::Dog& dog = pack_.dogs[i];
        dog.biteTimer -= dt * game.AttackSpeedMultiplier();
        if (dog.biteAnim > 0.0f) dog.biteAnim -= dt;

        Enemy* target = targets_[i];
        if (!target || dog.biteTimer > 0.0f) continue;
        if (Vector2Distance(dog.pos, target->pos) > target->Radius() + reach) continue;

        dog.biteTimer = biteCooldown_;
        dog.biteAnim = 0.15f;
        const float damage = damage_ * game.DamageMultiplier();
        Vector2 center = target->pos;
        // Bite the target, plus splash on anything close to it.
        for (Enemy& e : game.enemies) {
            if (!e.alive) continue;
            bool isTarget = &e == target;
            if (!isTarget && Vector2Distance(e.pos, center) > biteRadius_ + e.Radius()) continue;
            Vector2 knock = util::SafeNormalize(Vector2Subtract(e.pos, dog.pos));
            if (game.DamageEnemy(e, damage, knock, 120.0f)) game.player.Heal(healPerKill_);
        }
        if (!target->alive) dog.targetId = 0;
    }
}

void DogWeapon::Draw(const Game& /*game*/) const {
    for (const DogPack::Dog& d : pack_.dogs) render::DrawDog(d.pos, d.facing, d.biteAnim > 0.0f, render::DogStyle::Normal);
}

void DogWeapon::OnLevelUp(int newLevel) {
    damage_ += 6.0f;
    switch (newLevel) {
        case 2: speed_ *= 1.25f; break;
        case 3: biteCooldown_ *= 0.75f; break;
        case 4: biteRadius_ *= 2.0f; healPerKill_ += 1.0f; break;
        case 5: dogCount_ += 1; break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
// Lighter
// ---------------------------------------------------------------------------

void LighterWeapon::Update(Game& game, float dt) {
    time_ += dt;
    timer_ -= dt * game.AttackSpeedMultiplier();
    if (timer_ > 0.0f) return;
    timer_ = tickInterval_;

    const float damage = damage_ * game.DamageMultiplier();
    const float burn = burnDps_ * game.DamageMultiplier();
    for (Enemy& e : game.enemies) {
        if (!e.alive) continue;
        if (Vector2Distance(e.pos, game.player.pos) > radius_ + e.Radius()) continue;
        e.Ignite(burn, burnDuration_);
        game.DamageEnemy(e, damage, {0.0f, 0.0f}, 0.0f);
    }
}

void LighterWeapon::Draw(const Game& game) const { render::DrawFlameAura(game.player.pos, radius_, time_); }

void LighterWeapon::OnLevelUp(int newLevel) {
    damage_ += 2.0f;
    switch (newLevel) {
        case 2: radius_ *= 1.2f; break;
        case 3: tickInterval_ *= 0.75f; break;
        case 4: radius_ *= 1.2f; break;
        case 5: burnDps_ *= 2.0f; break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
// Ruler
// ---------------------------------------------------------------------------

void SweepArc(Game& game, Vector2 dir, float range, float arc, float damage, float knockback) {
    const float halfArc = arc * 0.5f;
    for (Enemy& e : game.enemies) {
        if (!e.alive) continue;
        Vector2 to = Vector2Subtract(e.pos, game.player.pos);
        float dist = Vector2Length(to);
        if (dist > range + e.Radius()) continue;
        Vector2 toDir = util::SafeNormalize(to, dir);
        // Enemies overlapping the player always get hit.
        if (dist > game.player.radius + e.Radius() && fabsf(Vector2Angle(dir, toDir)) > halfArc) continue;
        game.DamageEnemy(e, damage, toDir, knockback);
    }
}

void RulerWeapon::Swipe(Game& game, Vector2 dir) {
    SweepArc(game, dir, range_, arc_, damage_ * game.DamageMultiplier(), knockback_);
}

void RulerWeapon::Update(Game& game, float dt) {
    if (swingAnim_ > 0.0f) swingAnim_ -= dt;
    timer_ -= dt * game.AttackSpeedMultiplier();
    if (timer_ > 0.0f) return;
    timer_ = cooldown_;

    swingDir_ = AimDirection(game);
    swingAnim_ = kSwingTime;
    Swipe(game, swingDir_);
    if (backSwipe_) Swipe(game, Vector2Negate(swingDir_));
}

void RulerWeapon::Draw(const Game& game) const {
    if (swingAnim_ <= 0.0f) return;
    float progress = 1.0f - swingAnim_ / kSwingTime;
    render::DrawRulerSwing(game.player.pos, swingDir_, range_, arc_, progress);
    if (backSwipe_) render::DrawRulerSwing(game.player.pos, Vector2Negate(swingDir_), range_, arc_, progress);
}

void RulerWeapon::OnLevelUp(int newLevel) {
    damage_ += 8.0f;
    switch (newLevel) {
        case 2: range_ *= 1.2f; arc_ *= 1.15f; break;
        case 3: cooldown_ *= 0.8f; break;
        case 4: knockback_ *= 1.5f; break;
        case 5: backSwipe_ = true; break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
// Scissors
// ---------------------------------------------------------------------------

Vector2 ScissorsWeapon::BladePos(const Game& game, int i) const {
    float a = angle_ + (2.0f * PI * i) / count_;
    return Vector2Add(game.player.pos, Vector2Scale(util::FromAngle(a), orbitRadius_));
}

void ScissorsWeapon::Update(Game& game, float dt) {
    clock_ += dt;
    angle_ += angularSpeed_ * game.AttackSpeedMultiplier() * dt;
    if (angle_ > 2.0f * PI) angle_ -= 2.0f * PI;

    const float damage = damage_ * game.DamageMultiplier();
    for (int i = 0; i < count_; ++i) {
        Vector2 blade = BladePos(game, i);
        for (Enemy& e : game.enemies) {
            if (!e.alive) continue;
            if (Vector2Distance(e.pos, blade) > bladeRadius_ + e.Radius()) continue;
            if (!hits_.TryHit(e.id, clock_, hitCooldown_)) continue;
            Vector2 knock = util::SafeNormalize(Vector2Subtract(e.pos, game.player.pos));
            game.DamageEnemy(e, damage, knock, 80.0f);
        }
    }
    hits_.Prune(clock_);
}

void ScissorsWeapon::Draw(const Game& game) const {
    for (int i = 0; i < count_; ++i) {
        float a = angle_ + (2.0f * PI * i) / count_;
        render::DrawScissorBlade(BladePos(game, i), a + PI * 0.5f, bladeRadius_);
    }
}

void ScissorsWeapon::OnLevelUp(int newLevel) {
    damage_ += 4.0f;
    switch (newLevel) {
        case 2: count_ += 1; break;
        case 3: angularSpeed_ *= 1.3f; break;
        case 4: orbitRadius_ *= 1.25f; bladeRadius_ *= 1.25f; break;
        case 5: count_ += 1; break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
// Glue Stick
// ---------------------------------------------------------------------------

void GlueStickWeapon::Update(Game& game, float dt) {
    for (Puddle& p : puddles_) p.life -= dt;
    puddles_.erase(std::remove_if(puddles_.begin(), puddles_.end(), [](const Puddle& p) { return p.life <= 0.0f; }),
                   puddles_.end());

    timer_ -= dt * game.AttackSpeedMultiplier();
    if (timer_ <= 0.0f) {
        timer_ = cooldown_;
        // Glue goes where the homework is: the closest enemies, else at your feet.
        std::vector<Enemy*> targets = game.FindNearestEnemies(game.player.pos, 320.0f, count_);
        for (int i = 0; i < count_; ++i) {
            Vector2 at = game.player.pos;
            if (i < static_cast<int>(targets.size())) at = targets[i]->pos;
            else at = Vector2Add(at, {util::RandFloat(-60.0f, 60.0f), util::RandFloat(-60.0f, 60.0f)});
            puddles_.push_back({at, life_, life_, radius_});
        }
    }

    tick_ -= dt;
    const bool damageTick = tick_ <= 0.0f;
    if (damageTick) tick_ += kTickInterval;
    const float damage = damage_ * game.DamageMultiplier();
    for (Enemy& e : game.enemies) {
        if (!e.alive) continue;
        for (const Puddle& p : puddles_) {
            if (Vector2Distance(e.pos, p.pos) > p.radius + e.Radius() * 0.5f) continue;
            SlowEnemy(e, slow_, 0.3f);
            if (damageTick) game.DamageEnemy(e, damage, {0.0f, 0.0f}, 0.0f);
            break;  // overlapping puddles don't stack
        }
    }
}

void GlueStickWeapon::DrawUnder(const Game& /*game*/) const {
    for (const Puddle& p : puddles_) render::DrawGluePuddle(p.pos, p.radius, p.life / p.maxLife);
}

void GlueStickWeapon::OnLevelUp(int newLevel) {
    damage_ += 1.5f;
    switch (newLevel) {
        case 2: radius_ *= 1.25f; break;
        case 3: count_ += 1; break;
        case 4: slow_ = 0.55f; life_ *= 1.4f; break;
        case 5: count_ += 1; break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
// Highlighter
// ---------------------------------------------------------------------------

void HighlighterWeapon::Update(Game& game, float dt) {
    for (Stroke& s : strokes_) s.life -= dt;
    strokes_.erase(std::remove_if(strokes_.begin(), strokes_.end(), [](const Stroke& s) { return s.life <= 0.0f; }),
                   strokes_.end());

    timer_ -= dt * game.AttackSpeedMultiplier();
    if (timer_ > 0.0f) return;

    // Prefer enemies that are not marked yet, closest first.
    std::vector<Enemy*> nearby = game.FindNearestEnemies(game.player.pos, range_, count_ * 3);
    if (nearby.empty()) {
        timer_ = 0.0f;
        return;
    }
    timer_ = cooldown_;
    std::stable_partition(nearby.begin(), nearby.end(), [](const Enemy* e) { return !e->IsMarked(); });
    const float damage = damage_ * game.DamageMultiplier();
    const int n = std::min(count_, static_cast<int>(nearby.size()));
    for (int i = 0; i < n; ++i) {
        Enemy& e = *nearby[i];
        e.markTimer = markDuration_;
        e.markBonus = markBonus_;
        strokes_.push_back({e.pos, kStrokeTime});
        game.DamageEnemy(e, damage, {0.0f, 0.0f}, 0.0f);
    }
}

void HighlighterWeapon::Draw(const Game& game) const {
    for (const Stroke& s : strokes_) render::DrawHighlightStroke(game.player.pos, s.to, s.life / kStrokeTime);
}

void HighlighterWeapon::OnLevelUp(int newLevel) {
    damage_ += 3.0f;
    switch (newLevel) {
        case 2: count_ += 1; break;
        case 3: markBonus_ += 0.10f; break;
        case 4: cooldown_ *= 0.75f; range_ *= 1.2f; break;
        case 5: count_ += 2; break;
        default: break;
    }
}

// ---------------------------------------------------------------------------

std::unique_ptr<Weapon> CreateWeapon(WeaponId id) {
    switch (id) {
        case WeaponId::PaperPlane: return std::make_unique<PaperPlaneWeapon>();
        case WeaponId::Stapler: return std::make_unique<StaplerWeapon>();
        case WeaponId::Dog: return std::make_unique<DogWeapon>();
        case WeaponId::Lighter: return std::make_unique<LighterWeapon>();
        case WeaponId::Pencil: return std::make_unique<PencilWeapon>();
        case WeaponId::Ruler: return std::make_unique<RulerWeapon>();
        case WeaponId::Scissors: return std::make_unique<ScissorsWeapon>();
        case WeaponId::GlueStick: return std::make_unique<GlueStickWeapon>();
        case WeaponId::Highlighter: return std::make_unique<HighlighterWeapon>();
        case WeaponId::Hellhound: return std::make_unique<HellhoundWeapon>();
        case WeaponId::FighterJet: return std::make_unique<FighterJetWeapon>();
        case WeaponId::MechPencil: return std::make_unique<MechPencilWeapon>();
        case WeaponId::RunningScissors: return std::make_unique<RunningScissorsWeapon>();
        case WeaponId::Yardstick: return std::make_unique<YardstickWeapon>();
        case WeaponId::DevilDog: return std::make_unique<DevilDogWeapon>();
        case WeaponId::AirCav: return std::make_unique<AirCavWeapon>();
        case WeaponId::Expelled: return std::make_unique<ExpelledWeapon>();
        case WeaponId::Count: break;
    }
    return nullptr;
}
