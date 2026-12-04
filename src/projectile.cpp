#include "projectile.h"

#include <algorithm>

#include "game.h"
#include "util.h"

void UpdateProjectiles(Game& game, float dt) {
    for (Projectile& p : game.projectiles) {
        if (!p.alive) continue;

        if (p.turnRate != 0.0f) p.vel = Vector2Rotate(p.vel, p.turnRate * dt);
        p.pos = Vector2Add(p.pos, Vector2Scale(p.vel, dt));
        p.life -= dt;
        if (p.life <= 0.0f) {
            p.alive = false;
            continue;
        }

        for (Enemy& e : game.enemies) {
            if (!e.alive) continue;
            float hitDist = p.radius + e.Radius();
            if (Vector2LengthSqr(Vector2Subtract(e.pos, p.pos)) > hitDist * hitDist) continue;
            if (std::find(p.hitIds.begin(), p.hitIds.end(), e.id) != p.hitIds.end()) continue;

            p.hitIds.push_back(e.id);
            game.DamageEnemy(e, p.damage, util::SafeNormalize(p.vel), p.knockback);

            if (p.pierce == 0) {
                p.alive = false;
                break;
            }
            if (p.pierce > 0) --p.pierce;
        }
    }
}

void UpdateEnemyBullets(Game& game, float dt) {
    Player& player = game.player;
    for (EnemyBullet& b : game.enemyBullets) {
        if (!b.alive) continue;
        b.pos = Vector2Add(b.pos, Vector2Scale(b.vel, dt));
        b.spin += dt * 6.0f;
        b.life -= dt;
        if (b.life <= 0.0f) {
            b.alive = false;
            continue;
        }
        float hitDist = b.radius + player.radius * 0.8f;  // slightly forgiving hitbox
        if (Vector2LengthSqr(Vector2Subtract(player.pos, b.pos)) > hitDist * hitDist) continue;
        if (player.IsInvulnerable()) continue;
        player.TakeDamage(b.damage);
        b.alive = false;
    }
    game.enemyBullets.erase(std::remove_if(game.enemyBullets.begin(), game.enemyBullets.end(),
                                           [](const EnemyBullet& b) { return !b.alive; }),
                            game.enemyBullets.end());
}
