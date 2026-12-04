#pragma once

#include "raylib.h"
#include "raymath.h"

namespace util {

// Uniform float in [min, max].
float RandFloat(float min, float max);
// Uniform int in [min, max].
int RandInt(int min, int max);

// Unit vector for an angle in radians.
inline Vector2 FromAngle(float radians) { return {cosf(radians), sinf(radians)}; }

// Normalized vector, or `fallback` if v is (near) zero.
inline Vector2 SafeNormalize(Vector2 v, Vector2 fallback = {1.0f, 0.0f}) {
    float len = Vector2Length(v);
    if (len < 0.0001f) return fallback;
    return Vector2Scale(v, 1.0f / len);
}

// Frame-rate independent exponential decay toward zero.
inline Vector2 Damp(Vector2 v, float rate, float dt) {
    return Vector2Scale(v, expf(-rate * dt));
}

}  // namespace util
