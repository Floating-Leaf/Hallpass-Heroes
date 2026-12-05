#pragma once

#include <array>
#include <memory>
#include <vector>

#include "achievements.h"
#include "effect.h"
#include "enemy.h"
#include "items.h"
#include "pickup.h"
#include "player.h"
#include "projectile.h"
#include "raylib.h"
#include "settings.h"
#include "settings_menu.h"
#include "spawner.h"
#include "weapon.h"

enum class GameState {
    MainMenu,
    Achievements,
    Settings,
    Playing,
    Paused,
    LevelUp,
    GameOver,
    Victory,
};

// Which map the run is on. The jungle is the secret stage (Operation Homework).
enum class Stage { Classroom, Jungle };

// Owns the whole run: player, enemies, projectiles, weapons and the camera.
class Game {
public:
    Game();

    // Starts a fresh run (from the menu, or "play again").
    void Reset();
    void Update(float dt);
    void Draw() const;

    // --- Queries / actions used by weapons and systems ---------------------
    // Up to `maxCount` living enemies within `maxRange` of `from`, closest first.
    std::vector<Enemy*> FindNearestEnemies(Vector2 from, float maxRange, int maxCount);
    // Returns true if this hit killed the enemy.
    bool DamageEnemy(Enemy& enemy, float damage, Vector2 knockDir, float knockForce);
    Enemy* FindEnemyById(int id);
    const Enemy* FindBoss() const;
    bool IsBossAlive() const { return FindBoss() != nullptr; }

    // Queues an enemy; it joins the field at the end of the frame so systems
    // iterating `enemies` are never invalidated. Regular enemies respect the cap.
    // `detentionSpawn` marks enemies that only exist because of Detention's extra spawns.
    void SpawnEnemy(EnemyType type, Vector2 pos, bool detentionSpawn = false);
    void SpawnEnemyBullet(Vector2 pos, Vector2 vel, float damage);
    // Damages every enemy within `radius` of `pos` (knocked outward). Returns the
    // number killed; their positions are appended to `killedAt` if given.
    int DamageArea(Vector2 pos, float radius, float damage, float knockForce,
                   std::vector<Vector2>* killedAt = nullptr);
    void AddEffect(EffectKind kind, Vector2 pos, float radius, float duration);

    // --- Items ----------------------------------------------------------------
    // Weapons and passives share one pool of slots. Passives merged into a
    // combo stop taking a slot but keep their effect ("absorbed").
    Weapon* FindWeapon(WeaponId id) const;
    bool HasWeapon(WeaponId id) const { return FindWeapon(id) != nullptr; }
    int PassiveLevel(PassiveId id) const { return passiveLevels[static_cast<int>(id)]; }
    bool PassiveAbsorbed(PassiveId id) const { return passiveAbsorbed[static_cast<int>(id)]; }
    int SlotsUsed() const;
    int SlotCount() const;
    bool SlotFree() const { return SlotsUsed() < SlotCount(); }
    // Current level of an ingredient (0 = not owned, merged items count as not owned).
    int IngredientLevel(const Ingredient& ing) const;
    bool RecipeReady(const Recipe& recipe) const;
    // True once the recipe's result has been made (or used up in an ultimate).
    bool RecipeDone(const Recipe& recipe) const;
    // Principal's Yardstick (or Expelled) owned: Detention spawns drop bonus XP.
    bool DetentionBonusActive() const;

    // Global modifiers from passives (and the secret stage).
    float DamageMultiplier() const;
    float AttackSpeedMultiplier() const;
    float SpawnRateMultiplier() const;
    float CritChance() const;  // Calculator
    static constexpr float kCritMultiplier = 2.0f;

    // --- Secret stage: Operation Homework ---------------------------------------
    bool InJungle() const { return stage == Stage::Jungle; }
    // True while the "OPERATION HOMEWORK" transition plays (the world is frozen).
    bool SecretTransitionActive() const { return secretTransition > 0.0f; }
    Stage stage = Stage::Classroom;
    float secretTransition = 0.0f;   // seconds left in the transition
    float secretBannerTimer = 0.0f;  // mission briefing banner after the transition
    static constexpr float kSecretTransitionDuration = 3.2f;
    static constexpr float kSecretBannerDuration = 5.0f;
    static constexpr float kJungleHpMultiplier = 1.6f;     // on top of the per-minute ramp
    static constexpr float kJungleSpawnMultiplier = 1.4f;  // on top of everything else

    // --- Achievements / feedback ---------------------------------------------
    // Unlocks (and saves) an achievement; shows a toast the first time.
    void UnlockAchievement(AchievementId id);
    // Adds camera shake (0..1, stacks and decays).
    void AddShake(float amount);

