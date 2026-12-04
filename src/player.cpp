#include "player.h"

#include "config.h"
#include "util.h"

void Player::Reset() { *this = Player{}; }

void Player::Update(float dt) {
    Vector2 input{0.0f, 0.0f};
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) input.y -= 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) input.y += 1.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) input.x -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) input.x += 1.0f;

    moveDir = util::SafeNormalize(input, {0.0f, 0.0f});
    if (IsMoving()) facing = moveDir;

    Vector2 velocity = Vector2Add(Vector2Scale(moveDir, speed), knockVel);
    pos = Vector2Add(pos, Vector2Scale(velocity, dt));
    knockVel = util::Damp(knockVel, 10.0f, dt);

    const float limit = cfg::kMapHalfExtent - radius;
    pos.x = Clamp(pos.x, -limit, limit);
    pos.y = Clamp(pos.y, -limit, limit);

    if (hurtTimer > 0.0f) hurtTimer -= dt;
}

void Player::TakeDamage(float amount) {
    if (amount <= 0.0f) return;
    hp -= amount;
    if (hp < 0.0f) hp = 0.0f;
    hurtTimer = 0.12f;
}

void Player::ApplyKnockback(Vector2 impulse) { knockVel = Vector2Add(knockVel, impulse); }
