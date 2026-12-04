#pragma once

#include <memory>
#include <unordered_map>
#include <vector>

#include "items.h"
#include "raylib.h"

class Game;
struct Enemy;

// Base class for all auto-firing weapons.
// Each level adds damage plus one of: count, size, speed or cooldown.
// Upgrade text for the level-up cards lives in items.cpp; keep them in sync.
class Weapon {
public:
    explicit Weapon(WeaponId id) : id_(id) {}
    virtual ~Weapon() = default;

    virtual void Update(Game& game, float dt) = 0;
    // World-space drawing for weapons with persistent visuals (auras, orbits...).
    // Implementations call into render:: so shapes can become sprites later.
    virtual void Draw(const Game& /*game*/) const {}
    // Drawn below enemies (ground effects such as fire trails).
    virtual void DrawUnder(const Game& /*game*/) const {}

    const char* Name() const { return GetWeaponInfo(id_).name; }
    WeaponId Id() const { return id_; }
    int Level() const { return level_; }
    int MaxLevel() const { return GetWeaponMaxLevel(id_); }
    bool IsMaxLevel() const { return level_ >= MaxLevel(); }
    void LevelUp();
    void LevelToMax() {
        while (!IsMaxLevel()) LevelUp();
    }

protected:
    // Combos and ultimates are single-level, so they need no upgrades.
    virtual void OnLevelUp(int /*newLevel*/) {}

    WeaponId id_;
    int level_ = 1;
};

// Tracks per-enemy hit cooldowns for weapons that touch the same enemy
// many frames in a row (orbits, auras).
class HitCooldowns {
public:
    // True if `enemyId` may be hit now; if so, starts its cooldown.
    bool TryHit(int enemyId, float now, float cooldown);
    void Prune(float now);

private:
    std::unordered_map<int, float> readyAt_;
};

// Hits every enemy inside a circular sector (plus anything overlapping the
// player). Shared by the Ruler and Principal's Yardstick.
void SweepArc(Game& game, Vector2 dir, float range, float arc, float damage, float knockback);

// Movement and targeting shared by every dog weapon: each dog locks onto a
// nearby enemy (spreading out across targets) or heels beside the player.
class DogPack {
public:
    struct Dog {
        Vector2 pos{0.0f, 0.0f};
        Vector2 facing{1.0f, 0.0f};
        float biteTimer = 0.0f;
        float biteAnim = 0.0f;   // > 0 right after a bite
        float flameAnim = 0.0f;  // > 0 while breathing fire
        float trailTimer = 0.0f;
        int targetId = 0;        // enemy this dog is locked onto (0 = none)
    };

    void EnsureCount(Vector2 near, int count);
    // Retargets and moves every dog. `standoff` is how far from the target's
    // edge a dog stops. Fills `targets` with each dog's target (or nullptr).
    void Steer(Game& game, float dt, float speed, float standoff, std::vector<Enemy*>& targets);

    std::vector<Dog> dogs;

private:
    // Nearest enemy to `dog` within the leash, preferring ones no other dog is chasing.
    // `isFree` reports whether the result is unclaimed by the other dogs.
    Enemy* PickTarget(Game& game, const Dog& dog, size_t dogIndex, bool* isFree = nullptr) const;
    bool TargetSharedWithEarlierDog(size_t dogIndex) const;
};

// Throws pencils like darts at the nearest enemies.
class PencilWeapon : public Weapon {
public:
    PencilWeapon() : Weapon(WeaponId::Pencil) {}
    void Update(Game& game, float dt) override;

protected:
    void OnLevelUp(int newLevel) override;

private:
    float damage_ = 12.0f;
    float cooldown_ = 0.8f;
    float speed_ = 560.0f;
    int count_ = 1;
    float range_ = 520.0f;
    float timer_ = 0.3f;
};

// Paper planes fly in the facing direction and pierce everything.
class PaperPlaneWeapon : public Weapon {
public:
    PaperPlaneWeapon() : Weapon(WeaponId::PaperPlane) {}
    void Update(Game& game, float dt) override;

protected:
    void OnLevelUp(int newLevel) override;

private:
    float damage_ = 10.0f;
    float cooldown_ = 1.5f;
    float speed_ = 430.0f;
    float size_ = 12.0f;
    int count_ = 1;
    float timer_ = 0.2f;
};

