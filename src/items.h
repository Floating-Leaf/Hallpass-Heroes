#pragma once

#include "raylib.h"

// Static catalogue of every item: base weapons, combos, ultimates and
// passives. Names, descriptions, per-level upgrade text and combo recipes.

enum class WeaponId {
    // Base weapons (offered on level-up).
    PaperPlane,
    Stapler,
    Dog,
    Lighter,
    Pencil,
    Ruler,
    Scissors,
    GlueStick,    // no combo
    Highlighter,  // no combo
    // Combos (formed from a maxed base weapon + another item).
    Hellhound,
    FighterJet,
    MechPencil,
    RunningScissors,
    Yardstick,
    // Ultimates (formed from a combo + another item).
    DevilDog,
    AirCav,
    Expelled,
    Count
};

enum class PassiveId {
    Backpack,
    Sharpener,
    HallPass,
    Detention,
    Calculator,  // no combo
    Count
};

enum class ItemTier { Base, Combo, Ultimate };

constexpr int kWeaponCount = static_cast<int>(WeaponId::Count);
constexpr int kBaseWeaponCount = static_cast<int>(WeaponId::Hellhound);
constexpr int kPassiveCount = static_cast<int>(PassiveId::Count);
constexpr int kItemMaxLevel = 5;

// Weapons and passives share these slots. A Backpack adds one more.
constexpr int kBaseItemSlots = 5;

struct ItemInfo {
    const char* name;
    const char* blurb;                     // shown when the item is new (or for combos, always)
    const char* levelText[kItemMaxLevel];  // levelText[n-1] = what level n gives
    Color color;                           // card / HUD accent
    bool cursed;
    const char* flavor;                    // optional quote shown on the unlock banner
    const char* hint;                      // card flavor text that hints at the combo partner (never the recipe)
};

const ItemInfo& GetWeaponInfo(WeaponId id);
const ItemInfo& GetPassiveInfo(PassiveId id);
ItemTier GetWeaponTier(WeaponId id);
// Combos and ultimates are a single level; base weapons go to kItemMaxLevel.
int GetWeaponMaxLevel(WeaponId id);

// ---------------------------------------------------------------------------
// Combo recipes
// ---------------------------------------------------------------------------

// Both ingredients must be at their max level (base items: kItemMaxLevel,
// combos: their single level). Recipes are never shown to the player.
struct Ingredient {
    bool passive = false;
    int id = 0;  // WeaponId or PassiveId, cast to int
};

// Level an ingredient must reach before its recipe is ready.
int IngredientMaxLevel(const Ingredient& ing);

struct Recipe {
    WeaponId result;
    Ingredient a;  // always a weapon; the combo takes its slot
    Ingredient b;
};

const Recipe* GetRecipes(int* count);
const ItemInfo& GetIngredientInfo(const Ingredient& ing);

// ---------------------------------------------------------------------------
// Level-up cards
// ---------------------------------------------------------------------------

struct LevelUpChoice {
    enum class Kind {
        Weapon,       // new base weapon or upgrade
        Passive,      // new passive or upgrade
        Combo,        // forms a combo or ultimate (id = recipe index)
        Snack,        // filler: heal 30% HP
        ExtraCredit,  // filler: small permanent damage boost
    };
    Kind kind = Kind::Snack;
    int id = 0;         // WeaponId, PassiveId or recipe index, cast to int
    int nextLevel = 1;  // level the item will have after picking (1 = new)
};

const ItemInfo& GetChoiceInfo(const LevelUpChoice& choice);
// Flavor text hinting at a combo partner, or nullptr.
const char* GetChoiceHint(const LevelUpChoice& choice);
// Text describing what this pick does (blurb for new items, upgrade text otherwise).
const char* GetChoiceDescription(const LevelUpChoice& choice);

// Filler tuning.
constexpr float kSnackHealFraction = 0.3f;
constexpr float kExtraCreditDamage = 0.05f;  // +5% damage per pick
