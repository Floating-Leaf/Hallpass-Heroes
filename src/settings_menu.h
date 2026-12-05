#pragma once

#include "raylib.h"
#include "settings.h"

// The Settings page: volume sliders, toggles and "Reset achievements" with an
// "Are you sure?" confirm. Reached from the main menu and the pause menu.
// It only edits a Settings value; the Game applies and saves the result.
namespace settings_menu {

enum Row {
    kMasterVolume,
    kMusicVolume,
    kSfxVolume,
    kFullscreen,
    kScreenShake,
    kDamageNumbers,
    kShowFps,
    kResetAchievements,
    kBack,
    kRowCount
};

struct State {
    int selected = 0;
    int dragging = -1;         // slider row held with the mouse, or -1
    bool confirmOpen = false;  // "Are you sure?" dialog for resetting achievements
    int confirmSelected = 0;   // 0 = No, 1 = Yes
};

enum class Action {
    None,
    Preview,            // a slider is being dragged: apply, but save on release
    Changed,            // apply and save
    ResetAchievements,  // confirmed in the dialog
    Back,
};

// Opens the page fresh (first row selected, no dialog).
void Open(State& state);
Action Update(State& state, Settings& settings);
// Draws the page contents; the caller draws the backdrop behind it.
void Draw(const State& state, const Settings& settings);

}  // namespace settings_menu
