#include "game.h"

#include <algorithm>
#include <cstddef>

#include "audio.h"
#include "config.h"
#include "menu.h"
#include "render.h"
#include "ui.h"
#include "util.h"

Game::Game() {
    achievements.Load();
    Reset();
    SetState(GameState::MainMenu);
}

void Game::Reset() {
    state = GameState::Playing;
    player.Reset();
    enemies.clear();
    projectiles.clear();
    enemyBullets.clear();
    xpStars.clear();
    chests.clear();
    rerollPickups.clear();
    skipsLeft = kSkipsPerRun;
    skipsUsed = 0;
    rerolls = 0;
    pendingEnemies_.clear();
    bossDefeated = false;
    weapons.clear();
    weapons.push_back(CreateWeapon(WeaponId::Pencil));
    passiveLevels.fill(0);
    passiveAbsorbed.fill(false);
    weaponRetired.fill(false);
    extraCredit = 0;
    effects.clear();
    banner = Banner{};
    spawner.Reset();
    pendingLevelUps = 0;
    choices.clear();
    selectedChoice = 0;
    runTime = 0.0f;
    kills = 0;
    damageNumbers.clear();
    shakeTrauma = 0.0f;
    shakeOffset = {0.0f, 0.0f};
    hurtFlash = 0.0f;
    hurtSoundDamage_ = 0.0f;
    ApplyPassiveStats();

    camera = Camera2D{};
    camera.offset = {cfg::kScreenWidth * 0.5f, cfg::kScreenHeight * 0.5f};
    camera.target = player.pos;
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;
}

void Game::Update(float dt) {
    if (IsKeyPressed(KEY_M)) audio::ToggleMute();

    // Achievement toasts run on real time so they also show over menus.
    if (!toastQueue.empty()) {
        toastTimer += dt;
        if (toastTimer >= kToastDuration) {
            toastQueue.erase(toastQueue.begin());
            toastTimer = 0.0f;
        }
    }
    if (menuInputDelay_ > 0.0f) menuInputDelay_ -= dt;

    switch (state) {
        case GameState::MainMenu:
            menuTime += dt;
            UpdateMainMenu();
            break;

        case GameState::Achievements:
            menuTime += dt;
            UpdateAchievementsPage();
            break;

        case GameState::Playing:
            if (IsKeyPressed(KEY_ESCAPE)) {
                SetState(GameState::Paused);
                return;
            }
            UpdatePlaying(dt);
            break;

        case GameState::Paused:
            UpdatePaused();
            break;

        case GameState::LevelUp:
            UpdateLevelUp(dt);
            break;

        case GameState::GameOver:
        case GameState::Victory:
            UpdateRunOver();
            break;
    }
}

// ---------------------------------------------------------------------------
// Menus
// ---------------------------------------------------------------------------

void Game::SetState(GameState next) {
    state = next;
    menuSelection = 0;
    menuInputDelay_ = 0.3f;  // a key held from gameplay should not click a button
}

void Game::UpdateMainMenu() {
    if (menuInputDelay_ > 0.0f) return;
    switch (menu::Navigate(menuSelection, menu::kMainMenuButtons, menu::MainMenuButton)) {
        case 0:
            Reset();
            SetState(GameState::Playing);
            break;
        case 1: SetState(GameState::Achievements); break;
        case 2: quitRequested = true; break;
        default: break;
    }
}

void Game::UpdateAchievementsPage() {
    if (menuInputDelay_ > 0.0f) return;
    bool back = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE);
    if (menu::Navigate(menuSelection, 1, [](int) { return menu::AchievementsBackButton(); }) == 0) back = true;
    if (back) {
        audio::Play(audio::Sfx::MenuSelect);
        SetState(GameState::MainMenu);
        menuSelection = 1;
    }
}

void Game::UpdatePaused() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        state = GameState::Playing;
        return;
    }
    if (menuInputDelay_ > 0.0f) return;
    switch (menu::Navigate(menuSelection, menu::kPauseButtons, menu::PauseButton)) {
        case 0: state = GameState::Playing; break;
        case 1:
            Reset();
            SetState(GameState::Playing);
            break;
        case 2: SetState(GameState::MainMenu); break;
        default: break;
    }
}

void Game::UpdateRunOver() {
    if (menuInputDelay_ > 0.0f) return;
    int action = menu::Navigate(menuSelection, menu::kEndButtons, menu::EndButton);
    if (IsKeyPressed(KEY_ESCAPE)) action = 1;
    if (action == 0) {
        Reset();
        SetState(GameState::Playing);
    } else if (action == 1) {
        SetState(GameState::MainMenu);
    }
}

