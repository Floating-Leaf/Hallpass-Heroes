#include "save_file.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace save {

namespace {

constexpr const char* kHeader = "HALLPASS_HEROES_SAVE 2";
constexpr const char* kSettingPrefix = "setting.";

struct IntOption {
    const char* name;
    int Settings::*field;
};
struct BoolOption {
    const char* name;
    bool Settings::*field;
};

const IntOption kIntOptions[] = {
    {"master_volume", &Settings::masterVolume},
    {"music_volume", &Settings::musicVolume},
    {"sfx_volume", &Settings::sfxVolume},
};
const BoolOption kBoolOptions[] = {
    {"fullscreen", &Settings::fullscreen},
    {"screen_shake", &Settings::screenShake},
    {"damage_numbers", &Settings::damageNumbers},
    {"show_fps", &Settings::showFps},
};

void ReadSetting(const char* nameValue, Settings& settings) {
    const char* eq = std::strchr(nameValue, '=');
    if (!eq) return;
    const size_t nameLen = static_cast<size_t>(eq - nameValue);
    const int value = std::atoi(eq + 1);
    for (const IntOption& o : kIntOptions) {
        if (std::strlen(o.name) == nameLen && std::strncmp(nameValue, o.name, nameLen) == 0) {
            settings.*o.field = value < 0 ? 0 : (value > 100 ? 100 : value);
        }
    }
    for (const BoolOption& o : kBoolOptions) {
        if (std::strlen(o.name) == nameLen && std::strncmp(nameValue, o.name, nameLen) == 0) {
            settings.*o.field = value != 0;
        }
    }
}

}  // namespace

void Load(AchievementStore& achievements, Settings& settings) {
    achievements.ResetAll();
    settings = Settings{};
    std::FILE* f = std::fopen(kSaveFile, "r");
    if (!f) return;
    const size_t prefixLen = std::strlen(kSettingPrefix);
    char line[128];
    while (std::fgets(line, sizeof(line), f)) {
        line[std::strcspn(line, "\r\n")] = '\0';
        if (std::strncmp(line, kSettingPrefix, prefixLen) == 0) {
            ReadSetting(line + prefixLen, settings);
        } else {
            achievements.UnlockByKey(line);
        }
    }
    std::fclose(f);
}

void Write(const AchievementStore& achievements, const Settings& settings) {
    std::FILE* f = std::fopen(kSaveFile, "w");
    if (!f) return;
    std::fprintf(f, "%s\n", kHeader);
    for (int i = 0; i < kAchievementCount; ++i) {
        const AchievementId id = static_cast<AchievementId>(i);
        if (achievements.IsUnlocked(id)) std::fprintf(f, "%s\n", GetAchievementDef(id).key);
    }
    for (const IntOption& o : kIntOptions) std::fprintf(f, "%s%s=%d\n", kSettingPrefix, o.name, settings.*o.field);
    for (const BoolOption& o : kBoolOptions) {
        std::fprintf(f, "%s%s=%d\n", kSettingPrefix, o.name, settings.*o.field ? 1 : 0);
    }
    std::fclose(f);
}

}  // namespace save
