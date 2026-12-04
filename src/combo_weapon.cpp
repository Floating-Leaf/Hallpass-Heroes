#include "combo_weapon.h"

#include <algorithm>
#include <cmath>

#include "config.h"
#include "game.h"
#include "render.h"
#include "util.h"

// ---------------------------------------------------------------------------
// Shared helpers
// ---------------------------------------------------------------------------

void FireTrail::Drop(Vector2 pos, float radius, float life) {
    constexpr size_t kMaxPatches = 160;
    if (patches_.size() >= kMaxPatches) patches_.erase(patches_.begin());
    patches_.push_back({pos, radius, life, life});
}

void FireTrail::Update(Game& game, float dt, float damage, float burnDps) {
    for (Patch& p : patches_) p.life -= dt;
    patches_.erase(std::remove_if(patches_.begin(), patches_.end(), [](const Patch& p) { return p.life <= 0.0f; }),
                   patches_.end());

    tick_ -= dt;
    if (tick_ > 0.0f) return;
    tick_ = 0.35f;
    for (Enemy& e : game.enemies) {
        if (!e.alive) continue;
        for (const Patch& p : patches_) {
            float reach = p.radius + e.Radius();
            if (Vector2DistanceSqr(e.pos, p.pos) > reach * reach) continue;
            e.Ignite(burnDps, 1.5f);
            game.DamageEnemy(e, damage, {0.0f, 0.0f}, 0.0f);
            break;  // one patch per enemy per tick
        }
    }
}

void FireTrail::Draw() const {
    for (const Patch& p : patches_) render::DrawFirePatch(p.pos, p.radius, p.life / p.maxLife);
}

int ChainBlasts::Detonate(Game& game, float radius, float damage, int maxDepth) {
    constexpr int kMaxPerFrame = 40;  // keeps a huge chain from stalling a frame
    int kills = 0;
    int detonated = 0;
    std::vector<Vector2> killedAt;
    while (!queue_.empty() && detonated < kMaxPerFrame) {
        Pending b = queue_.back();
        queue_.pop_back();
        ++detonated;
        killedAt.clear();
        kills += game.DamageArea(b.pos, radius, damage, 260.0f, &killedAt);
        game.AddEffect(EffectKind::Explosion, b.pos, radius, 0.35f);
        if (b.depth + 1 > maxDepth) continue;
        for (Vector2 at : killedAt) queue_.push_back({at, b.depth + 1});
    }
    queue_.clear();  // anything past the cap fizzles
    return kills;
}

// ---------------------------------------------------------------------------
// Hellhound
// ---------------------------------------------------------------------------

void HellhoundWeapon::Update(Game& game, float dt) {
    time_ += dt;
    pack_.EnsureCount(game.player.pos, kHounds);
    // Hang back at flamethrower range instead of biting.
    pack_.Steer(game, dt, kSpeed, kFlameRange * 0.45f, targets_);

    const float mult = game.DamageMultiplier();
    flameTimer_ -= dt * game.AttackSpeedMultiplier();
    const bool tick = flameTimer_ <= 0.0f;
    if (tick) flameTimer_ = kFlameTick;

    for (size_t i = 0; i < pack_.dogs.size(); ++i) {
        DogPack::Dog& dog = pack_.dogs[i];
        if (dog.flameAnim > 0.0f) dog.flameAnim -= dt;

        // Scorched paw prints.
        dog.trailTimer -= dt;
        if (dog.trailTimer <= 0.0f) {
            dog.trailTimer = 0.12f;
            trail_.Drop(dog.pos, 20.0f, 2.5f);
        }

        Enemy* target = targets_[i];
        if (!target) continue;
        if (Vector2Distance(dog.pos, target->pos) > kFlameRange + target->Radius()) continue;
        dog.flameAnim = 0.2f;
        if (!tick) continue;

        // Flame cone toward the target.
        for (Enemy& e : game.enemies) {
            if (!e.alive) continue;
            Vector2 to = Vector2Subtract(e.pos, dog.pos);
            float dist = Vector2Length(to);
            if (dist > kFlameRange + e.Radius()) continue;
            if (dist > e.Radius() && fabsf(Vector2Angle(dog.facing, Vector2Scale(to, 1.0f / dist))) > kFlameHalfAngle)
                continue;
            e.Ignite(kBurnDps * mult, 2.5f);
            if (game.DamageEnemy(e, kFlameDamage * mult, Vector2Scale(dog.facing, 1.0f), 40.0f)) {
                game.player.Heal(kHealPerKill);
            }
        }
    }
    trail_.Update(game, dt, 3.0f * mult, 8.0f * mult);
}

