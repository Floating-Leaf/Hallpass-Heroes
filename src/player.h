#pragma once

#include "raylib.h"

struct Player {
    Vector2 pos{0.0f, 0.0f};
    Vector2 facing{1.0f, 0.0f};   // last non-zero movement direction
    Vector2 moveDir{0.0f, 0.0f};  // current input direction (may be zero)
    Vector2 knockVel{0.0f, 0.0f};

    float maxHp = 100.0f;
    float hp = 100.0f;
    float baseSpeed = 210.0f;
    float basePickupRadius = 50.0f;
    float radius = 16.0f;

    // Set by the game each frame from passives.
    float speedMultiplier = 1.0f;
    float pickupRadius = 50.0f;
    bool canDash = false;         // Hall Pass owned
    float dashCooldownMax = 3.0f;

    // Progression.
    int level = 1;
    int xp = 0;
    int xpToNext = 5;

    // Timers.
    float hurtTimer = 0.0f;    // > 0 while recently damaged (drives the red flash)
    float invulnTimer = 0.0f;  // > 0 while immune to damage
    float dashTimer = 0.0f;    // > 0 while dashing
    float dashCooldown = 0.0f; // > 0 until the next dash is ready
    Vector2 dashDir{1.0f, 0.0f};

    static constexpr float kDashDuration = 0.18f;
    static constexpr float kDashSpeed = 950.0f;
    static constexpr float kDashInvuln = 0.35f;

    void Reset();
    void Update(float dt);
    void TakeDamage(float amount);
    void Heal(float amount);
    void ApplyKnockback(Vector2 impulse);
    // Adds XP; returns how many levels were gained.
    int AddXp(int amount);

    float Speed() const { return baseSpeed * speedMultiplier; }
    bool IsDead() const { return hp <= 0.0f; }
    bool IsMoving() const { return moveDir.x != 0.0f || moveDir.y != 0.0f; }
    bool IsDashing() const { return dashTimer > 0.0f; }
    bool IsInvulnerable() const { return invulnTimer > 0.0f; }
};

// XP needed to go from `level` to `level + 1`.
int XpForLevel(int level);
