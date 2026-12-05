#include "achievements.h"

#include <cstring>

namespace {

const AchievementDef kDefs[kAchievementCount] = {
    {"first_day", "First Day", "Finish your first run.", false, nullptr},
    {"honor_roll", "Honor Roll", "Beat the Final Exam.", false, nullptr},
    {"good_boy", "Good Boy", "Form Hellhound.", false, nullptr},
    {"paper_airline", "Paper Airline", "Form Fighter Jet.", false, nullptr},
    {"lead_poisoning", "Lead Poisoning", "Form the Mechanical Pencil Minigun.", false, nullptr},
    {"dont_run", "Don't Run With Those", "Form Running with Scissors.", false, nullptr},
    {"corporal_measures", "Corporal Measures", "Form Principal's Yardstick.", false, nullptr},
    {"fire_team", "Fire Team", "Form Devil Dog Gone Wild.", false, nullptr},
    {"air_cavalry", "Air Cavalry", "Form Pop Quiz Air Cav.", false, nullptr},
    {"permanent_record", "Permanent Record", "Form Expelled.", false, nullptr},
    {"detention_survivor", "Detention Survivor", "Win a run with Detention equipped.", false, nullptr},
    {"perfect_attendance", "Perfect Attendance", "Win a run without using a skip.", false, nullptr},
    {"operation_homework", "Operation Homework", "Reach the secret stage.", true,
     "Some say the semester doesn't end at the final..."},
    {"jungle_graduate", "Jungle Graduate", "Beat The Final Exam: Jungle Ops.", true,
     "Graduation is greener on the other side."},
};

}  // namespace

const AchievementDef& GetAchievementDef(AchievementId id) { return kDefs[static_cast<int>(id)]; }

AchievementId AchievementForWeapon(WeaponId id) {
    switch (id) {
        case WeaponId::Hellhound: return AchievementId::GoodBoy;
        case WeaponId::FighterJet: return AchievementId::PaperAirline;
        case WeaponId::MechPencil: return AchievementId::LeadPoisoning;
        case WeaponId::RunningScissors: return AchievementId::DontRunWithThose;
        case WeaponId::Yardstick: return AchievementId::CorporalMeasures;
        case WeaponId::DevilDog: return AchievementId::FireTeam;
        case WeaponId::AirCav: return AchievementId::AirCavalry;
        case WeaponId::Expelled: return AchievementId::PermanentRecord;
        default: return AchievementId::Count;
    }
}

void AchievementStore::UnlockByKey(const char* key) {
    for (int i = 0; i < kAchievementCount; ++i) {
        if (std::strcmp(key, kDefs[i].key) == 0) unlocked_[i] = true;
    }
}

bool AchievementStore::Unlock(AchievementId id) {
    int i = static_cast<int>(id);
    if (i < 0 || i >= kAchievementCount || unlocked_[i]) return false;
    unlocked_[i] = true;
    return true;
}

int AchievementStore::UnlockedCount() const {
    int n = 0;
    for (bool u : unlocked_) n += u ? 1 : 0;
    return n;
}