void HellhoundWeapon::DrawUnder(const Game& /*game*/) const { trail_.Draw(); }

void HellhoundWeapon::Draw(const Game& /*game*/) const {
    for (const DogPack::Dog& d : pack_.dogs) {
        if (d.flameAnim > 0.0f) render::DrawFlameCone(d.pos, d.facing, kFlameRange, kFlameHalfAngle, time_);
        render::DrawDog(d.pos, d.facing, d.flameAnim > 0.0f, render::DogStyle::Hellhound);
    }
}

// ---------------------------------------------------------------------------
// Fighter Jet
// ---------------------------------------------------------------------------

Vector2 FighterJetWeapon::JetPos(const Game& game, int i) const {
    float a = angle_ + (2.0f * PI * i) / kJets;
    // Slightly elliptical so the jets sweep the whole (wide) screen.
    Vector2 offset{cosf(a) * kOrbitRadius * 1.5f, sinf(a) * kOrbitRadius};
    return Vector2Add(game.player.pos, offset);
}

Vector2 FighterJetWeapon::JetDir(int i) const {
    float a = angle_ + (2.0f * PI * i) / kJets;
    // Derivative of the ellipse: the direction of travel.
    return util::SafeNormalize({-sinf(a) * 1.5f, cosf(a)});
}

void FighterJetWeapon::Update(Game& game, float dt) {
    clock_ += dt;
    const float speed = game.AttackSpeedMultiplier();
    angle_ += kOrbitSpeed * dt;
    if (angle_ > 2.0f * PI) angle_ -= 2.0f * PI;

    const float mult = game.DamageMultiplier();
    for (int i = 0; i < kJets; ++i) {
        Vector2 jet = JetPos(game, i);

        // Ramming pass.
        for (Enemy& e : game.enemies) {
            if (!e.alive) continue;
            float reach = 20.0f + e.Radius();
            if (Vector2DistanceSqr(e.pos, jet) > reach * reach) continue;
            if (!hits_.TryHit(e.id, clock_, 0.5f)) continue;
            game.DamageEnemy(e, kRamDamage * mult, JetDir(i), 150.0f);
        }

        // Strafe the nearest enemy.
        fireTimer_[i] -= dt * speed;
        if (fireTimer_[i] > 0.0f) continue;
        std::vector<Enemy*> near = game.FindNearestEnemies(jet, 340.0f, 1);
        if (near.empty()) {
            fireTimer_[i] = 0.0f;
            continue;
        }
        fireTimer_[i] = kFireInterval;
        Vector2 dir = util::SafeNormalize(Vector2Subtract(near[0]->pos, jet), JetDir(i));
        Projectile p;
        p.kind = ProjectileKind::Staple;
        p.pos = jet;
        p.vel = Vector2Scale(Vector2Rotate(dir, util::RandFloat(-0.06f, 0.06f)), 760.0f);
        p.damage = kStapleDamage * mult;
        p.radius = 6.0f;
        p.life = 0.6f;
        p.knockback = 60.0f;
        p.pierce = 1;
        game.projectiles.push_back(p);
    }
    hits_.Prune(clock_);
}

void FighterJetWeapon::Draw(const Game& game) const {
    for (int i = 0; i < kJets; ++i) render::DrawJet(JetPos(game, i), JetDir(i), 1.0f);
}

// ---------------------------------------------------------------------------
// Mechanical Pencil Minigun
// ---------------------------------------------------------------------------

void MechPencilWeapon::Update(Game& game, float dt) {
    timer_ -= dt * game.AttackSpeedMultiplier();
    if (timer_ > 0.0f) return;

    std::vector<Enemy*> targets = game.FindNearestEnemies(game.player.pos, kRange, 3);
    if (targets.empty()) {
        timer_ = 0.0f;
        return;
    }
    timer_ += kInterval;
    if (timer_ < 0.0f) timer_ = 0.0f;

    // Sweep between the three closest enemies.
    Enemy* target = targets[nextTarget_ % targets.size()];
    nextTarget_ = (nextTarget_ + 1) % 3;
    Vector2 dir = util::SafeNormalize(Vector2Subtract(target->pos, game.player.pos), game.player.facing);
    dir = Vector2Rotate(dir, util::RandFloat(-0.05f, 0.05f));

    Projectile p;
    p.kind = ProjectileKind::Lead;
    p.pos = Vector2Add(game.player.pos, Vector2Scale(dir, 14.0f));
    p.vel = Vector2Scale(dir, kSpeed);
    p.damage = kDamage * game.DamageMultiplier();
    p.radius = 5.0f;
    p.life = 0.9f;
    p.knockback = 30.0f;
    p.pierce = 1;
    game.projectiles.push_back(p);
}

