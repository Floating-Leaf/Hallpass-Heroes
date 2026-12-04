#pragma once

#include <memory>
#include <vector>

#include "util.h"
#include "weapon.h"

// Combos (evolutions) and ultimates (final evolutions). Each is a single-level
// weapon that replaces its ingredients in one slot. Ultimates reuse the combo
// classes they are built from, so they keep everything the combo did.

// Burning ground left behind by fire dogs. Ignites enemies standing in it.
class FireTrail {
public:
    void Drop(Vector2 pos, float radius, float life);
    void Update(Game& game, float dt, float damage, float burnDps);
    void Draw() const;

private:
    struct Patch {
        Vector2 pos;
        float radius;
        float life;
        float maxLife;
    };
    std::vector<Patch> patches_;
    float tick_ = 0.0f;
};

// Chain-reaction fireballs: each kill can spawn another blast, up to a depth.
class ChainBlasts {
public:
    void Queue(Vector2 pos, int depth) { queue_.push_back({pos, depth}); }
    // Detonates everything queued, including chains triggered this frame.
    // Returns how many enemies were killed.
    int Detonate(Game& game, float radius, float damage, int maxDepth);

private:
    struct Pending {
        Vector2 pos;
        int depth;
    };
    std::vector<Pending> queue_;
};

// Dog (max) + Lighter: fire-breathing hounds that leave burning trails.
class HellhoundWeapon : public Weapon {
public:
    HellhoundWeapon() : Weapon(WeaponId::Hellhound) {}
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;
    void DrawUnder(const Game& game) const override;

private:
    DogPack pack_;
    std::vector<Enemy*> targets_;
    FireTrail trail_;
    float flameTimer_ = 0.0f;
    float time_ = 0.0f;

    static constexpr int kHounds = 2;
    static constexpr float kSpeed = 430.0f;
    static constexpr float kFlameRange = 150.0f;
    static constexpr float kFlameHalfAngle = 0.5f;  // radians
    static constexpr float kFlameTick = 0.15f;
    static constexpr float kFlameDamage = 10.0f;
    static constexpr float kBurnDps = 14.0f;
    static constexpr float kHealPerKill = 1.5f;
};

// Paper Plane (max) + Stapler: jets circle the screen strafing with staples.
class FighterJetWeapon : public Weapon {
public:
    FighterJetWeapon() : Weapon(WeaponId::FighterJet) {}
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;

private:
    Vector2 JetPos(const Game& game, int i) const;
    Vector2 JetDir(int i) const;

    float angle_ = 0.0f;
    float clock_ = 0.0f;
    float fireTimer_[4] = {0.0f, 0.03f, 0.06f, 0.09f};
    HitCooldowns hits_;

    static constexpr int kJets = 4;
    static constexpr float kOrbitRadius = 290.0f;
    static constexpr float kOrbitSpeed = 1.3f;  // rad/s
    static constexpr float kFireInterval = 0.12f;
    static constexpr float kStapleDamage = 10.0f;
    static constexpr float kRamDamage = 18.0f;
};

// Pencil (max) + Sharpener: constant stream of lead.
class MechPencilWeapon : public Weapon {
public:
    MechPencilWeapon() : Weapon(WeaponId::MechPencil) {}
    void Update(Game& game, float dt) override;

private:
    float timer_ = 0.0f;
    int nextTarget_ = 0;

    static constexpr float kInterval = 0.07f;
    static constexpr float kDamage = 15.0f;
    static constexpr float kSpeed = 850.0f;
    static constexpr float kRange = 600.0f;
};

// Scissors (max) + Hall Pass: max-level orbiting blades, and every dash flings
// a spiral of blades and leaves a slicing trail.
class RunningScissorsWeapon : public Weapon {
public:
    RunningScissorsWeapon();
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;
    void DrawUnder(const Game& game) const override;

private:
    struct TrailPoint {
        Vector2 pos;
        float life;
    };
    std::unique_ptr<Weapon> orbit_;  // a maxed Scissors
    std::vector<TrailPoint> trail_;
    HitCooldowns trailHits_;
    float clock_ = 0.0f;
    bool wasDashing_ = false;

    static constexpr int kSpiralBlades = 16;
    static constexpr float kBladeDamage = 22.0f;
    static constexpr float kTrailDamage = 16.0f;
    static constexpr float kTrailLife = 1.4f;
    static constexpr float kTrailWidth = 22.0f;
};

// Ruler (max) + Detention: giant screen-wide sweeps (front, then back).
// Detention's extra spawns drop bonus XP (handled in Game).
class YardstickWeapon : public Weapon {
public:
    YardstickWeapon() : Weapon(WeaponId::Yardstick) {}
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;

private:
    float timer_ = 0.6f;
    float swingAnim_ = 0.0f;
    Vector2 swingDir_{1.0f, 0.0f};
    bool flip_ = false;

