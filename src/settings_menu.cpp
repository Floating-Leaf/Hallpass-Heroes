#include "settings_menu.h"

#include <cstdio>

#include "audio.h"
#include "config.h"
#include "render.h"
#include "ui.h"
#include "util.h"

namespace settings_menu {

namespace {

constexpr Color kText{240, 240, 245, 255};
constexpr Color kGold{250, 210, 80, 255};
constexpr Color kDim{150, 150, 165, 255};
constexpr float kCx = cfg::kScreenWidth * 0.5f;

constexpr float kRowWidth = 640.0f;
constexpr float kRowHeight = 46.0f;
constexpr float kRowGap = 10.0f;
constexpr float kTop = 130.0f;
constexpr float kControlX = kCx + 10.0f;  // sliders and toggles start here
constexpr float kSliderWidth = 220.0f;

const char* const kLabels[kRowCount] = {
    "Master volume", "Music volume",  "SFX volume",         "Fullscreen", "Screen shake",
    "Damage numbers", "Show FPS",     "Reset achievements", "Back",
};

bool IsSlider(int row) { return row == kMasterVolume || row == kMusicVolume || row == kSfxVolume; }
bool IsToggle(int row) { return row >= kFullscreen && row <= kShowFps; }

Rectangle RowRect(int row) {
    float y = kTop + row * (kRowHeight + kRowGap);
    if (row == kBack) y += 14.0f;  // a little apart from the options
    return {kCx - kRowWidth * 0.5f, y, kRowWidth, kRowHeight};
}

Rectangle SliderRect(int row) {
    Rectangle r = RowRect(row);
    return {kControlX, r.y + r.height * 0.5f - 7.0f, kSliderWidth, 14.0f};
}

Rectangle ToggleRect(int row) {
    Rectangle r = RowRect(row);
    return {kControlX, r.y + 8.0f, 110.0f, r.height - 16.0f};
}

Rectangle DialogRect() { return {kCx - 280.0f, 250.0f, 560.0f, 220.0f}; }
Rectangle ConfirmButton(int index) {  // 0 = No, 1 = Yes
    Rectangle d = DialogRect();
    return {d.x + 40.0f + index * 260.0f, d.y + d.height - 76.0f, 220.0f, 52.0f};
}

int* VolumeField(Settings& s, int row) {
    switch (row) {
        case kMasterVolume: return &s.masterVolume;
        case kMusicVolume: return &s.musicVolume;
        case kSfxVolume: return &s.sfxVolume;
        default: return nullptr;
    }
}

int VolumeValue(const Settings& s, int row) {
    switch (row) {
        case kMasterVolume: return s.masterVolume;
        case kMusicVolume: return s.musicVolume;
        case kSfxVolume: return s.sfxVolume;
        default: return 0;
    }
}

bool* ToggleField(Settings& s, int row) {
    switch (row) {
        case kFullscreen: return &s.fullscreen;
        case kScreenShake: return &s.screenShake;
        case kDamageNumbers: return &s.damageNumbers;
        case kShowFps: return &s.showFps;
        default: return nullptr;
    }
}

bool ToggleValue(const Settings& s, int row) {
    switch (row) {
        case kFullscreen: return s.fullscreen;
        case kScreenShake: return s.screenShake;
        case kDamageNumbers: return s.damageNumbers;
        case kShowFps: return s.showFps;
        default: return false;
    }
}

bool KeyPressedOrRepeat(int key) { return IsKeyPressed(key) || IsKeyPressedRepeat(key); }

Action UpdateConfirm(State& state) {
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        audio::Play(audio::Sfx::MenuSelect);
        state.confirmOpen = false;
        return Action::None;
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) ||
        IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        state.confirmSelected = 1 - state.confirmSelected;
        audio::Play(audio::Sfx::MenuSelect);
    }
    int activated = -1;
    const Vector2 mouse = GetMousePosition();
    for (int i = 0; i < 2; ++i) {
        if (!CheckCollisionPointRec(mouse, ConfirmButton(i))) continue;
        if (GetMouseDelta().x != 0.0f || GetMouseDelta().y != 0.0f) state.confirmSelected = i;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) activated = i;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE)) {
        activated = state.confirmSelected;
    }
    if (activated < 0) return Action::None;
    audio::Play(audio::Sfx::MenuSelect);
    state.confirmOpen = false;
    return activated == 1 ? Action::ResetAchievements : Action::None;
}

}  // namespace

void Open(State& state) { state = State{}; }

