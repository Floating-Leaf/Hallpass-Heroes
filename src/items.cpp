#include "items.h"

namespace {

// Keep levelText in sync with each weapon's OnLevelUp in weapon.cpp.
const ItemInfo kWeaponInfo[] = {
    {"Paper Plane",
     "Flies straight where you face, piercing every enemy.",
     {"", "+damage, +1 plane", "+damage, bigger planes", "+damage, faster cooldown", "+damage, +1 plane"},
     {120, 190, 250, 255},
     false, nullptr},
    {"Stapler",
     "Bursts of staples in a short cone where you move.",
     {"", "+damage, +2 staples", "+damage, faster cooldown", "+damage, longer range", "+damage, +3 staples"},
     {170, 170, 190, 255},
     false, nullptr},
    {"Dog",
     "A good boy who bites the nearest enemy. Heals you on kills.",
     {"", "+damage, runs faster", "+damage, bites faster", "+damage, bigger bites", "+damage, +1 dog"},
     {190, 140, 90, 255},
     false, nullptr},
    {"Lighter",
     "Flame aura that burns nearby enemies over time.",
     {"", "+damage, bigger aura", "+damage, burns faster", "+damage, bigger aura", "+damage, hotter burn"},
     {250, 130, 50, 255},
     false, nullptr},
    {"Pencil",
     "Thrown at the nearest enemy like a dart.",
     {"", "+damage, +1 pencil", "+damage, faster cooldown", "+damage, faster pencils", "+damage, +1 pencil"},
     {250, 200, 40, 255},
     false, nullptr},
    {"Ruler",
     "Wide melee swipe in front with heavy knockback.",
     {"", "+damage, wider reach", "+damage, faster cooldown", "+damage, more knockback", "+damage, also swipes behind"},
     {120, 200, 140, 255},
     false, nullptr},
    {"Scissors",
     "Blades orbit you and cut on contact.",
     {"", "+damage, +1 blade", "+damage, spin faster", "+damage, bigger orbit", "+damage, +1 blade"},
     {220, 90, 110, 255},
     false, nullptr},
    // --- Combos ---
    {"Hellhound",
     "Dogs breathe fire: flamethrower bites that torch enemies and leave burning trails.",
     {"", "", "", "", ""},
     {235, 80, 40, 255},
     false, "Good boy. Hot boy."},
    {"Fighter Jet",
     "Jets circle the screen, strafing everything with staples.",
     {"", "", "", "", ""},
     {110, 160, 240, 255},
     false, "Permission to buzz the tower."},
    {"Mechanical Pencil Minigun",
     "A constant stream of lead at the nearest enemies.",
     {"", "", "", "", ""},
     {255, 215, 60, 255},
     false, "Click click click click click."},
    {"Running with Scissors",
     "Dashing flings blades in a spiral and leaves a slicing trail.",
     {"", "", "", "", ""},
     {240, 80, 120, 255},
     false, "Exactly what they told you not to do."},
    {"Principal's Yardstick",
     "Giant screen-wide sweeps. Extra Detention spawns drop bonus XP.",
     {"", "", "", "", ""},
     {170, 230, 120, 255},
     false, "Somebody's going to the office."},
    // --- Ultimates ---
    {"Devil Dog Gone Wild",
     "The dog straps on a flamethrower pack and charges across the screen. Kills explode and chain.",
     {"", "", "", "", ""},
     {255, 60, 30, 255},
     false, "I love the smell of burnt homework in the morning."},
    {"Pop Quiz Air Raid",
     "Jets do bombing runs dropping rows of exploding pencils. The minigun keeps firing.",
     {"", "", "", "", ""},
     {120, 200, 255, 255},
     false, "Pencils down. From 10,000 feet."},
    {"Expelled",
     "Every dash is a screen-clearing charge. Elites you hit are deleted.",
     {"", "", "", "", ""},
     {255, 90, 200, 255},
     false, "And don't come back."},
};
static_assert(sizeof(kWeaponInfo) / sizeof(kWeaponInfo[0]) == kWeaponCount, "Every weapon needs ItemInfo");

// Keep levelText in sync with the passive effects in game.cpp.
const ItemInfo kPassiveInfo[] = {
    {"Backpack",
     "+30% pickup radius and +1 item slot.",
     {"", "+30% pickup radius", "+30% pickup radius", "+30% pickup radius", "+30% pickup radius"},
     {200, 90, 50, 255},
     false, nullptr},
    {"Sharpener",
     "+10% attack speed for all weapons.",
     {"", "+10% attack speed", "+10% attack speed", "+10% attack speed", "+10% attack speed"},
     {150, 210, 230, 255},
     false, nullptr},
    {"Hall Pass",
     "Space to dash with brief invincibility.",
     {"", "Shorter dash cooldown", "Shorter dash cooldown", "Shorter dash cooldown", "Shorter dash cooldown"},
     {120, 220, 120, 255},
     false, nullptr},
    {"Detention",
     "CURSED: +30% damage, +50% enemy spawns, -15% move speed.",
     {"", "+10% damage, +10% spawns", "+10% damage, +10% spawns", "+10% damage, +10% spawns",
      "+10% damage, +10% spawns"},
     {200, 60, 200, 255},
     true, nullptr},
};
static_assert(sizeof(kPassiveInfo) / sizeof(kPassiveInfo[0]) == kPassiveCount, "Every passive needs ItemInfo");

const ItemInfo kSnackInfo{"Snack Break", "Restore 30% of your max HP.", {"", "", "", "", ""},
                          {240, 170, 200, 255}, false, nullptr};
const ItemInfo kExtraCreditInfo{"Extra Credit", "+5% damage for all weapons, for the rest of the run.",
                                {"", "", "", "", ""}, {255, 200, 90, 255}, false, nullptr};

constexpr int W(WeaponId id) { return static_cast<int>(id); }
constexpr int P(PassiveId id) { return static_cast<int>(id); }

// Ingredient `a` is always the weapon whose slot the result takes over.
const Recipe kRecipes[] = {
    // Combos: a maxed base weapon + a partner (any level).
    {WeaponId::Hellhound, {false, W(WeaponId::Dog), kItemMaxLevel}, {false, W(WeaponId::Lighter), 1}},
    {WeaponId::FighterJet, {false, W(WeaponId::PaperPlane), kItemMaxLevel}, {false, W(WeaponId::Stapler), 1}},
    {WeaponId::MechPencil, {false, W(WeaponId::Pencil), kItemMaxLevel}, {true, P(PassiveId::Sharpener), 1}},
    {WeaponId::RunningScissors, {false, W(WeaponId::Scissors), kItemMaxLevel}, {true, P(PassiveId::HallPass), 1}},
    {WeaponId::Yardstick, {false, W(WeaponId::Ruler), kItemMaxLevel}, {true, P(PassiveId::Detention), 1}},
    // Ultimates.
    {WeaponId::DevilDog, {false, W(WeaponId::Hellhound), 1}, {true, P(PassiveId::Backpack), kItemMaxLevel}},
    {WeaponId::AirRaid, {false, W(WeaponId::FighterJet), 1}, {false, W(WeaponId::MechPencil), 1}},
    {WeaponId::Expelled, {false, W(WeaponId::RunningScissors), 1}, {false, W(WeaponId::Yardstick), 1}},
};

}  // namespace