// ---------------------------------------------------------------------------
// Running with Scissors
// ---------------------------------------------------------------------------

RunningScissorsWeapon::RunningScissorsWeapon() : Weapon(WeaponId::RunningScissors) {
    orbit_ = CreateWeapon(WeaponId::Scissors);
    orbit_->LevelToMax();
}

void RunningScissorsWeapon::Update(Game& game, float dt) {
    clock_ += dt;
    orbit_->Update(game, dt);

    const Player& player = game.player;
    const bool dashing = player.IsDashing();
    const float mult = game.DamageMultiplier();

    if (dashing && !wasDashing_) {
        // Fling a spiral of blades.
        float start = util::RandFloat(0.0f, 2.0f * PI);
        for (int i = 0; i < kSpiralBlades; ++i) {
            Vector2 dir = util::FromAngle(start + i * (2.0f * PI / kSpiralBlades));
            Projectile p;
            p.kind = ProjectileKind::ScissorBlade;
            p.pos = player.pos;
            p.vel = Vector2Scale(dir, 360.0f);
            p.turnRate = 2.4f;
            p.damage = kBladeDamage * mult;
            p.radius = 13.0f;
            p.life = 1.5f;
            p.knockback = 120.0f;
            p.pierce = -1;
            game.projectiles.push_back(p);
        }
    }
    wasDashing_ = dashing;

    if (dashing) trail_.push_back({player.pos, kTrailLife});
    for (TrailPoint& t : trail_) t.life -= dt;
    trail_.erase(std::remove_if(trail_.begin(), trail_.end(), [](const TrailPoint& t) { return t.life <= 0.0f; }),
                 trail_.end());

    // The slicing trail cuts anything that walks through it.
    if (!trail_.empty()) {
        for (Enemy& e : game.enemies) {
            if (!e.alive) continue;
            for (const TrailPoint& t : trail_) {
                float reach = kTrailWidth + e.Radius();
                if (Vector2DistanceSqr(e.pos, t.pos) > reach * reach) continue;
                if (trailHits_.TryHit(e.id, clock_, 0.3f)) game.DamageEnemy(e, kTrailDamage * mult, {0, 0}, 0.0f);
                break;
            }
        }
    }
    trailHits_.Prune(clock_);
}

void RunningScissorsWeapon::DrawUnder(const Game& /*game*/) const {
    for (size_t i = 1; i < trail_.size(); ++i) {
        // Consecutive trail points from different dashes are far apart: don't join them.
        if (Vector2DistanceSqr(trail_[i - 1].pos, trail_[i].pos) > 60.0f * 60.0f) continue;
        render::DrawSliceSegment(trail_[i - 1].pos, trail_[i].pos, trail_[i].life / kTrailLife, kTrailWidth);
    }
}

void RunningScissorsWeapon::Draw(const Game& game) const { orbit_->Draw(game); }

// ---------------------------------------------------------------------------
// Principal's Yardstick
// ---------------------------------------------------------------------------

void YardstickWeapon::Update(Game& game, float dt) {
    if (swingAnim_ > 0.0f) swingAnim_ -= dt;
    timer_ -= dt * game.AttackSpeedMultiplier();
    if (timer_ > 0.0f) return;
    timer_ = kCooldown;

    // Alternate front and back so the whole screen gets swept.
    swingDir_ = flip_ ? Vector2Negate(game.player.facing) : game.player.facing;
    flip_ = !flip_;
    swingAnim_ = kSwingTime;
    SweepArc(game, swingDir_, kRange, kArc, kDamage * game.DamageMultiplier(), kKnockback);
}

void YardstickWeapon::Draw(const Game& game) const {
    if (swingAnim_ <= 0.0f) return;
    render::DrawRulerSwing(game.player.pos, swingDir_, kRange, kArc, 1.0f - swingAnim_ / kSwingTime);
}

// ---------------------------------------------------------------------------
// Devil Dog Gone Wild
// ---------------------------------------------------------------------------

DevilDogWeapon::DevilDogWeapon() : Weapon(WeaponId::DevilDog) {}