    AchievementStore achievements;
    Settings settings;
    settings_menu::State settingsPage;
    // Pushes `settings` to audio and the window (fullscreen).
    void ApplySettings();
    // Writes achievements + settings to save.dat.
    void SaveGame() const;
    std::vector<AchievementId> toastQueue;  // front is on screen
    float toastTimer = 0.0f;
    static constexpr float kToastDuration = 3.2f;
    std::vector<DamageNumber> damageNumbers;
    float shakeTrauma = 0.0f;
    Vector2 shakeOffset{0.0f, 0.0f};
    float hurtFlash = 0.0f;  // red screen-edge flash after taking damage

    // Menus: highlighted button on the current screen.
    int menuSelection = 0;
    float menuTime = 0.0f;  // drives the menu backdrop animation
    bool quitRequested = false;

    // --- State ----------------------------------------------------------------
    GameState state = GameState::MainMenu;
    Player player;
    std::vector<Enemy> enemies;
    std::vector<Projectile> projectiles;
    std::vector<EnemyBullet> enemyBullets;
    std::vector<XpStar> xpStars;
    std::vector<Chest> chests;
    std::vector<SpecialPickup> specialPickups;
    std::vector<std::unique_ptr<Weapon>> weapons;
    std::array<int, kPassiveCount> passiveLevels{};  // 0 = not owned
    std::array<bool, kPassiveCount> passiveAbsorbed{};  // merged into a combo: keeps its effect, frees its slot
    std::array<bool, kWeaponCount> weaponRetired{};     // merged into a combo: never offered again
    int extraCredit = 0;                                // filler picks taken (+damage each)
    std::vector<VisualEffect> effects;

    // "COMBO UNLOCKED" banner, shown once play resumes.
    struct Banner {
        WeaponId id = WeaponId::Hellhound;
        float timer = 0.0f;
    };
    Banner banner;
    static constexpr float kBannerDuration = 3.5f;
    Spawner spawner;
    Camera2D camera{};

    // Level-up picker.
    int pendingLevelUps = 0;
    std::vector<LevelUpChoice> choices;
    int selectedChoice = 0;
    float levelUpInputDelay = 0.0f;  // ignore input briefly so held keys don't auto-pick
    // Applies card `index` of the current picker and moves on (next picker or back to play).
    void PickChoice(int index);
    // Gives up this level-up for nothing (costs one of the run's skips).
    void SkipLevelUp();
    // Spends a stored re-roll for three fresh cards.
    void RerollChoices();
    bool CanSkip() const { return skipsLeft > 0; }
    bool CanReroll() const { return rerolls > 0; }

    static constexpr int kSkipsPerRun = 3;
    int skipsLeft = kSkipsPerRun;
    int skipsUsed = 0;
    int rerolls = 0;  // collected re-roll tokens

    // Special drops. A run that reaches 15:00 kills roughly 8,000-15,000 enemies
    // and about 12 Group Projects, so these work out to about 2-4 re-rolls and
    // slightly fewer magnets per run. Past the third drop of a kind, each extra
    // one quarters the odds of the next, so even a huge-kill run rarely finds more than 4.
    static constexpr float kRerollDropChance = 0.0002f;  // per regular kill
    static constexpr float kRerollEliteChance = 0.07f;   // per Group Project kill
    static constexpr float kMagnetDropChance = 0.00014f;
    static constexpr float kMagnetEliteChance = 0.045f;
    int rerollsDropped = 0;
    int magnetsDropped = 0;
    float magnetTimer = 0.0f;  // > 0 while every star on the map flies to the player
    static constexpr float kMagnetDuration = 5.0f;
    // Applies a collected special drop.
    void CollectSpecial(SpecialKind kind);

    float runTime = 0.0f;  // seconds survived
    int kills = 0;
    bool bossDefeated = false;

private:
    std::vector<Enemy> pendingEnemies_;
    float hurtSoundDamage_ = 0.0f;  // damage taken since the last "hurt" sound
    float menuInputDelay_ = 0.0f;   // ignore menu input briefly after a screen change
    GameState settingsReturn_ = GameState::MainMenu;  // where Settings > Back goes

    void UpdatePlaying(float dt);
    void UpdateMainMenu();
    void UpdateAchievementsPage();
    void UpdateSettingsPage();
    void OpenSettings();  // from the main menu or the pause menu
    void UpdatePaused();
    void UpdateRunOver();
    void SetState(GameState next);  // switches screens and resets the menu highlight
    void EndRun(bool won);          // run-end achievements
    void UpdateFeedback(float dt);  // shake, hurt flash, damage numbers
    void DrawRun() const;
    void UpdateLevelUp(float dt);
    void ApplyPassiveStats();
    void OpenLevelUp();
    void FinishLevelUp();  // one pending level-up resolved: next picker or back to play
    void GenerateChoices();
    void ApplyChoice(const LevelUpChoice& choice);
    void FormCombo(const Recipe& recipe);
    void OnEnemyKilled(Enemy& enemy);
    void TryDropSpecials(const Enemy& enemy);
    // Called whenever an ultimate forms: starts Operation Homework if all three are owned in time.
    void CheckSecretStage();
    void EnterJungle();  // midpoint of the transition: swap map, music, enemies
    void RemoveDead();
};