    static constexpr float kCooldown = 2.0f;
    static constexpr float kRange = 620.0f;
    static constexpr float kArc = 3.3f;  // radians (~190 degrees)
    static constexpr float kDamage = 42.0f;
    static constexpr float kKnockback = 750.0f;
    static constexpr float kSwingTime = 0.3f;
};

// Hellhound + Backpack (max): a 3-dog fire team in military helmets with
// flamethrowers. The squad advances together in a wedge toward the nearest
// homework, torching everything in front. Kills explode in chaining fireballs.
class DevilDogWeapon : public Weapon {
public:
    DevilDogWeapon() : Weapon(WeaponId::DevilDog) {}
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;
    void DrawUnder(const Game& game) const override;

private:
    struct Dog {
        Vector2 pos{0.0f, 0.0f};
        Vector2 aim{1.0f, 0.0f};  // where the flamethrower points
        float flameAnim = 0.0f;   // > 0 while firing
        float trailTimer = 0.0f;
    };
    // Where dog `i` should stand, relative to the squad's anchor and heading.
    Vector2 FormationSlot(int i) const;
    void MoveSquad(Game& game, float dt);

    Dog dogs_[3];
    Vector2 anchor_{0.0f, 0.0f};  // squad center
    float heading_ = 0.0f;        // radians
    bool placed_ = false;
    FireTrail trail_;
    ChainBlasts blasts_;
    float flameTimer_ = 0.0f;
    float clock_ = 0.0f;

    static constexpr int kDogs = 3;
    static constexpr float kAdvanceSpeed = 300.0f;
    static constexpr float kRegroupSpeed = 520.0f;
    static constexpr float kDogSpeed = 620.0f;
    static constexpr float kTurnRate = 3.5f;   // rad/s
    static constexpr float kLeash = 560.0f;    // max distance from the player before regrouping
    static constexpr float kSpacing = 48.0f;   // wedge spacing
    static constexpr float kFlameRange = 190.0f;
    static constexpr float kFlameHalfAngle = 0.45f;
    static constexpr float kFlameTick = 0.15f;
    static constexpr float kFlameDamage = 16.0f;
    static constexpr float kBurnDps = 20.0f;
    static constexpr float kBlastRadius = 80.0f;
    static constexpr float kBlastDamage = 38.0f;
    static constexpr int kMaxChain = 3;
};

// Fighter Jet + Mechanical Pencil Minigun: the minigun keeps firing, and every
// few seconds a pair of helicopters flies over on a strafing and bombing run,
// raking enemies with lead and dropping rows of exploding pencils.
class AirCavWeapon : public Weapon {
public:
    AirCavWeapon();
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;

private:
    struct Helicopter {
        Vector2 start;
        Vector2 dir;
        float traveled;
        float nextDrop;
        float fireTimer;
        Vector2 Pos() const { return Vector2Add(start, Vector2Scale(dir, traveled)); }
    };
    struct Bomb {
        Vector2 pos;
        float fuse;
    };
    void StartRun(Game& game);

    std::unique_ptr<Weapon> minigun_;
    std::vector<Helicopter> helis_;
    std::vector<Bomb> bombs_;
    float runTimer_ = 1.0f;
    float clock_ = 0.0f;

    static constexpr float kRunInterval = 3.0f;
    static constexpr float kRunLength = 1600.0f;
    static constexpr float kHeliSpeed = 560.0f;
    static constexpr float kDropSpacing = 60.0f;
    static constexpr float kFuse = 0.4f;
    static constexpr float kBombRadius = 70.0f;
    static constexpr float kBombDamage = 55.0f;
    static constexpr float kStrafeInterval = 0.08f;
    static constexpr float kStrafeRange = 360.0f;
    static constexpr float kStrafeDamage = 14.0f;
};

// Running with Scissors + Principal's Yardstick: both keep working, and every
// dash is a screen-clearing charge that deletes elites outright.
class ExpelledWeapon : public Weapon {
public:
    ExpelledWeapon();
    void Update(Game& game, float dt) override;
    void Draw(const Game& game) const override;
    void DrawUnder(const Game& game) const override;

private:
    std::unique_ptr<Weapon> scissors_;
    std::unique_ptr<Weapon> yardstick_;
    bool wasDashing_ = false;

    static constexpr float kClearRadius = 780.0f;
    static constexpr float kClearDamage = 140.0f;
    static constexpr float kBossDamage = 400.0f;
    static constexpr float kKnockback = 900.0f;
};