void Game::EndRun(bool won) {
    UnlockAchievement(AchievementId::FirstDay);
    if (!won) return;
    UnlockAchievement(AchievementId::HonorRoll);
    if (PassiveLevel(PassiveId::Detention) > 0) UnlockAchievement(AchievementId::DetentionSurvivor);
    if (skipsUsed == 0) UnlockAchievement(AchievementId::PerfectAttendance);
}

void Game::UnlockAchievement(AchievementId id) {
    if (!achievements.Unlock(id)) return;
    toastQueue.push_back(id);
    audio::Play(audio::Sfx::Achievement);
}

// ---------------------------------------------------------------------------
// Feedback: screen shake, damage numbers
// ---------------------------------------------------------------------------

void Game::AddShake(float amount) { shakeTrauma = fminf(1.0f, shakeTrauma + amount); }

void Game::UpdateFeedback(float dt) {
    constexpr float kMaxShake = 16.0f;  // px at full trauma
    shakeTrauma = fmaxf(0.0f, shakeTrauma - 1.6f * dt);
    const float s = kMaxShake * shakeTrauma * shakeTrauma;
    shakeOffset = {util::RandFloat(-s, s), util::RandFloat(-s, s)};
    if (hurtFlash > 0.0f) hurtFlash -= dt;
    UpdateDamageNumbers(damageNumbers, dt);
}