// Short-range cone of staples in the movement direction.
class StaplerWeapon : public Weapon {
public:
    StaplerWeapon() : Weapon(WeaponId::Stapler) {}
    void Update(Game& game, float dt) override;

protected:
    void OnLevelUp(int newLevel) override;

private:
    float damage_ = 6.0f;
    float cooldown_ = 1.2f;
    float speed_ = 620.0f;
    float life_ = 0.32f;
    int count_ = 5;
    float timer_ = 0.2f;
};

// Companion dogs that chase and bite the nearest enemy.
class DogWeapon : public Weapon {
public:
    DogWeapon();
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;

protected:
    void OnLevelUp(int newLevel) override;

private:
    DogPack pack_;
    std::vector<Enemy*> targets_;
    int dogCount_ = 1;
    float damage_ = 14.0f;
    float biteCooldown_ = 0.75f;
    float speed_ = 320.0f;
    float biteRadius_ = 22.0f;  // splash radius around the bitten enemy
    float healPerKill_ = 1.0f;
};

// Flame aura that damages and ignites enemies around the player.
class LighterWeapon : public Weapon {
public:
    LighterWeapon() : Weapon(WeaponId::Lighter) {}
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;

protected:
    void OnLevelUp(int newLevel) override;

private:
    float damage_ = 4.0f;  // per tick
    float tickInterval_ = 0.5f;
    float radius_ = 75.0f;
    float burnDps_ = 3.0f;
    float burnDuration_ = 2.0f;
    float timer_ = 0.0f;
    float time_ = 0.0f;  // animation
};

// Melee swipe in front of the player with heavy knockback.
class RulerWeapon : public Weapon {
public:
    RulerWeapon() : Weapon(WeaponId::Ruler) {}
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;

protected:
    void OnLevelUp(int newLevel) override;

private:
    void Swipe(Game& game, Vector2 dir);

    float damage_ = 20.0f;
    float cooldown_ = 1.6f;
    float range_ = 115.0f;
    float arc_ = 2.1f;  // radians (~120 degrees)
    float knockback_ = 520.0f;
    bool backSwipe_ = false;
    float timer_ = 0.5f;

    static constexpr float kSwingTime = 0.18f;
    float swingAnim_ = 0.0f;
    Vector2 swingDir_{1.0f, 0.0f};
};

// Blades orbiting the player.
class ScissorsWeapon : public Weapon {
public:
    ScissorsWeapon() : Weapon(WeaponId::Scissors) {}
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;

protected:
    void OnLevelUp(int newLevel) override;

private:
    Vector2 BladePos(const Game& game, int i) const;

    float damage_ = 8.0f;
    int count_ = 2;
    float orbitRadius_ = 85.0f;
    float bladeRadius_ = 13.0f;
    float angularSpeed_ = 3.2f;  // rad/s
    float hitCooldown_ = 0.45f;
    float angle_ = 0.0f;
    float clock_ = 0.0f;
    HitCooldowns hits_;
};

// Drops sticky puddles that slow and lightly damage enemies standing in them.
class GlueStickWeapon : public Weapon {
public:
    GlueStickWeapon() : Weapon(WeaponId::GlueStick) {}
    void Update(Game& game, float dt) override;
    void DrawUnder(const Game& game) const override;

protected:
    void OnLevelUp(int newLevel) override;

private:
    struct Puddle {
        Vector2 pos;
        float life;
        float maxLife;
        float radius;
    };
    std::vector<Puddle> puddles_;
    float damage_ = 3.0f;  // per tick
    float cooldown_ = 2.4f;
    float radius_ = 50.0f;
    float life_ = 4.0f;
    float slow_ = 0.4f;    // fraction of speed lost
    int count_ = 1;
    float timer_ = 0.6f;
    float tick_ = 0.0f;
    static constexpr float kTickInterval = 0.4f;
};

// Periodically marks nearby enemies; marked enemies take extra damage from everything.
class HighlighterWeapon : public Weapon {
public:
    HighlighterWeapon() : Weapon(WeaponId::Highlighter) {}
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;

protected:
    void OnLevelUp(int newLevel) override;

private:
    float damage_ = 5.0f;
    float cooldown_ = 2.5f;
    float range_ = 280.0f;
    float markDuration_ = 3.0f;
    float markBonus_ = 0.25f;
    int count_ = 3;
    float timer_ = 0.8f;

    // Strokes from the player to each newly marked enemy (visual only).
    struct Stroke {
        Vector2 to;
        float life;
    };
    std::vector<Stroke> strokes_;
    static constexpr float kStrokeTime = 0.2f;
};

std::unique_ptr<Weapon> CreateWeapon(WeaponId id);
