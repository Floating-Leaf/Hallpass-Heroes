#pragma once

#include <vector>

#include "raylib.h"

// Short-lived, purely visual effects (explosions, shockwaves). Gameplay never
// reads these; drawing lives in render.cpp.
enum class EffectKind {
    Explosion,  // fireball / bomb burst
    Shockwave,  // expanding ring (Expelled dash, big sweeps)
};

struct VisualEffect {
    EffectKind kind = EffectKind::Explosion;
    Vector2 pos{0.0f, 0.0f};
    float radius = 40.0f;
    float time = 0.0f;  // seconds since spawn
    float duration = 0.4f;

    float Progress() const { return duration > 0.0f ? time / duration : 1.0f; }
};

void UpdateEffects(std::vector<VisualEffect>& effects, float dt);

// Floating damage number over a hit enemy.
struct DamageNumber {
    Vector2 pos{0.0f, 0.0f};
    float amount = 0.0f;
    float time = 0.0f;
    bool crit = false;  // Calculator crit: drawn bigger and orange
    static constexpr float kDuration = 0.7f;
};

// Adds a number (oldest dropped past the cap).
void AddDamageNumber(std::vector<DamageNumber>& numbers, Vector2 pos, float amount, bool crit = false);
void UpdateDamageNumbers(std::vector<DamageNumber>& numbers, float dt);
