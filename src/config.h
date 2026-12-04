#pragma once

// Global tuning constants. Gameplay numbers that belong to a single system
// (an enemy type, a weapon) live next to that system instead.
namespace cfg {

constexpr int kScreenWidth = 1280;
constexpr int kScreenHeight = 720;
constexpr int kTargetFps = 60;
constexpr const char* kWindowTitle = "Hallpass Heroes";

// The map spans [-kMapHalfExtent, kMapHalfExtent] on both axes.
constexpr float kMapHalfExtent = 3000.0f;
constexpr float kTileSize = 64.0f;

// Enemies spawn just outside the visible screen (half diagonal is ~734px).
constexpr float kSpawnDistance = 820.0f;
constexpr int kMaxEnemies = 500;

// When The Final Exam shows up (seconds). The secret stage only unlocks if all
// three ultimates are formed before this time, so changing it moves both.
constexpr float kBossSpawnTime = 600.0f;

// Largest simulation step, so a hitch never teleports things through walls.
constexpr float kMaxFrameTime = 1.0f / 30.0f;

}  // namespace cfg
