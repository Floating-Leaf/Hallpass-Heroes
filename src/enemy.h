#pragma once

#include "raylib.h"

class Game;

enum class EnemyType {
    Worksheet,     // basic, slow, low HP
    PopQuiz,       // fast, very low HP, comes in groups
    Textbook,      // slow tank, knocks the player back
    Essay,         // splits into 3 Pages on death
    Page,          // small fragment of an Essay
    GroupProject,  // elite: summons Worksheets, drops a chest
    FinalExam,     // boss
    JungleOps,     // secret-stage boss: The Final Exam: Jungle Ops
    Count
};

// Static per-type stats. Instances copy what they need at spawn time so
// difficulty scaling can modify them.
struct EnemyDef {
    const char* name;
    const char* label;      // short text drawn on the enemy
    float hp;
    float speed;            // px/s
    float size;             // side length of the square body
    float contactDps;       // damage per second while touching the player
    float knockbackResist;  // 0 = full knockback, 1 = immune
    int xpValue;            // gold stars dropped on death
    bool scalesWithTime;    // HP multiplied by the per-minute ramp (false for the boss)
    Color color;
};

const EnemyDef& GetEnemyDef(EnemyType type);

struct Enemy {
    int id = 0;
    EnemyType type = EnemyType::Worksheet;
    Vector2 pos{0.0f, 0.0f};
    Vector2 knockVel{0.0f, 0.0f};
    float hp = 1.0f;
    float maxHp = 1.0f;
    float speed = 0.0f;
    float size = 0.0f;
    float contactDps = 0.0f;
    float knockbackResist = 0.0f;
    float hitFlash = 0.0f;  // > 0 right after taking damage
    float burnTimer = 0.0f; // seconds of burning left
    float burnDps = 0.0f;
    float burnTick = 0.0f;  // time until the next burn damage tick
    int xpValue = 1;
    bool alive = true;
    bool detentionSpawn = false;  // extra spawn caused by Detention

    // Status effects from items.
    float markTimer = 0.0f;   // Highlighter: > 0 while marked
    float markBonus = 0.0f;   // extra damage taken while marked (0.25 = +25%)
    float slowTimer = 0.0f;   // Glue Stick: > 0 while stuck
    float slowAmount = 0.0f;  // fraction of speed lost while stuck

    // Secret stage: homework in bandanas that throws paper back.
    bool bandana = false;
    bool shooter = false;      // throws paper balls at the player
    float shootTimer = 0.0f;

    // Behaviour timers (meaning depends on type).
    float attackTimer = 0.0f;  // boss: next pattern; textbook: shove cooldown
    float summonTimer = 0.0f;  // elites/boss: next summon
    float burstTimer = 0.0f;   // boss: time left in a spiral burst
    float burstEmit = 0.0f;    // boss: time until next spiral shot
    float spiralAngle = 0.0f;
    int patternIndex = 0;
    int volleys = 0;           // Jungle Ops: aimed fans still to fire
    float volleyTimer = 0.0f;

    float Radius() const { return size * 0.5f; }
    bool IsBurning() const { return burnTimer > 0.0f; }
    bool IsElite() const { return type == EnemyType::GroupProject; }
    bool IsBoss() const { return type == EnemyType::FinalExam || type == EnemyType::JungleOps; }
    bool IsMarked() const { return markTimer > 0.0f; }
    // Sets the enemy on fire; keeps the stronger burn if already burning.
    void Ignite(float dps, float duration) {
        if (dps > burnDps || burnTimer <= 0.0f) burnDps = dps;
        if (duration > burnTimer) burnTimer = duration;
    }
};

Enemy MakeEnemy(EnemyType type, Vector2 pos, float hpMultiplier, int id);
// Puts a bandana on an enemy for the secret stage (some of them start throwing paper).
void GiveBandana(Enemy& enemy);
// Sticks an enemy in glue for `duration` seconds, losing `amount` of its speed (bosses resist).
void SlowEnemy(Enemy& enemy, float amount, float duration);

// Moves enemies toward the player, runs per-type behaviour (summons, boss
// patterns, shoves), keeps them from stacking and applies contact damage.
void UpdateEnemies(Game& game, float dt);
