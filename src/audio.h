#pragma once

// Sound effects and music. Everything is optional: if the audio device or a
// file in assets/ is missing, the matching call silently does nothing.
namespace audio {

enum class Sfx {
    Shoot,
    Hit,
    EnemyDeath,
    LevelUp,
    Combo,
    PlayerHurt,
    Achievement,
    MenuSelect,
    Count
};

// Call after InitWindow / before CloseWindow.
void Init();
void Shutdown();
// Keeps the music stream fed; call once per frame.
void Update();

// Plays a sound. Rapid repeats of the same sound are throttled so a big
// swarm does not turn into noise.
void Play(Sfx sfx);

enum class Track {
    Hallway,  // "Hallway Hustle": menus and the normal run
    Jungle,   // "Swamp Stomp": the secret stage
    Count
};

// Starts the background loop (keeps playing through menus and runs).
void PlayMusic();
// Switches the background loop. If the new track's file is missing, the
// current one simply keeps playing.
void SetTrack(Track track);

void ToggleMute();
bool IsMuted();

}  // namespace audio