void Game::UpdatePlaying(float dt) {
    runTime += dt;
    if (banner.timer > 0.0f) banner.timer -= dt;

    ApplyPassiveStats();
    player.Update(dt);
    spawner.Update(*this, dt);
    UpdateEnemies(*this, dt);
    const float hpBefore = player.hp;
    const size_t shotsBefore = projectiles.size();
    for (auto& weapon : weapons) weapon->Update(*this, dt);
    if (projectiles.size() > shotsBefore) audio::Play(audio::Sfx::Shoot);
    UpdateProjectiles(*this, dt);
    UpdateEnemyBullets(*this, dt);
    UpdateEffects(effects, dt);
    RemoveDead();

    int xp = UpdateXpStars(*this, dt);
    if (xp > 0) pendingLevelUps += player.AddXp(xp);
    pendingLevelUps += UpdateChests(*this);  // chests give a free level-up
    rerolls += UpdateRerollPickups(*this, dt);

    // Getting hurt: shake, red flash and an "oof" every few points of damage.
    const float lost = hpBefore - player.hp;
    if (lost > 0.0f) {
        hurtFlash = 0.3f;
        AddShake(fminf(0.35f, lost * 0.04f));
        hurtSoundDamage_ += lost;
        if (hurtSoundDamage_ >= 3.0f) {
            hurtSoundDamage_ = 0.0f;
            audio::Play(audio::Sfx::PlayerHurt);
        }
    }
    UpdateFeedback(dt);

    camera.target = player.pos;
    camera.offset = Vector2Add({cfg::kScreenWidth * 0.5f, cfg::kScreenHeight * 0.5f}, shakeOffset);

    if (bossDefeated) {
        SetState(GameState::Victory);
        EndRun(true);
        return;
    }
    if (player.IsDead()) {
        audio::Play(audio::Sfx::PlayerHurt);
        SetState(GameState::GameOver);
        EndRun(false);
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
    // Dash combos want to dash often.
    if (HasWeapon(WeaponId::RunningScissors) || HasWeapon(WeaponId::Expelled)) {
        player.dashCooldownMax = fminf(player.dashCooldownMax, 1.5f);
    }
}

float Game::DamageMultiplier() const {
    int detention = PassiveLevel(PassiveId::Detention);
    float mult = detention > 0 ? 1.3f + 0.1f * (detention - 1) : 1.0f;
    return mult * (1.0f + kExtraCreditDamage * extraCredit);
}

float Game::AttackSpeedMultiplier() const { return 1.0f + 0.1f * PassiveLevel(PassiveId::Sharpener); }

float Game::SpawnRateMultiplier() const {
    int detention = PassiveLevel(PassiveId::Detention);
    return detention > 0 ? 1.5f + 0.1f * (detention - 1) : 1.0f;
}

int Game::SlotCount() const { return kBaseItemSlots + (PassiveLevel(PassiveId::Backpack) > 0 ? 1 : 0); }

int Game::SlotsUsed() const {
    int n = static_cast<int>(weapons.size());
    for (int i = 0; i < kPassiveCount; ++i) n += (passiveLevels[i] > 0 && !passiveAbsorbed[i]) ? 1 : 0;
    return n;
}

int Game::IngredientLevel(const Ingredient& ing) const {
    if (ing.passive) return passiveAbsorbed[ing.id] ? 0 : passiveLevels[ing.id];
    const Weapon* w = FindWeapon(static_cast<WeaponId>(ing.id));
    return w ? w->Level() : 0;
}

bool Game::RecipeDone(const Recipe& recipe) const {
    return HasWeapon(recipe.result) || weaponRetired[static_cast<int>(recipe.result)];
}

bool Game::RecipeReady(const Recipe& recipe) const {
    // Both ingredients must be owned and fully maxed.
    return !RecipeDone(recipe) && IngredientLevel(recipe.a) >= IngredientMaxLevel(recipe.a) &&
           IngredientLevel(recipe.b) >= IngredientMaxLevel(recipe.b);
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
    audio::Play(audio::Sfx::LevelUp);
    GenerateChoices();
    selectedChoice = 0;
    levelUpInputDelay = 0.35f;
    state = GameState::LevelUp;
}

void Game::GenerateChoices() {
    // Ready combos are always offered first.
    std::vector<LevelUpChoice> result;
    int recipeCount = 0;
    const Recipe* recipes = GetRecipes(&recipeCount);
    for (int i = 0; i < recipeCount && result.size() < 3; ++i) {
        if (RecipeReady(recipes[i])) result.push_back({LevelUpChoice::Kind::Combo, i, 1});
    }

    // Upgrades to owned items, plus new items while a slot is free.
    std::vector<LevelUpChoice> pool;
    const bool slotFree = SlotFree();
    for (int i = 0; i < kBaseWeaponCount; ++i) {
        if (weaponRetired[i]) continue;
        Weapon* w = FindWeapon(static_cast<WeaponId>(i));
        if (w) {
            if (!w->IsMaxLevel()) pool.push_back({LevelUpChoice::Kind::Weapon, i, w->Level() + 1});
        } else if (slotFree) {
            pool.push_back({LevelUpChoice::Kind::Weapon, i, 1});
        }
    }
    for (int i = 0; i < kPassiveCount; ++i) {
        if (passiveAbsorbed[i]) continue;
        int lvl = passiveLevels[i];
        if (lvl > 0) {
            if (lvl < kItemMaxLevel) pool.push_back({LevelUpChoice::Kind::Passive, i, lvl + 1});
        } else if (slotFree) {
            pool.push_back({LevelUpChoice::Kind::Passive, i, 1});
        }
    }

    // Fisher-Yates shuffle, then fill up to three cards.
    for (int i = static_cast<int>(pool.size()) - 1; i > 0; --i) {
        std::swap(pool[i], pool[util::RandInt(0, i)]);
    }
    for (size_t i = 0; i < pool.size() && result.size() < 3; ++i) result.push_back(pool[i]);

    // Nothing left to learn: filler rewards.
    if (result.size() < 3) result.push_back({LevelUpChoice::Kind::Snack, 0, 1});
    if (result.size() < 3) result.push_back({LevelUpChoice::Kind::ExtraCredit, 0, 1});
    choices = result;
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
        case LevelUpChoice::Kind::Combo: {
            int count = 0;
            const Recipe* recipes = GetRecipes(&count);
            if (choice.id >= 0 && choice.id < count && RecipeReady(recipes[choice.id])) FormCombo(recipes[choice.id]);
            break;
        }
        case LevelUpChoice::Kind::Snack:
            player.Heal(player.maxHp * kSnackHealFraction);
            break;
        case LevelUpChoice::Kind::ExtraCredit:
            ++extraCredit;
            break;
    }
    ApplyPassiveStats();
}