Action Update(State& state, Settings& settings) {
    if (state.confirmOpen) return UpdateConfirm(state);

    const Vector2 mouse = GetMousePosition();

    // Dragging a volume slider with the mouse.
    if (state.dragging >= 0) {
        int* value = VolumeField(settings, state.dragging);
        const Rectangle track = SliderRect(state.dragging);
        const int next = static_cast<int>(Clamp((mouse.x - track.x) / track.width, 0.0f, 1.0f) * 100.0f + 0.5f);
        const bool changed = next != *value;
        *value = next;
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            state.dragging = -1;
            audio::Play(audio::Sfx::MenuSelect);  // lets you hear the new SFX level
            return Action::Changed;
        }
        return changed ? Action::Preview : Action::None;
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        audio::Play(audio::Sfx::MenuSelect);
        return Action::Back;
    }

    const int before = state.selected;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) state.selected = (state.selected + kRowCount - 1) % kRowCount;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) state.selected = (state.selected + 1) % kRowCount;

    int activated = -1;  // row clicked or confirmed with Enter
    const bool mouseMoved = GetMouseDelta().x != 0.0f || GetMouseDelta().y != 0.0f;
    for (int row = 0; row < kRowCount; ++row) {
        if (!CheckCollisionPointRec(mouse, RowRect(row))) continue;
        if (mouseMoved) state.selected = row;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            state.selected = row;
            if (IsSlider(row)) {
                // Click anywhere near the track to grab it.
                Rectangle grab = SliderRect(row);
                grab.x -= 12.0f;
                grab.width += 24.0f;
                grab.y -= 12.0f;
                grab.height += 24.0f;
                if (CheckCollisionPointRec(mouse, grab)) state.dragging = row;
            } else {
                activated = row;
            }
        }
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE)) activated = state.selected;
    if (state.selected != before) audio::Play(audio::Sfx::MenuSelect);
    if (state.dragging >= 0) return Action::None;  // handled from next frame

    const int row = state.selected;
    // Left / right adjusts the highlighted slider or flips the toggle.
    const bool left = KeyPressedOrRepeat(KEY_LEFT) || KeyPressedOrRepeat(KEY_A);
    const bool right = KeyPressedOrRepeat(KEY_RIGHT) || KeyPressedOrRepeat(KEY_D);
    if (IsSlider(row) && (left || right)) {
        int* value = VolumeField(settings, row);
        const int next = static_cast<int>(Clamp(static_cast<float>(*value + (right ? 1 : -1) * Settings::kVolumeStep),
                                                0.0f, 100.0f));
        if (next == *value) return Action::None;
        *value = next;
        audio::Play(audio::Sfx::MenuSelect);
        return Action::Changed;
    }
    if (IsToggle(row) && (left || right || activated == row)) {
        bool* value = ToggleField(settings, row);
        *value = !*value;
        audio::Play(audio::Sfx::MenuSelect);
        return Action::Changed;
    }
    if (activated == kResetAchievements) {
        audio::Play(audio::Sfx::MenuSelect);
        state.confirmOpen = true;
        state.confirmSelected = 0;  // default to "No"
        return Action::None;
    }
    if (activated == kBack) {
        audio::Play(audio::Sfx::MenuSelect);
        return Action::Back;
    }
    return Action::None;
}

void Draw(const State& state, const Settings& settings) {
    render::DrawTextCentered("SETTINGS", {kCx + 4, 74.0f + 4}, 56, Color{20, 15, 30, 200});
    render::DrawTextCentered("SETTINGS", {kCx, 74.0f}, 56, kGold);

    char buf[32];
    for (int row = 0; row < kRowCount; ++row) {
        const Rectangle r = RowRect(row);
        const bool selected = state.selected == row && !state.confirmOpen;
        if (row == kBack) {
            ui::DrawButton({kCx - 130.0f, r.y, 260.0f, r.height}, kLabels[row], selected);
            continue;
        }
        DrawRectangleRec(r, selected ? Color{50, 46, 30, 235} : Color{24, 24, 34, 225});
        DrawRectangleLinesEx(r, selected ? 3.0f : 2.0f, selected ? kGold : Color{70, 70, 85, 255});

        if (row == kResetAchievements) {
            render::DrawTextCentered(kLabels[row], {kCx, r.y + r.height * 0.5f}, 22, Color{240, 110, 100, 255});
            continue;
        }
        DrawText(kLabels[row], static_cast<int>(r.x + 22.0f), static_cast<int>(r.y + r.height * 0.5f - 11.0f), 22,
                 kText);

        if (IsSlider(row)) {
            const int value = VolumeValue(settings, row);
            const Rectangle track = SliderRect(row);
            DrawRectangleRec(track, Color{40, 40, 52, 255});
            DrawRectangleRec({track.x, track.y, track.width * value / 100.0f, track.height}, kGold);
            DrawRectangleLinesEx(track, 2.0f, Color{15, 15, 20, 255});
            const Vector2 knob{track.x + track.width * value / 100.0f, track.y + track.height * 0.5f};
            DrawCircleV(knob, 11.0f, state.dragging == row ? kGold : kText);
            DrawCircleLinesV(knob, 11.0f, Color{15, 15, 20, 255});
            std::snprintf(buf, sizeof(buf), "%d%%", value);
            DrawText(buf, static_cast<int>(track.x + track.width + 24.0f), static_cast<int>(r.y + r.height * 0.5f - 11.0f),
                     22, kText);
        } else if (IsToggle(row)) {
            const bool on = ToggleValue(settings, row);
            const Rectangle t = ToggleRect(row);
            DrawRectangleRec(t, on ? Color{70, 170, 80, 255} : Color{70, 70, 82, 255});
            DrawRectangleLinesEx(t, 2.0f, Color{15, 15, 20, 255});
            render::DrawTextCentered(on ? "ON" : "OFF", {t.x + t.width * 0.5f, t.y + t.height * 0.5f}, 20, kText);
        }
    }

    render::DrawTextCentered("Up/Down: choose     Left/Right: adjust     Enter: toggle     Esc: back",
                             {kCx, cfg::kScreenHeight - 30.0f}, 18, kDim);

    if (state.confirmOpen) {
        ui::DimScreen(160);
        const Rectangle d = DialogRect();
        DrawRectangleRec(d, Color{26, 22, 32, 250});
        DrawRectangleLinesEx(d, 3.0f, Color{240, 110, 100, 255});
        render::DrawTextCentered("Are you sure?", {kCx, d.y + 42.0f}, 36, kText);
        render::DrawTextCentered("Every achievement will be locked again.", {kCx, d.y + 90.0f}, 20, kDim);
        ui::DrawButton(ConfirmButton(0), "No", state.confirmSelected == 0);
        ui::DrawButton(ConfirmButton(1), "Yes, reset", state.confirmSelected == 1);
    }
}

}  // namespace settings_menu
