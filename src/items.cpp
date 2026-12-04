#include "items.h"

namespace {

// Keep levelText in sync with each weapon's OnLevelUp in weapon.cpp.
const ItemInfo kWeaponInfo[] = {
    {"Paper Plane",
     "Flies straight where you face, piercing every enemy.",
     {"", "+damage, +1 plane", "+damage, bigger planes", "+damage, faster cooldown", "+damage, +1 plane"},
     {120, 190, 250, 255},
     false},
    {"Stapler",
     "Bursts of staples in a short cone where you move.",
     {"", "+damage, +2 staples", "+damage, faster cooldown", "+damage, longer range", "+damage, +3 staples"},
     {170, 170, 190, 255},
     false},
    {"Dog",
     "A good boy who bites the nearest enemy. Heals you on kills.",
     {"", "+damage, runs faster", "+damage, bites faster", "+damage, bigger bites", "+damage, +1 dog"},
     {190, 140, 90, 255},
     false},
    {"Lighter",
     "Flame aura that burns nearby enemies over time.",
     {"", "+damage, bigger aura", "+damage, burns faster", "+damage, bigger aura", "+damage, hotter burn"},
     {250, 130, 50, 255},
     false},
    {"Pencil",
     "Thrown at the nearest enemy like a dart.",
     {"", "+damage, +1 pencil", "+damage, faster cooldown", "+damage, faster pencils", "+damage, +1 pencil"},
     {250, 200, 40, 255},
     false},
    {"Ruler",
     "Wide melee swipe in front with heavy knockback.",
     {"", "+damage, wider reach", "+damage, faster cooldown", "+damage, more knockback", "+damage, also swipes behind"},
     {120, 200, 140, 255},
     false},
    {"Scissors",
     "Blades orbit you and cut on contact.",
     {"", "+damage, +1 blade", "+damage, spin faster", "+damage, bigger orbit", "+damage, +1 blade"},
     {220, 90, 110, 255},
     false},
};
static_assert(sizeof(kWeaponInfo) / sizeof(kWeaponInfo[0]) == kWeaponCount, "Every weapon needs ItemInfo");

// Keep levelText in sync with the passive effects in game.cpp.
const ItemInfo kPassiveInfo[] = {
    {"Backpack",
     "+30% pickup radius and +1 weapon slot.",
     {"", "+30% pickup radius", "+30% pickup radius", "+30% pickup radius", "+30% pickup radius"},
     {200, 90, 50, 255},
     false},
    {"Sharpener",
     "+10% attack speed for all weapons.",
     {"", "+10% attack speed", "+10% attack speed", "+10% attack speed", "+10% attack speed"},
     {150, 210, 230, 255},
     false},
    {"Hall Pass",
     "Space to dash with brief invincibility.",
     {"", "Shorter dash cooldown", "Shorter dash cooldown", "Shorter dash cooldown", "Shorter dash cooldown"},
     {120, 220, 120, 255},
     false},
    {"Detention",
     "CURSED: +30% damage, +50% enemy spawns, -15% move speed.",
     {"", "+10% damage, +10% spawns", "+10% damage, +10% spawns", "+10% damage, +10% spawns",
      "+10% damage, +10% spawns"},
     {200, 60, 200, 255},
     true},
};
static_assert(sizeof(kPassiveInfo) / sizeof(kPassiveInfo[0]) == kPassiveCount, "Every passive needs ItemInfo");

const ItemInfo kSnackInfo{"Snack Break", "Restore 30% HP. Nothing else left to learn!", {"", "", "", "", ""},
                          {240, 170, 200, 255}, false};

}  // namespace

const ItemInfo& GetWeaponInfo(WeaponId id) { return kWeaponInfo[static_cast<int>(id)]; }
const ItemInfo& GetPassiveInfo(PassiveId id) { return kPassiveInfo[static_cast<int>(id)]; }

const ItemInfo& GetChoiceInfo(const LevelUpChoice& choice) {
    switch (choice.kind) {
        case LevelUpChoice::Kind::Weapon: return GetWeaponInfo(static_cast<WeaponId>(choice.id));
        case LevelUpChoice::Kind::Passive: return GetPassiveInfo(static_cast<PassiveId>(choice.id));
        case LevelUpChoice::Kind::Snack: break;
    }
    return kSnackInfo;
}

const char* GetChoiceDescription(const LevelUpChoice& choice) {
    const ItemInfo& info = GetChoiceInfo(choice);
    if (choice.kind == LevelUpChoice::Kind::Snack || choice.nextLevel <= 1) return info.blurb;
    return info.levelText[choice.nextLevel - 1];
}
