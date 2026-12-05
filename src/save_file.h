#pragma once

#include "achievements.h"
#include "settings.h"

// The game's one save file (save.dat, next to the executable). It holds both
// the unlocked achievements and the Settings page options.
//
// Format: a header line, then one line per unlocked achievement key and one
// "setting.<name>=<value>" line per option. Unknown lines are ignored, so
// older and newer versions can share a file.
namespace save {

constexpr const char* kSaveFile = "save.dat";

// Missing or unreadable file: everything stays at its defaults.
void Load(AchievementStore& achievements, Settings& settings);
// Read-only folder: silently does nothing (progress just won't persist).
void Write(const AchievementStore& achievements, const Settings& settings);

}  // namespace save