void DevilDogWeapon::StartCharge(Game& game) {
    const Vector2 player = game.player.pos;
    Vector2 goal;
    if (Vector2Distance(pos_, player) > 650.0f) {
        goal = player;  // too far out: charge back through the player's area
    } else {
        // Charge at a random enemy near the player, preferring the crowd.
        std::vector<Enemy*> near = game.FindNearestEnemies(player, 500.0f, 12);
        if (near.empty()) {
            goal = Vector2Add(player, Vector2Scale(util::FromAngle(util::RandFloat(0.0f, 2.0f * PI)), 200.0f));
        } else {
            goal = near[util::RandInt(0, static_cast<int>(near.size()) - 1)]->pos;
        }
    }
    Vector2 to = Vector2Subtract(goal, pos_);
    dir_ = util::SafeNormalize(to, dir_);
    // Overshoot the target so it barrels through the crowd.
    chargeTime_ = fminf((Vector2Length(to) + 260.0f) / kChargeSpeed, 1.1f);
}

void DevilDogWeapon::Update(Game& game, float dt) {
    clock_ += dt;
    hounds_.Update(game, dt);
    const float mult = game.DamageMultiplier();

    if (!placed_) {
        placed_ = true;
        pos_ = Vector2Add(game.player.pos, {-40.0f, 30.0f});
    }

    if (chargeTime_ > 0.0f) {
        chargeTime_ -= dt;
        pos_ = Vector2Add(pos_, Vector2Scale(dir_, kChargeSpeed * dt));
        const float limit = cfg::kMapHalfExtent - kBodyRadius;
        pos_.x = Clamp(pos_.x, -limit, limit);
        pos_.y = Clamp(pos_.y, -limit, limit);

        for (Enemy& e : game.enemies) {
            if (!e.alive) continue;
            float reach = kBodyRadius + e.Radius();
            if (Vector2DistanceSqr(e.pos, pos_) > reach * reach) continue;
            if (!hits_.TryHit(e.id, clock_, 0.4f)) continue;
            // Knock enemies aside, off the charge line.
            Vector2 side{-dir_.y, dir_.x};
            if (Vector2DotProduct(Vector2Subtract(e.pos, pos_), side) < 0.0f) side = Vector2Negate(side);
            if (game.DamageEnemy(e, kChargeDamage * mult, side, 380.0f)) OnKill(e.pos);
        }

        trailTimer_ -= dt;
        if (trailTimer_ <= 0.0f) {
            trailTimer_ = 0.05f;
            trail_.Drop(pos_, 26.0f, 3.0f);
        }
        if (chargeTime_ <= 0.0f) restTime_ = 0.25f;
    } else {
        restTime_ -= dt * game.AttackSpeedMultiplier();
        if (restTime_ <= 0.0f) StartCharge(game);
    }

    // Flamethrower pack: constant aura around the dog.
    auraTimer_ -= dt;
    if (auraTimer_ <= 0.0f) {
        auraTimer_ = 0.2f;
        for (Enemy& e : game.enemies) {
            if (!e.alive) continue;
            float reach = kAuraRadius + e.Radius();
            if (Vector2DistanceSqr(e.pos, pos_) > reach * reach) continue;
            e.Ignite(16.0f * mult, 2.5f);
            if (game.DamageEnemy(e, kAuraDamage * mult, {0, 0}, 0.0f)) OnKill(e.pos);
        }
    }

    int kills = blasts_.Detonate(game, kBlastRadius, kBlastDamage * mult, kMaxChain);
    if (kills > 0) game.player.Heal(0.5f * kills);
    trail_.Update(game, dt, 4.0f * mult, 10.0f * mult);
    hits_.Prune(clock_);
}

void DevilDogWeapon::DrawUnder(const Game& game) const {
    trail_.Draw();
    hounds_.DrawUnder(game);
}

void DevilDogWeapon::Draw(const Game& game) const {
    hounds_.Draw(game);
    render::DrawFlameAura(pos_, kAuraRadius, clock_);
    render::DrawDog(pos_, dir_, chargeTime_ > 0.0f, render::DogStyle::Devil);
}

// ---------------------------------------------------------------------------
// Pop Quiz Air Raid
// ---------------------------------------------------------------------------

AirRaidWeapon::AirRaidWeapon() : Weapon(WeaponId::AirRaid) {
    jets_ = CreateWeapon(WeaponId::FighterJet);
    minigun_ = CreateWeapon(WeaponId::MechPencil);
}