const ItemInfo& GetWeaponInfo(WeaponId id) { return kWeaponInfo[static_cast<int>(id)]; }
const ItemInfo& GetPassiveInfo(PassiveId id) { return kPassiveInfo[static_cast<int>(id)]; }

ItemTier GetWeaponTier(WeaponId id) {
    if (id >= WeaponId::DevilDog) return ItemTier::Ultimate;
    if (id >= WeaponId::Hellhound) return ItemTier::Combo;
    return ItemTier::Base;
}

int GetWeaponMaxLevel(WeaponId id) { return GetWeaponTier(id) == ItemTier::Base ? kItemMaxLevel : 1; }

const Recipe* GetRecipes(int* count) {
    *count = static_cast<int>(sizeof(kRecipes) / sizeof(kRecipes[0]));
    return kRecipes;
}

const ItemInfo& GetIngredientInfo(const Ingredient& ing) {
    return ing.passive ? GetPassiveInfo(static_cast<PassiveId>(ing.id)) : GetWeaponInfo(static_cast<WeaponId>(ing.id));
}

const ItemInfo& GetChoiceInfo(const LevelUpChoice& choice) {
    switch (choice.kind) {
        case LevelUpChoice::Kind::Weapon: return GetWeaponInfo(static_cast<WeaponId>(choice.id));
        case LevelUpChoice::Kind::Passive: return GetPassiveInfo(static_cast<PassiveId>(choice.id));
        case LevelUpChoice::Kind::Combo: return GetWeaponInfo(kRecipes[choice.id].result);
        case LevelUpChoice::Kind::ExtraCredit: return kExtraCreditInfo;
        case LevelUpChoice::Kind::Snack: break;
    }
    return kSnackInfo;
}

const char* GetChoiceDescription(const LevelUpChoice& choice) {
    const ItemInfo& info = GetChoiceInfo(choice);
    if (choice.kind != LevelUpChoice::Kind::Weapon && choice.kind != LevelUpChoice::Kind::Passive) return info.blurb;
    if (choice.nextLevel <= 1) return info.blurb;
    return info.levelText[choice.nextLevel - 1];
}
