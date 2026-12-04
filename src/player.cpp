#include "player.h"

#include "config.h"
#include "util.h"

void Player::Reset() { *this = Player{}; xpToNext = XpForLevel(level); }

int XpForLevel(int level) {
    // 5, 9, 13, ... then steeper after level 20 so late levels stay meaningful.
    int xp = 5 + (level - 1) * 4;
    if (level > 20) xp += (level - 20) * 6;
    return xp;
}

void Player::Update(float dt) {
    Vector2 input{0.0f, 0.0f};
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) input.y -= 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) input.y += 1.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) input.x -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) input.x += 1.0f;

    moveDir = util::SafeNormalize(input, {0.0f, 0.0f});
    if (IsMoving()) facing = moveDir;

    if (dashCooldown > 0.0f) dashCooldown -= dt;
    if (canDash && dashCooldown <= 0.0f && !IsDashing() && IsKeyPressed(KEY_SPACE)) {
        dashDir = facing;
        dashTimer = kDashDuration;
        dashCooldown = dashCooldownMax;
        if (invulnTimer < kDashInvuln) invulnTimer = kDashInvuln;
    }

    Vector2 velocity;
    if (IsDashing()) {
        velocity = Vector2Scale(dashDir, kDashSpeed);
        dashTimer -= dt;
    } else {
        velocity = Vector2Add(Vector2Scale(moveDir, Speed()), knockVel);
    }
    pos = Vector2Add(pos, Vector2Scale(velocity, dt));
    knockVel = util::Damp(knockVel, 10.0f, dt);

    const float limit = cfg::kMapHalfExtent - radius;
    pos.x = Clamp(pos.x, -limit, limit);
    pos.y = Clamp(pos.y, -limit, limit);

    if (hurtTimer > 0.0f) hurtTimer -= dt;
    if (invulnTimer > 0.0f) invulnTimer -= dt;
}

void Player::TakeDamage(float amount) {
    if (amount <= 0.0f || IsInvulnerable()) return;
    hp -= amount;
    if (hp < 0.0f) hp = 0.0f;
    hurtTimer = 0.12f;
}

void Player::Heal(float amount) {
    if (IsDead()) return;
    hp += amount;
    if (hp > maxHp) hp = maxHp;
}

void Player::ApplyKnockback(Vector2 impulse) {
    if (IsInvulnerable()) return;
    knockVel = Vector2Add(knockVel, impulse);
}

int Player::AddXp(int amount) {
    xp += amount;
    int gained = 0;
    while (xp >= xpToNext) {
        xp -= xpToNext;
        ++level;
        ++gained;
        xpToNext = XpForLevel(level);
    }
    return gained;
}
