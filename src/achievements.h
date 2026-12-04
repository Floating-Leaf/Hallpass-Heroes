#pragma once

#include <array>

#include "items.h"

// Achievement catalogue and the save file that remembers them.
// To add one: append an id before Count, add its entry in achievements.cpp
// (keep `key` unique and never rename it: it is what the save file stores),
// then call Unlock() from wherever it is earned.
enum class AchievementId {
    FirstDay,
    HonorRoll,
    GoodBoy,            // Hellhound
    PaperAirline,       // Fighter Jet
    LeadPoisoning,      // Mechanical Pencil Minigun
    DontRunWithThose,   // Running with Scissors
    CorporalMeasures,   // Principal's Yardstick
    FireTeam,           // Devil Dog Gone Wild
    AirCavalry,         // Pop Quiz Air Cav
    PermanentRecord,    // Expelled
    DetentionSurvivor,
    PerfectAttendance,
    OperationHomework,  // secret
    JungleGraduate,     // secret
    Count
};

constexpr int kAchievementCount = static_cast<int>(AchievementId::Count);

struct AchievementDef {
    const char* key;          // stable id written to the save file
    const char* name;
    const char* description;  // shown once unlocked (and while locked, unless secret)
    bool secret;
    const char* hint;         // cryptic line shown for locked secrets
};

const AchievementDef& GetAchievementDef(AchievementId id);
// Achievement for forming a combo or ultimate, or Count if there is none.
AchievementId AchievementForWeapon(WeaponId id);

// Unlock state, persisted in one small text file next to the executable.
class AchievementStore {
public:
    static constexpr const char* kSaveFile = "save.dat";

    void Load();
    // Returns true if this call unlocked it (it was locked before). Saves immediately.
    bool Unlock(AchievementId id);
    bool IsUnlocked(AchievementId id) const { return unlocked_[static_cast<int>(id)]; }
    int UnlockedCount() const;

private:
    void Save() const;
    std::array<bool, kAchievementCount> unlocked_{};
};
