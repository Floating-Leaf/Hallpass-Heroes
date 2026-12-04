#include "audio.h"

#include <array>

#include "raylib.h"
#include "util.h"

namespace audio {

namespace {

// Several aliases per sound so overlapping plays don't cut each other off.
constexpr int kVoices = 4;

struct SfxSlot {
    const char* file;
    float volume;
    float minInterval;  // seconds between plays
    float pitchJitter;  // random pitch +/- this fraction
    bool loaded = false;
    Sound base{};
    std::array<Sound, kVoices> voices{};
    int nextVoice = 0;
    double lastPlayed = -1.0;
};

std::array<SfxSlot, static_cast<int>(Sfx::Count)> gSfx = {{
    {"assets/sfx/shoot.wav", 0.25f, 0.07f, 0.12f},
    {"assets/sfx/hit.wav", 0.3f, 0.08f, 0.15f},
    {"assets/sfx/enemy_death.wav", 0.4f, 0.04f, 0.15f},
    {"assets/sfx/level_up.wav", 0.6f, 0.2f, 0.0f},
    {"assets/sfx/combo.wav", 0.7f, 0.5f, 0.0f},
    {"assets/sfx/player_hurt.wav", 0.5f, 0.3f, 0.08f},
    {"assets/sfx/achievement.wav", 0.6f, 0.3f, 0.0f},
    {"assets/sfx/menu_select.wav", 0.45f, 0.03f, 0.0f},
}};

constexpr const char* kMusicFile = "assets/music/hallway_hustle.wav";
constexpr float kMusicVolume = 0.35f;

bool gReady = false;
bool gMuted = false;
bool gMusicLoaded = false;
bool gMusicPlaying = false;
Music gMusic{};

}  // namespace

void Init() {
    InitAudioDevice();
    gReady = IsAudioDeviceReady();
    if (!gReady) {
        TraceLog(LOG_WARNING, "AUDIO: no audio device, running silent");
        return;
    }
    for (SfxSlot& s : gSfx) {
        if (!FileExists(s.file)) continue;
        s.base = LoadSound(s.file);
        if (s.base.frameCount == 0) continue;
        s.loaded = true;
        for (Sound& v : s.voices) {
            v = LoadSoundAlias(s.base);
            SetSoundVolume(v, s.volume);
        }
    }
    if (FileExists(kMusicFile)) {
        gMusic = LoadMusicStream(kMusicFile);
        gMusicLoaded = gMusic.frameCount > 0;
        if (gMusicLoaded) {
            gMusic.looping = true;
            SetMusicVolume(gMusic, kMusicVolume);
        }
    }
}

void Shutdown() {
    if (!gReady) return;
    for (SfxSlot& s : gSfx) {
        if (!s.loaded) continue;
        for (Sound& v : s.voices) UnloadSoundAlias(v);
        UnloadSound(s.base);
        s.loaded = false;
    }
    if (gMusicLoaded) UnloadMusicStream(gMusic);
    gMusicLoaded = false;
    CloseAudioDevice();
    gReady = false;
}

void Update() {
    if (gMusicLoaded && gMusicPlaying) UpdateMusicStream(gMusic);
}

void Play(Sfx sfx) {
    if (!gReady || gMuted) return;
    SfxSlot& s = gSfx[static_cast<int>(sfx)];
    if (!s.loaded) return;
    double now = GetTime();
    if (s.lastPlayed >= 0.0 && now - s.lastPlayed < s.minInterval) return;
    s.lastPlayed = now;
    Sound& v = s.voices[s.nextVoice];
    s.nextVoice = (s.nextVoice + 1) % kVoices;
    SetSoundPitch(v, 1.0f + util::RandFloat(-s.pitchJitter, s.pitchJitter));
    PlaySound(v);
}

void PlayMusic() {
    if (!gMusicLoaded) return;
    if (gMusicPlaying) return;
    PlayMusicStream(gMusic);
    gMusicPlaying = true;
}

void ToggleMute() {
    gMuted = !gMuted;
    if (gReady) SetMasterVolume(gMuted ? 0.0f : 1.0f);
}

bool IsMuted() { return gMuted; }

}  // namespace audio