void Game::FormCombo(const Recipe& recipe) {
    // The result takes the slot of the first ingredient found in the weapon list;
    // every other ingredient's slot is freed.
    size_t insertAt = weapons.size();
    auto consume = [&](const Ingredient& ing) {
        if (ing.passive) {
            passiveAbsorbed[ing.id] = true;  // effect stays, slot is freed
            return;
        }
        weaponRetired[ing.id] = true;
        for (size_t i = 0; i < weapons.size(); ++i) {
            if (static_cast<int>(weapons[i]->Id()) != ing.id) continue;
            insertAt = std::min(insertAt, i);
            weapons.erase(weapons.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    };
    consume(recipe.a);
    consume(recipe.b);
    insertAt = std::min(insertAt, weapons.size());
    weapons.insert(weapons.begin() + static_cast<std::ptrdiff_t>(insertAt), CreateWeapon(recipe.result));

    banner.id = recipe.result;
    banner.timer = kBannerDuration;
    audio::Play(audio::Sfx::Combo);
    AddShake(0.45f);
    UnlockAchievement(AchievementForWeapon(recipe.result));
}

void Game::PickChoice(int index) {
    if (index < 0 || index >= static_cast<int>(choices.size())) return;
    ApplyChoice(choices[index]);
    FinishLevelUp();
}

void Game::SkipLevelUp() {
    if (!CanSkip()) return;
    --skipsLeft;
    ++skipsUsed;
    FinishLevelUp();  // the lost level is the penalty
}

void Game::RerollChoices() {
    if (!CanReroll()) return;
    --rerolls;
    GenerateChoices();
    selectedChoice = 0;
    levelUpInputDelay = 0.15f;
}

void Game::FinishLevelUp() {
    --pendingLevelUps;
    if (pendingLevelUps > 0) OpenLevelUp();
    else state = GameState::Playing;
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
    bool skip = IsKeyPressed(KEY_X);
    bool reroll = IsKeyPressed(KEY_R);
    for (int i = 0; i < count && i < 3; ++i) {
        if (IsKeyPressed(KEY_ONE + i) || IsKeyPressed(KEY_KP_1 + i)) picked = i;
    }

    Vector2 mouse = GetMousePosition();
    for (int i = 0; i < count; ++i) {
        if (!CheckCollisionPointRec(mouse, ui::LevelUpCardRect(i, count))) continue;
        if (Vector2LengthSqr(GetMouseDelta()) > 0.0f) selectedChoice = i;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) picked = i;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mouse, ui::LevelUpSkipRect())) skip = true;
        if (CheckCollisionPointRec(mouse, ui::LevelUpRerollRect())) reroll = true;
    }

    if (picked >= 0) PickChoice(picked);
    else if (reroll && CanReroll()) RerollChoices();
    else if (skip && CanSkip()) SkipLevelUp();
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
    if (damage > 0.0f) {
        AddDamageNumber(damageNumbers, {enemy.pos.x, enemy.pos.y - enemy.Radius()}, damage);
        audio::Play(audio::Sfx::Hit);
    }
    float force = knockForce * (1.0f - enemy.knockbackResist);
    enemy.knockVel = Vector2Add(enemy.knockVel, Vector2Scale(knockDir, force));
    if (enemy.hp <= 0.0f) {
        OnEnemyKilled(enemy);
        return true;
    }
    return false;
}

Enemy* Game::FindEnemyById(int id) {
    for (Enemy& e : enemies) {
        if (e.id == id) return e.alive ? &e : nullptr;
    }
    return nullptr;
}

const Enemy* Game::FindBoss() const {
    for (const Enemy& e : enemies) {
        if (e.alive && e.IsBoss()) return &e;
    }
    for (const Enemy& e : pendingEnemies_) {
        if (e.IsBoss()) return &e;
    }
    return nullptr;
}

void Game::SpawnEnemy(EnemyType type, Vector2 pos, bool detentionSpawn) {
    const bool important = type == EnemyType::GroupProject || type == EnemyType::FinalExam;
    if (!important && enemies.size() + pendingEnemies_.size() >= static_cast<size_t>(cfg::kMaxEnemies)) return;
    pendingEnemies_.push_back(MakeEnemy(type, pos, Spawner::HpMultiplier(runTime), spawner.NextId()));
    pendingEnemies_.back().detentionSpawn = detentionSpawn;
}

bool Game::DetentionBonusActive() const {
    return HasWeapon(WeaponId::Yardstick) || HasWeapon(WeaponId::Expelled);
}

int Game::DamageArea(Vector2 pos, float radius, float damage, float knockForce, std::vector<Vector2>* killedAt) {
    int killed = 0;
    for (Enemy& e : enemies) {
        if (!e.alive) continue;
        float reach = radius + e.Radius();
        Vector2 to = Vector2Subtract(e.pos, pos);
        if (Vector2LengthSqr(to) > reach * reach) continue;
        if (DamageEnemy(e, damage, util::SafeNormalize(to), knockForce)) {
            ++killed;
            if (killedAt) killedAt->push_back(e.pos);
        }
    }
    return killed;
}

void Game::AddEffect(EffectKind kind, Vector2 pos, float radius, float duration) {
    constexpr size_t kMaxEffects = 300;
    if (effects.size() >= kMaxEffects) return;
    VisualEffect fx;
    fx.kind = kind;
    fx.pos = pos;
    fx.radius = radius;
    fx.duration = duration;
    effects.push_back(fx);
    if (kind == EffectKind::Shockwave) AddShake(0.25f);
    else if (radius >= 50.0f) AddShake(0.05f);
}

