#include "audio.h"
#include "config.h"
#include "game.h"
#include "raylib.h"

int main() {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(cfg::kScreenWidth, cfg::kScreenHeight, cfg::kWindowTitle);
    SetTargetFPS(cfg::kTargetFps);
    SetExitKey(KEY_NULL);  // Esc pauses instead of closing the window

    // Run relative to the executable so assets/ is found no matter where it is launched from.
    ChangeDirectory(GetApplicationDirectory());

    audio::Init();  // missing device or files are fine: the game just runs silent
    audio::PlayMusic();

    {
        Game game;
        while (!WindowShouldClose() && !game.quitRequested) {
            float dt = GetFrameTime();
            if (dt > cfg::kMaxFrameTime) dt = cfg::kMaxFrameTime;
            audio::Update();
            game.Update(dt);
            game.Draw();
        }
    }

    audio::Shutdown();
    CloseWindow();
    return 0;
}
