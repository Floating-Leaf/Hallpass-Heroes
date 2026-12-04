#pragma once

#include "raylib.h"

struct Player {
    Vector2 pos{0.0f, 0.0f};
    Vector2 facing{1.0f, 0.0f};   // last non-zero movement direction
    Vector2 moveDir{0.0f, 0.0f};  // current input direction (may be zero)
    Vector2 knockVel{0.0f, 0.0f};

    float maxHp = 100.0f;
    float hp = 100.0f;
    float speed = 210.0f;
    float pickupRadius = 50.0f;
    float radius = 16.0f;

    float hurtTimer = 0.0f;  // > 0 while recently damaged (drives the red flash)

    void Reset();
    void Update(float dt);
    void TakeDamage(float amount);
    void ApplyKnockback(Vector2 impulse);
    bool IsDead() const { return hp <= 0.0f; }
    bool IsMoving() const { return moveDir.x != 0.0f || moveDir.y != 0.0f; }
};
