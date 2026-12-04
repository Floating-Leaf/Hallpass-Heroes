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
    xpStars.clear();
    weapons.clear();
    weapons.push_back(CreateWeapon(WeaponId::Pencil));
    passiveLevels.fill(0);
    spawner.Reset();
    pendingLevelUps = 0;
    choices.clear();
    selectedChoice = 0;
    runTime = 0.0f;
    kills = 0;
    ApplyPassiveStats();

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

        case GameState::LevelUp:
            UpdateLevelUp(dt);
            break;

        case GameState::GameOver:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) Reset();
            break;
    }
}

void Game::UpdatePlaying(float dt) {
    runTime += dt;

    ApplyPassiveStats();
    player.Update(dt);
    spawner.Update(*this, dt);
    UpdateEnemies(*this, dt);
    for (auto& weapon : weapons) weapon->Update(*this, dt);
    UpdateProjectiles(*this, dt);
    RemoveDead();

    int xp = UpdateXpStars(*this, dt);
    if (xp > 0) pendingLevelUps += player.AddXp(xp);

    camera.target = player.pos;

    if (player.IsDead()) {
        state = GameState::GameOver;
        return;
    }
    if (pendingLevelUps > 0) OpenLevelUp();
}

// ---------------------------------------------------------------------------
// Passives
// ---------------------------------------------------------------------------

void Game::ApplyPassiveStats() {
    int backpack = PassiveLevel(PassiveId::Backpack);
    player.pickupRadius = player.basePickupRadius * (1.0f + 0.3f * backpack);

    int detention = PassiveLevel(PassiveId::Detention);
    player.speedMultiplier = detention > 0 ? 0.85f : 1.0f;

    int hallPass = PassiveLevel(PassiveId::HallPass);
    player.canDash = hallPass > 0;
    player.dashCooldownMax = 3.0f - 0.4f * (hallPass - 1);  // 3.0s at Lv1 down to 1.4s at Lv5
}

float Game::DamageMultiplier() const {
    int detention = PassiveLevel(PassiveId::Detention);
    return detention > 0 ? 1.3f + 0.1f * (detention - 1) : 1.0f;
}

float Game::AttackSpeedMultiplier() const { return 1.0f + 0.1f * PassiveLevel(PassiveId::Sharpener); }

float Game::SpawnRateMultiplier() const {
    int detention = PassiveLevel(PassiveId::Detention);
    return detention > 0 ? 1.5f + 0.1f * (detention - 1) : 1.0f;
}

int Game::WeaponSlots() const { return kBaseWeaponSlots + (PassiveLevel(PassiveId::Backpack) > 0 ? 1 : 0); }

int Game::OwnedPassiveCount() const {
    int n = 0;
    for (int lvl : passiveLevels) n += lvl > 0 ? 1 : 0;
    return n;
}