void Game::SpawnEnemyBullet(Vector2 pos, Vector2 vel, float damage) {
    constexpr size_t kMaxBullets = 600;
    if (enemyBullets.size() >= kMaxBullets) return;
    EnemyBullet b;
    b.pos = pos;
    b.vel = vel;
    b.damage = damage;
    b.spin = util::RandFloat(0.0f, 2.0f * PI);
    enemyBullets.push_back(b);
}

void Game::OnEnemyKilled(Enemy& enemy) {
    enemy.alive = false;
    ++kills;
    audio::Play(audio::Sfx::EnemyDeath);
    if (enemy.IsBoss()) AddShake(0.9f);
    else if (enemy.IsElite()) AddShake(0.3f);

    switch (enemy.type) {
        case EnemyType::Essay:
            // Splits into three Pages.
            for (int i = 0; i < 3; ++i) {
                Vector2 offset = Vector2Scale(util::FromAngle(i * 2.0f * PI / 3.0f + util::RandFloat(0, 1)), 14.0f);
                SpawnEnemy(EnemyType::Page, Vector2Add(enemy.pos, offset));
            }
            break;
        case EnemyType::GroupProject:
            chests.push_back(Chest{enemy.pos, true});
            break;
        case EnemyType::FinalExam:
            bossDefeated = true;
            break;
        default:
            break;
    }

    // Rare re-roll token, much likelier from elites.
    if (!enemy.IsBoss()) {
        float chance = enemy.IsElite() ? kRerollEliteChance : kRerollDropChance;
        if (util::RandFloat(0.0f, 1.0f) < chance) {
            RerollPickup r;
            r.pos = Vector2Add(enemy.pos, {util::RandFloat(-12.0f, 12.0f), util::RandFloat(-12.0f, 12.0f)});
            rerollPickups.push_back(r);
        }
    }

    int xp = enemy.xpValue;
    // Principal's Yardstick: the extra kids Detention brings in are worth more.
    if (xp > 0 && enemy.detentionSpawn && DetentionBonusActive()) xp = xp * 2 + 1;
    if (xp > 0) DropXpStar(xpStars, enemy.pos, xp);
}

void Game::RemoveDead() {
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const Enemy& e) { return !e.alive; }),
                  enemies.end());
    // Enemies spawned during the frame (summons, Essay pages) join now.
    enemies.insert(enemies.end(), pendingEnemies_.begin(), pendingEnemies_.end());
    pendingEnemies_.clear();
    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) { return !p.alive; }),
        projectiles.end());
}

void Game::Draw() const {
    BeginDrawing();
    ClearBackground(render::kOutOfBoundsColor);

    if (state == GameState::MainMenu) {
        menu::DrawMainMenu(*this);
    } else if (state == GameState::Achievements) {
        menu::DrawAchievements(*this);
    } else {
        DrawRun();
    }
    ui::DrawAchievementToast(*this);

    EndDrawing();
}

void Game::DrawRun() const {
    BeginMode2D(camera);
    render::DrawFloor(camera);
    for (const XpStar& s : xpStars) render::DrawXpStar(s.pos, s.value, runTime);
    for (const Chest& c : chests) render::DrawChest(c.pos, runTime);
    for (const RerollPickup& r : rerollPickups) render::DrawRerollPickup(r.pos, runTime);
    const bool detentionMarks = DetentionBonusActive();
    for (const auto& weapon : weapons) weapon->DrawUnder(*this);
    for (const Enemy& e : enemies) {
        if (!e.IsElite() && !e.IsBoss()) render::DrawEnemy(e, detentionMarks);
    }
    for (const Enemy& e : enemies) {  // big ones on top
        if (e.IsElite() || e.IsBoss()) render::DrawEnemy(e, detentionMarks);
    }
    for (const auto& weapon : weapons) weapon->Draw(*this);
    for (const Projectile& p : projectiles) render::DrawProjectile(p);
    for (const VisualEffect& fx : effects) render::DrawEffect(fx);
    render::DrawPlayer(player);
    for (const EnemyBullet& b : enemyBullets) render::DrawEnemyBullet(b);
    for (const DamageNumber& n : damageNumbers) render::DrawDamageNumber(n);
    EndMode2D();

    ui::DrawHurtFlash(*this);
    ui::DrawHud(*this);
    ui::DrawOffscreenMarkers(*this);
    if (state == GameState::Playing || state == GameState::Paused) ui::DrawComboBanner(*this);
    if (state == GameState::LevelUp) ui::DrawLevelUp(*this);
    if (state == GameState::Paused) menu::DrawPause(*this);
    if (state == GameState::GameOver) menu::DrawGameOver(*this);
    if (state == GameState::Victory) menu::DrawVictory(*this);
}
