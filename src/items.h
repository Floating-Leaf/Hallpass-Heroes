#pragma once

#include "raylib.h"

// Static catalogue of every pickable item (weapons + passives): names,
// descriptions and per-level upgrade text shown on level-up cards.

enum class WeaponId {
    PaperPlane,
    Stapler,
    Dog,
    Lighter,
    Pencil,
    Ruler,
    Scissors,
    Count
};

enum class PassiveId {
    Backpack,
    Sharpener,
    HallPass,
    Detention,
    Count
};

constexpr int kWeaponCount = static_cast<int>(WeaponId::Count);
constexpr int kPassiveCount = static_cast<int>(PassiveId::Count);
constexpr int kItemMaxLevel = 5;

constexpr int kBaseWeaponSlots = 5;
constexpr int kPassiveSlots = 4;

struct ItemInfo {
    const char* name;
    const char* blurb;                     // shown when the item is new
    const char* levelText[kItemMaxLevel];  // levelText[n-1] = what level n gives
    Color color;                           // card / HUD accent
    bool cursed;
};

const ItemInfo& GetWeaponInfo(WeaponId id);
const ItemInfo& GetPassiveInfo(PassiveId id);

// One card offered on level-up.
struct LevelUpChoice {
    enum class Kind { Weapon, Passive, Snack };
    Kind kind = Kind::Snack;
    int id = 0;         // WeaponId or PassiveId, cast to int
    int nextLevel = 1;  // level the item will have after picking (1 = new)
};

const ItemInfo& GetChoiceInfo(const LevelUpChoice& choice);
// Text describing what this pick does (blurb for new items, upgrade text otherwise).
const char* GetChoiceDescription(const LevelUpChoice& choice);
