#pragma once

// Player options from the Settings page. Saved in the same file as achievements.
struct Settings {
    int masterVolume = 100;  // percent, 0..100
    int musicVolume = 100;
    int sfxVolume = 100;
    bool fullscreen = false;
    bool screenShake = true;
    bool damageNumbers = true;
    bool showFps = false;

    static constexpr int kVolumeStep = 5;  // keyboard step on the sliders
};
