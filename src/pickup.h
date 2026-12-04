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

// Rare drop: a stored re-roll for the level-up picker.
struct RerollPickup {
    Vector2 pos{0.0f, 0.0f};
    bool magnetized = false;
    float speed = 0.0f;
    bool alive = true;
};

// Drops a star, merging into a nearby one when the floor gets crowded.
void DropXpStar(std::vector<XpStar>& stars, Vector2 pos, int value);

// Pulls stars in when inside the pickup radius and collects them on touch.
// Returns the XP collected this frame.
int UpdateXpStars(Game& game, float dt);

// Collects chests the player touches. Returns how many were opened.
int UpdateChests(Game& game);

// Pulls in and collects re-roll tokens. Returns how many were picked up.
int UpdateRerollPickups(Game& game, float dt);