void AirRaidWeapon::StartRun(Game& game) {
    // Fly over a random enemy near the player (or the player if it's quiet).
    Vector2 center = game.player.pos;
    std::vector<Enemy*> near = game.FindNearestEnemies(game.player.pos, 450.0f, 20);
    if (!near.empty()) center = near[util::RandInt(0, static_cast<int>(near.size()) - 1)]->pos;

    Vector2 dir = util::FromAngle(util::RandFloat(0.0f, 2.0f * PI));
    Vector2 side{-dir.y, dir.x};
    // Two bombers in formation: two parallel rows.
    for (float offset : {-55.0f, 55.0f}) {
        Bomber b;
        b.start = Vector2Add(Vector2Subtract(center, Vector2Scale(dir, kRunLength * 0.5f)), Vector2Scale(side, offset));
        b.dir = dir;
        b.traveled = 0.0f;
        b.nextDrop = kRunLength * 0.15f;  // start dropping once on screen
        bombers_.push_back(b);
    }
}

void AirRaidWeapon::Update(Game& game, float dt) {
    jets_->Update(game, dt);
    minigun_->Update(game, dt);

    runTimer_ -= dt * game.AttackSpeedMultiplier();
    if (runTimer_ <= 0.0f) {
        runTimer_ = kRunInterval;
        StartRun(game);
    }

    for (Bomber& b : bombers_) {
        b.traveled += kBomberSpeed * dt;
        while (b.traveled >= b.nextDrop && b.nextDrop <= kRunLength * 0.85f) {
            bombs_.push_back({Vector2Add(b.start, Vector2Scale(b.dir, b.nextDrop)), kFuse});
            b.nextDrop += kDropSpacing;
        }
    }
    bombers_.erase(std::remove_if(bombers_.begin(), bombers_.end(),
                                  [](const Bomber& b) { return b.traveled > kRunLength; }),
                   bombers_.end());

    const float damage = kBombDamage * game.DamageMultiplier();
    for (Bomb& bomb : bombs_) {
        bomb.fuse -= dt;
        if (bomb.fuse > 0.0f) continue;
        game.DamageArea(bomb.pos, kBombRadius, damage, 220.0f);
        game.AddEffect(EffectKind::Explosion, bomb.pos, kBombRadius, 0.35f);
    }
    bombs_.erase(std::remove_if(bombs_.begin(), bombs_.end(), [](const Bomb& b) { return b.fuse <= 0.0f; }),
                 bombs_.end());
}

void AirRaidWeapon::Draw(const Game& game) const {
    for (const Bomb& b : bombs_) render::DrawBomb(b.pos, b.fuse / kFuse);
    jets_->Draw(game);
    minigun_->Draw(game);
    for (const Bomber& b : bombers_) {
        render::DrawJet(Vector2Add(b.start, Vector2Scale(b.dir, b.traveled)), b.dir, 1.8f);
    }
}

// ---------------------------------------------------------------------------
// Expelled
// ---------------------------------------------------------------------------

ExpelledWeapon::ExpelledWeapon() : Weapon(WeaponId::Expelled) {
    scissors_ = CreateWeapon(WeaponId::RunningScissors);
    yardstick_ = CreateWeapon(WeaponId::Yardstick);
}

void ExpelledWeapon::Update(Game& game, float dt) {
    scissors_->Update(game, dt);
    yardstick_->Update(game, dt);

    const bool dashing = game.player.IsDashing();
    if (dashing && !wasDashing_) {
        // Screen-clearing charge.
        const Vector2 center = game.player.pos;
        const float mult = game.DamageMultiplier();
        for (Enemy& e : game.enemies) {
            if (!e.alive) continue;
            Vector2 to = Vector2Subtract(e.pos, center);
            float reach = kClearRadius + e.Radius();
            if (Vector2LengthSqr(to) > reach * reach) continue;
            Vector2 knock = util::SafeNormalize(to);
            float damage = kClearDamage * mult;
            if (e.IsElite()) damage = e.hp + 1.0f;  // elites are deleted outright
            else if (e.IsBoss()) damage = kBossDamage * mult;
            game.DamageEnemy(e, damage, knock, kKnockback);
        }
        game.AddEffect(EffectKind::Shockwave, center, kClearRadius, 0.5f);
    }
    wasDashing_ = dashing;
}

void ExpelledWeapon::DrawUnder(const Game& game) const { scissors_->DrawUnder(game); }

void ExpelledWeapon::Draw(const Game& game) const {
    scissors_->Draw(game);
    yardstick_->Draw(game);
}
