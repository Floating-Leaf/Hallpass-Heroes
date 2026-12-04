#include "items.h"

namespace {

// Keep levelText in sync with each weapon's OnLevelUp in weapon.cpp.
const ItemInfo kWeaponInfo[] = {
    {"Paper Plane",
     "Flies straight where you face, piercing every enemy.",
     {"", "+damage, +1 plane", "+damage, bigger planes", "+damage, faster cooldown", "+damage, +1 plane"},
     {120, 190, 250, 255},
     false, nullptr, "Folds nicely... but it never gets anywhere without a little hardware."},
    {"Stapler",
     "Bursts of staples in a short cone where you move.",
     {"", "+damage, +2 staples", "+damage, faster cooldown", "+damage, longer range", "+damage, +3 staples"},
     {170, 170, 190, 255},
     false, nullptr, "Jams sometimes. Works better with something that flies."},
    {"Dog",
     "A good boy who bites the nearest enemy. Heals you on kills.",
     {"", "+damage, runs faster", "+damage, bites faster", "+damage, bigger bites", "+damage, +1 dog"},
     {190, 140, 90, 255},
     false, nullptr, "A good boy... but he's always staring at your lighter."},
    {"Lighter",
     "Flame aura that burns nearby enemies over time.",
     {"", "+damage, bigger aura", "+damage, burns faster", "+damage, bigger aura", "+damage, hotter burn"},
     {250, 130, 50, 255},
     false, nullptr, "Something furry keeps sniffing at it."},
    {"Pencil",
     "Thrown at the nearest enemy like a dart.",
     {"", "+damage, +1 pencil", "+damage, faster cooldown", "+damage, faster pencils", "+damage, +1 pencil"},
     {250, 200, 40, 255},
     false, nullptr, "Getting a little dull. Needs a good sharpening."},
    {"Ruler",
     "Wide melee swipe in front with heavy knockback.",
     {"", "+damage, wider reach", "+damage, faster cooldown", "+damage, more knockback", "+damage, also swipes behind"},
     {120, 200, 140, 255},
     false, nullptr, "Teachers love this thing. Especially in detention."},
    {"Scissors",
     "Blades orbit you and cut on contact.",
     {"", "+damage, +1 blade", "+damage, spin faster", "+damage, bigger orbit", "+damage, +1 blade"},
     {220, 90, 110, 255},
     false, nullptr, "Never run with these. Especially not in the hallway."},
    {"Glue Stick",
     "Drops sticky puddles that slow enemies and wear them down.",
     {"", "+damage, bigger puddles", "+damage, +1 puddle", "+damage, stickier and longer lasting",
      "+damage, +1 puddle"},
     {235, 225, 160, 255},
     false, nullptr, "Holds any project together. Every top student keeps one handy."},
    {"Highlighter",
     "Marks nearby enemies. Marked enemies take +25% damage from everything.",
     {"", "+damage, +1 mark", "+damage, marked enemies take +10% more", "+damage, marks faster and farther",
      "+damage, +2 marks"},
     {240, 250, 90, 255},
     false, nullptr, "Makes the important stuff impossible to miss. A study essential."},
    // --- Combos ---
    {"Hellhound",
     "Dogs breathe fire: flamethrower bites that torch enemies and leave burning trails.",
     {"", "", "", "", ""},
     {235, 80, 40, 255},
     false, "Good boy. Hot boy.", "Packs light. Could carry a lot more with a bigger bag."},
    {"Fighter Jet",
     "Jets circle the screen, strafing everything with staples.",
     {"", "", "", "", ""},
     {110, 160, 240, 255},
     false, "Tray tables up. Staples out.", "Runs dry fast. Needs something that never stops clicking."},
    {"Mechanical Pencil Minigun",
     "A constant stream of lead at the nearest enemies.",
     {"", "", "", "", ""},
     {255, 215, 60, 255},
     false, "Click click click click click.", "Could really use some air support."},
    {"Running with Scissors",
     "Dashing flings blades in a spiral and leaves a slicing trail.",
     {"", "", "", "", ""},
     {240, 80, 120, 255},
     false, "Exactly what they told you not to do.", "Heading straight for the principal's office."},
    {"Principal's Yardstick",
     "Giant screen-wide sweeps. Extra Detention spawns drop bonus XP.",
     {"", "", "", "", ""},
     {170, 230, 120, 255},
     false, "Somebody's going to the office.", "Somebody's running with scissors in the hall."},
    // --- Ultimates ---
    {"Devil Dog Gone Wild",
     "A 3-dog fire team in helmets advances in formation with flamethrowers. Kills explode in chaining fireballs.",
     {"", "", "", "", ""},
     {255, 60, 30, 255},
     false, "I love the smell of burnt homework in the morning.", nullptr},
    {"Pop Quiz Air Cav",
     "Helicopters fly over on strafing and bombing runs, dropping rows of exploding pencils. The minigun keeps firing.",
     {"", "", "", "", ""},
     {120, 200, 255, 255},
     false, "Pencils down. Rotors up.", nullptr},
    {"Expelled",
     "Every dash is a screen-clearing charge. Elites you hit are deleted.",
     {"", "", "", "", ""},
     {255, 90, 200, 255},
     false, "And don't come back.", nullptr},
};
static_assert(sizeof(kWeaponInfo) / sizeof(kWeaponInfo[0]) == kWeaponCount, "Every weapon needs ItemInfo");

// Keep levelText in sync with the passive effects in game.cpp.
const ItemInfo kPassiveInfo[] = {
    {"Backpack",
     "+30% pickup radius and +1 item slot.",
     {"", "+30% pickup radius", "+30% pickup radius", "+30% pickup radius", "+30% pickup radius"},
     {200, 90, 50, 255},
     false, nullptr, "Big enough to carry a whole fire team's gear."},
    {"Sharpener",
     "+10% attack speed for all weapons.",
     {"", "+10% attack speed", "+10% attack speed", "+10% attack speed", "+10% attack speed"},
     {150, 210, 230, 255},
     false, nullptr, "Pencils can't stop talking about it."},
    {"Hall Pass",
     "Space to dash with brief invincibility.",
     {"", "Shorter dash cooldown", "Shorter dash cooldown", "Shorter dash cooldown", "Shorter dash cooldown"},
     {120, 220, 120, 255},
     false, nullptr, "Lets you run in the halls. Just don't carry anything sharp."},
    {"Detention",
     "CURSED: +30% damage, +50% enemy spawns, -15% move speed.",
     {"", "+10% damage, +10% spawns", "+10% damage, +10% spawns", "+10% damage, +10% spawns",
      "+10% damage, +10% spawns"},
     {200, 60, 200, 255},
     true, nullptr, "The principal is waiting, ruler in hand."},
    {"Calculator",
     "5% chance for any hit to crit for double damage.",
     {"", "+5% crit chance", "+5% crit chance", "+5% crit chance", "+5% crit chance"},
     {150, 160, 180, 255},
     false, nullptr, "Shows its work and never gets the wrong answer. Approved for every test."},
};
static_assert(sizeof(kPassiveInfo) / sizeof(kPassiveInfo[0]) == kPassiveCount, "Every passive needs ItemInfo");

const ItemInfo kSnackInfo{"Snack Break", "Restore 30% of your max HP.", {"", "", "", "", ""},
                          {240, 170, 200, 255}, false, nullptr, nullptr};
const ItemInfo kExtraCreditInfo{"Extra Credit", "+5% damage for all weapons, for the rest of the run.",
                                {"", "", "", "", ""}, {255, 200, 90, 255}, false, nullptr, nullptr};

constexpr int W(WeaponId id) { return static_cast<int>(id); }
constexpr int P(PassiveId id) { return static_cast<int>(id); }

// Ingredient `a` is always the weapon whose slot the result takes over.
// Every ingredient must be at max level (see IngredientMaxLevel).
const Recipe kRecipes[] = {
    // Combos: two maxed base items.
    {WeaponId::Hellhound, {false, W(WeaponId::Dog)}, {false, W(WeaponId::Lighter)}},
    {WeaponId::FighterJet, {false, W(WeaponId::PaperPlane)}, {false, W(WeaponId::Stapler)}},
    {WeaponId::MechPencil, {false, W(WeaponId::Pencil)}, {true, P(PassiveId::Sharpener)}},
    {WeaponId::RunningScissors, {false, W(WeaponId::Scissors)}, {true, P(PassiveId::HallPass)}},
    {WeaponId::Yardstick, {false, W(WeaponId::Ruler)}, {true, P(PassiveId::Detention)}},
    // Ultimates: a combo plus a maxed item or a second combo.
    {WeaponId::DevilDog, {false, W(WeaponId::Hellhound)}, {true, P(PassiveId::Backpack)}},
    {WeaponId::AirCav, {false, W(WeaponId::FighterJet)}, {false, W(WeaponId::MechPencil)}},
    {WeaponId::Expelled, {false, W(WeaponId::RunningScissors)}, {false, W(WeaponId::Yardstick)}},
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

int IngredientMaxLevel(const Ingredient& ing) {
    return ing.passive ? kItemMaxLevel : GetWeaponMaxLevel(static_cast<WeaponId>(ing.id));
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

const char* GetChoiceHint(const LevelUpChoice& choice) {
    if (choice.kind == LevelUpChoice::Kind::Snack || choice.kind == LevelUpChoice::Kind::ExtraCredit) return nullptr;
    return GetChoiceInfo(choice).hint;
}

const char* GetChoiceDescription(const LevelUpChoice& choice) {
    const ItemInfo& info = GetChoiceInfo(choice);
    if (choice.kind != LevelUpChoice::Kind::Weapon && choice.kind != LevelUpChoice::Kind::Passive) return info.blurb;
    if (choice.nextLevel <= 1) return info.blurb;
    return info.levelText[choice.nextLevel - 1];
}