Weapon* Game::FindWeapon(WeaponId id) const {
    for (const auto& w : weapons) {
        if (w->Id() == id) return w.get();
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Level-up picker
// ---------------------------------------------------------------------------

void Game::OpenLevelUp() {
    GenerateChoices();
    selectedChoice = 0;
    levelUpInputDelay = 0.35f;
    state = GameState::LevelUp;
}

void Game::GenerateChoices() {
    std::vector<LevelUpChoice> pool;

    const bool weaponSlotFree = static_cast<int>(weapons.size()) < WeaponSlots();
    for (int i = 0; i < kWeaponCount; ++i) {
        Weapon* w = FindWeapon(static_cast<WeaponId>(i));
        if (w) {
            if (!w->IsMaxLevel()) pool.push_back({LevelUpChoice::Kind::Weapon, i, w->Level() + 1});
        } else if (weaponSlotFree) {
            pool.push_back({LevelUpChoice::Kind::Weapon, i, 1});
        }
    }

    const bool passiveSlotFree = OwnedPassiveCount() < kPassiveSlots;
    for (int i = 0; i < kPassiveCount; ++i) {
        int lvl = passiveLevels[i];
        if (lvl > 0) {
            if (lvl < kItemMaxLevel) pool.push_back({LevelUpChoice::Kind::Passive, i, lvl + 1});
        } else if (passiveSlotFree) {
            pool.push_back({LevelUpChoice::Kind::Passive, i, 1});
        }
    }

    // Fisher-Yates shuffle, then take the first three.
    for (int i = static_cast<int>(pool.size()) - 1; i > 0; --i) {
        std::swap(pool[i], pool[util::RandInt(0, i)]);
    }
    if (pool.size() > 3) pool.resize(3);
    if (pool.empty()) pool.push_back({LevelUpChoice::Kind::Snack, 0, 1});
    choices = pool;
}

void Game::ApplyChoice(const LevelUpChoice& choice) {
    switch (choice.kind) {
        case LevelUpChoice::Kind::Weapon: {
            WeaponId id = static_cast<WeaponId>(choice.id);
            if (Weapon* w = FindWeapon(id)) w->LevelUp();
            else weapons.push_back(CreateWeapon(id));
            break;
        }
        case LevelUpChoice::Kind::Passive: {
            int& lvl = passiveLevels[choice.id];
            if (lvl < kItemMaxLevel) ++lvl;
            break;
        }
        case LevelUpChoice::Kind::Snack:
            player.Heal(player.maxHp * 0.3f);
            break;
    }
    ApplyPassiveStats();
}

void Game::UpdateLevelUp(float dt) {
    const int count = static_cast<int>(choices.size());
    if (levelUpInputDelay > 0.0f) {
        levelUpInputDelay -= dt;
        return;
    }

    int picked = -1;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        selectedChoice = (selectedChoice + count - 1) % count;
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        selectedChoice = (selectedChoice + 1) % count;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) picked = selectedChoice;
    for (int i = 0; i < count && i < 3; ++i) {
        if (IsKeyPressed(KEY_ONE + i) || IsKeyPressed(KEY_KP_1 + i)) picked = i;
    }

    Vector2 mouse = GetMousePosition();
    for (int i = 0; i < count; ++i) {
        if (!CheckCollisionPointRec(mouse, ui::LevelUpCardRect(i, count))) continue;
        if (Vector2LengthSqr(GetMouseDelta()) > 0.0f) selectedChoice = i;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) picked = i;
    }

    if (picked < 0) return;
    ApplyChoice(choices[picked]);
    --pendingLevelUps;
    if (pendingLevelUps > 0) OpenLevelUp();
    else state = GameState::Playing;
}

// ---------------------------------------------------------------------------
// Enemies
// ---------------------------------------------------------------------------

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

bool Game::DamageEnemy(Enemy& enemy, float damage, Vector2 knockDir, float knockForce) {
    if (!enemy.alive) return false;
    enemy.hp -= damage;
    enemy.hitFlash = 0.1f;
    float force = knockForce * (1.0f - enemy.knockbackResist);
    enemy.knockVel = Vector2Add(enemy.knockVel, Vector2Scale(knockDir, force));
    if (enemy.hp <= 0.0f) {
        OnEnemyKilled(enemy);
        return true;
    }
    return false;
}

void Game::OnEnemyKilled(Enemy& enemy) {
    enemy.alive = false;
    ++kills;
    DropXpStar(xpStars, enemy.pos, enemy.xpValue);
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
    for (const XpStar& s : xpStars) render::DrawXpStar(s.pos, s.value, runTime);
    for (const Enemy& e : enemies) render::DrawEnemy(e);
    for (const auto& weapon : weapons) weapon->Draw(*this);
    for (const Projectile& p : projectiles) render::DrawProjectile(p);
    render::DrawPlayer(player);
    EndMode2D();

    ui::DrawHud(*this);
    if (state == GameState::LevelUp) ui::DrawLevelUp(*this);
    if (state == GameState::Paused) ui::DrawPauseOverlay();
    if (state == GameState::GameOver) ui::DrawGameOver(*this);

    EndDrawing();
}
