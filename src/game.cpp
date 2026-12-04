#include "game.h"

#include <algorithm>

#include "config.h"
#include "render.h"
#include "ui.h"
#include "util.h"

Game::Game() { Reset(); }

void Game::Reset() {
    state = GameState::Playing;
    player.Reset();
    enemies.clear();
    projectiles.clear();
    weapons.clear();
    weapons.push_back(CreateWeapon(WeaponId::Pencil));
    spawner.Reset();
    runTime = 0.0f;
    kills = 0;

    camera = Camera2D{};
    camera.offset = {cfg::kScreenWidth * 0.5f, cfg::kScreenHeight * 0.5f};
    camera.target = player.pos;
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;
}

void Game::Update(float dt) {
    switch (state) {
        case GameState::Playing:
            if (IsKeyPressed(KEY_ESCAPE)) {
                state = GameState::Paused;
                return;
            }
            UpdatePlaying(dt);
            break;

        case GameState::Paused:
            if (IsKeyPressed(KEY_ESCAPE)) state = GameState::Playing;
            break;

        case GameState::GameOver:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) Reset();
            break;
    }
}

void Game::UpdatePlaying(float dt) {
    runTime += dt;

    player.Update(dt);
    spawner.Update(*this, dt);
    UpdateEnemies(*this, dt);
    for (auto& weapon : weapons) weapon->Update(*this, dt);
    UpdateProjectiles(*this, dt);
    RemoveDead();

    camera.target = player.pos;

    if (player.IsDead()) state = GameState::GameOver;
}

std::vector<Enemy*> Game::FindNearestEnemies(Vector2 from, float maxRange, int maxCount) {
    std::vector<std::pair<float, Enemy*>> candidates;
    const float maxRangeSq = maxRange * maxRange;
    for (Enemy& e : enemies) {
        if (!e.alive) continue;
        float d = Vector2LengthSqr(Vector2Subtract(e.pos, from));
        if (d <= maxRangeSq) candidates.emplace_back(d, &e);
    }

    size_t n = std::min(candidates.size(), static_cast<size_t>(std::max(maxCount, 0)));
    std::partial_sort(candidates.begin(), candidates.begin() + n, candidates.end(),
                      [](const auto& a, const auto& b) { return a.first < b.first; });

    std::vector<Enemy*> result;
    result.reserve(n);
    for (size_t i = 0; i < n; ++i) result.push_back(candidates[i].second);
    return result;
}

void Game::DamageEnemy(Enemy& enemy, float damage, Vector2 knockDir, float knockForce) {
    if (!enemy.alive) return;
    enemy.hp -= damage;
    enemy.hitFlash = 0.1f;
    float force = knockForce * (1.0f - enemy.knockbackResist);
    enemy.knockVel = Vector2Add(enemy.knockVel, Vector2Scale(knockDir, force));
    if (enemy.hp <= 0.0f) OnEnemyKilled(enemy);
}

void Game::OnEnemyKilled(Enemy& enemy) {
    enemy.alive = false;
    ++kills;
    // Stage 2: drop gold stars (XP) here.
}

void Game::RemoveDead() {
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const Enemy& e) { return !e.alive; }),
                  enemies.end());
    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) { return !p.alive; }),
        projectiles.end());
}

void Game::Draw() const {
    BeginDrawing();
    ClearBackground(render::kOutOfBoundsColor);

    BeginMode2D(camera);
    render::DrawFloor(camera);
    for (const Enemy& e : enemies) render::DrawEnemy(e);
    for (const auto& weapon : weapons) weapon->Draw(*this);
    for (const Projectile& p : projectiles) render::DrawProjectile(p);
    render::DrawPlayer(player);
    EndMode2D();

    ui::DrawHud(*this);
    if (state == GameState::Paused) ui::DrawPauseOverlay();
    if (state == GameState::GameOver) ui::DrawGameOver(*this);

    EndDrawing();
}
