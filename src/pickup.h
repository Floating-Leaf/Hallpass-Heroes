#pragma once

#include <vector>

#include "raylib.h"

class Game;

// Gold stars dropped by enemies. Worth XP when collected.
struct XpStar {
    Vector2 pos{0.0f, 0.0f};
    int value = 1;
    bool magnetized = false;  // once pulled in, it keeps homing on the player
    float speed = 0.0f;
    bool alive = true;
};

// Dropped by elites. Touching it grants a free level-up.
struct Chest {
    Vector2 pos{0.0f, 0.0f};
    bool alive = true;
};

// Rare drops from enemies.
enum class SpecialKind {
    Reroll,  // a stored re-roll for the level-up picker
    Magnet,  // pulls every gold star on the map to the player for a few seconds
};

struct SpecialPickup {
    SpecialKind kind = SpecialKind::Reroll;
    Vector2 pos{0.0f, 0.0f};
    bool magnetized = false;
    float speed = 0.0f;
    bool alive = true;
};

// Drops a star, merging into a nearby one when the floor gets crowded.
void DropXpStar(std::vector<XpStar>& stars, Vector2 pos, int value);

// Pulls stars in when inside the pickup radius (or everywhere while a magnet
// is active) and collects them on touch.
// Returns the XP collected this frame.
int UpdateXpStars(Game& game, float dt);

// Collects chests the player touches. Returns how many were opened.
int UpdateChests(Game& game);

// Pulls in and collects special drops, applying each one (re-roll stored,
// magnet switched on). Returns how many were picked up.
int UpdateSpecialPickups(Game& game, float dt);
