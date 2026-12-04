# Hallpass Heroes

A homework-themed horde survival roguelike made with C++17 and [raylib](https://www.raylib.com/).
You are a student swarmed by homework. Move around, your weapons fire on their own, survive.

## Controls

| Key | Action |
| --- | --- |
| WASD / Arrow keys | Move |
| Space | Hall Pass dash (once owned) |
| Esc | Pause / resume |
| 1 / 2 / 3, arrows + Enter, or mouse | Pick a level-up card |
| Enter | Restart after Game Over / Victory |

## How to play

Enemies drop gold stars. Walk near them to pull them in and gain XP. Each level
up pauses the game and offers 3 cards: a new item, an upgrade to something you
own, or a combo that is ready.

You have **5 item slots** shared by weapons and passives (a Backpack adds a 6th).
Every item maxes at level 5. Once your slots are full, level-ups only offer
upgrades to what you own and ready combos. If everything you own is maxed, you
get filler rewards instead: **Snack Break** (heal 30% HP) or **Extra Credit**
(+5% damage for the rest of the run).

The XP curve is tuned so a typical build finishes maxing out around the 10:00
boss fight rather than before it.

**Weapons:** Paper Plane, Stapler, Dog, Lighter, Pencil, Ruler, Scissors.
**Passives:** Backpack, Sharpener, Hall Pass (dash), Detention (cursed).

### Combos and ultimates

When a combo's requirements are met, your next level-up offers it (combo cards
glow and always show up first). Picking it merges the ingredients into **one
slot**, freeing the other. A passive that gets merged keeps its effect without
taking a slot. Every level-up card shows which combo that item feeds into, with
each ingredient's progress, and flags when the pick will make a combo ready.

| Combo | Recipe | What it does |
| --- | --- | --- |
| Hellhound | Dog (Lv 5) + Lighter | Fire-breathing hounds that torch enemies and leave burning trails |
| Fighter Jet | Paper Plane (Lv 5) + Stapler | Jets circle the screen strafing enemies with staples |
| Mechanical Pencil Minigun | Pencil (Lv 5) + Sharpener | Constant stream of lead at the nearest enemies |
| Running with Scissors | Scissors (Lv 5) + Hall Pass | Every dash flings blades in a spiral and leaves a slicing trail |
| Principal's Yardstick | Ruler (Lv 5) + Detention | Giant screen-wide sweeps; Detention's extra spawns (purple corner) drop bonus XP |

| Ultimate | Recipe | What it does |
| --- | --- | --- |
| Devil Dog Gone Wild | Hellhound + Backpack (Lv 5) | A berserk flamethrower dog charges across the screen; kills explode in chaining fireballs |
| Pop Quiz Air Raid | Fighter Jet + Mechanical Pencil Minigun | Bombing runs drop rows of exploding pencils; jets and minigun keep firing |
| Expelled | Running with Scissors + Principal's Yardstick | Every dash is a screen-clearing charge; elites hit are deleted |

A banner announces each combo or ultimate when it unlocks.

### The homework

| Enemy | Arrives | Notes |
| --- | --- | --- |
| Worksheet | 0:00 | Basic and slow |
| Pop Quiz | 1:00 | Fast, fragile, comes in packs |
| Essay | 3:00 | Splits into 3 Pages when killed |
| Group Project (elite) | 4:00, then every 2 min | Summons Worksheets, drops a chest worth a free level-up |
| Textbook | 5:00 | Slow tank that shoves you back |
| **The Final Exam** (boss) | 10:00 | Paper rings, spirals and aimed fans; summons Pop Quizzes. Beat it to win |

Spawn rate, wave size and enemy HP step up every minute. Arrows at the
screen edge point to off-screen chests, elites and the boss.

## Building on Windows

Raylib is downloaded automatically by CMake the first time you configure, so you
do not need to install it yourself. You need an internet connection for that first build.

### Option A: Visual Studio 2022 (recommended)

1. Install [Visual Studio 2022](https://visualstudio.microsoft.com/) with the
   **Desktop development with C++** workload. This includes CMake.
2. Open **x64 Native Tools Command Prompt for VS 2022**, `cd` into this folder and run:

   ```bat
   cmake -B build
   cmake --build build --config Release
   build\Release\HallpassHeroes.exe
   ```

You can also open the folder directly in Visual Studio (File > Open > Folder),
pick `HallpassHeroes.exe` as the startup item and press F5.

### Option B: MinGW-w64

1. Install [CMake](https://cmake.org/download/) and a MinGW-w64 toolchain
   (for example via [MSYS2](https://www.msys2.org/): `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake`).
2. From a terminal where `gcc` and `cmake` are on the PATH:

   ```bat
   cmake -B build -G "MinGW Makefiles"
   cmake --build build
   build\HallpassHeroes.exe
   ```

## Building on Linux / macOS

```bash
cmake -B build
cmake --build build -j
./build/HallpassHeroes
```

On Linux you need the X11/OpenGL dev packages raylib uses, e.g. on Ubuntu:
`sudo apt install libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev`.

## Assets

Sounds and music go in `assets/`. The folder is copied next to the executable on
every build. Missing files are skipped, so the game runs without them.

## Code layout

| File | Purpose |
| --- | --- |
| `src/main.cpp` | Window setup and main loop |
| `src/game.*` | Game state, update order, shared queries (nearest enemy, damage) |
| `src/player.*` | Player movement, HP, knockback |
| `src/enemy.*` | Enemy types, boss/elite behaviour, crowd separation, contact damage |
| `src/spawner.*` | Off-screen spawning, unlock schedule, difficulty ramp, boss timing |
| `src/weapon.*` | Weapon base class and the 7 base weapons |
| `src/combo_weapon.*` | The 5 combos and 3 ultimates |
| `src/items.*` | Item catalogue: names, descriptions, level-up text, combo recipes |
| `src/effect.*` | Short visual effects (explosions, shockwaves) |
| `src/pickup.*` | Gold star (XP) drops, magnet pickup, elite chests |
| `src/projectile.*` | Player projectiles and the boss's paper bullets |
| `src/render.*` | All world drawing (swap shapes for sprites here) |
| `src/ui.*` | HUD and overlay screens |
| `src/config.h` | Screen, map and global constants |

## Progress

- [x] Stage 1: window, player movement, camera, Worksheet enemy, Pencil weapon, HP, game over
- [x] Stage 2: XP, leveling, level-up picker, all weapons and passives
- [x] Stage 3: all enemy types, spawn ramping, boss, win screen
- [x] Stage 4: combos and ultimates, shared item slots, filler rewards, slower XP curve
- [ ] Stage 5: title/pause/stats screens, sound, visual polish
- [ ] Stage 6: balance pass
