#pragma once

#include <memory>

class Game;

// Only Pencil exists in stage 1; the rest arrive in stage 2.
enum class WeaponId {
    Pencil,
};

// Base class for all auto-firing weapons.
// Each level adds damage plus one of: count, size, speed or cooldown.
class Weapon {
public:
    static constexpr int kMaxLevel = 5;

    explicit Weapon(WeaponId id) : id_(id) {}
    virtual ~Weapon() = default;

    virtual const char* Name() const = 0;
    virtual void Update(Game& game, float dt) = 0;
    // World-space drawing for weapons with persistent visuals (auras, orbits...).
    virtual void Draw(const Game& /*game*/) const {}

    WeaponId Id() const { return id_; }
    int Level() const { return level_; }
    bool IsMaxLevel() const { return level_ >= kMaxLevel; }
    void LevelUp();

protected:
    virtual void OnLevelUp(int newLevel) = 0;

    WeaponId id_;
    int level_ = 1;
};

// Throws pencils like darts at the nearest enemies.
class PencilWeapon : public Weapon {
public:
    PencilWeapon() : Weapon(WeaponId::Pencil) {}

    const char* Name() const override { return "Pencil"; }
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

std::unique_ptr<Weapon> CreateWeapon(WeaponId id);
