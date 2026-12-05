# Hallpass Heroes

A homework-themed horde survival roguelike made with C++17 and [raylib](https://www.raylib.com/).
You are a student swarmed by homework. Move around, your weapons fire on their own, survive.

## Controls

| Key | Action |
| --- | --- |
| WASD / Arrow keys | Move |
| Space | Hall Pass dash (once owned) |
| Esc | Pause / resume (back out of menus) |
| M | Mute / unmute sound |
| 1 / 2 / 3, arrows + Enter, or mouse | Pick a level-up card |
| X (or click Skip) | Skip a level-up (3 per run, gives nothing) |
| R (or click Re-roll) | Spend a stored re-roll for 3 new cards |
| Arrows / WASD + Enter, or mouse | Navigate menus |
| Up / Down, Left / Right, Enter, or mouse | Settings page: pick a row, adjust a slider or flip a toggle |

## Menus, settings and achievements

The main menu has **Start**, **Achievements**, **Settings** and **Quit**. Pausing
(Esc) shows the run's stats so far with **Resume**, **Settings**, **Restart Run**
and **Main Menu**. The Game Over and Victory screens show final stats with
**Play Again** and **Main Menu**.

### Settings

Reachable from the main menu and the pause menu:

| Option | What it does |
| --- | --- |
| Master / Music / SFX volume | Sliders from 0 to 100% (drag with the mouse or use Left / Right in 5% steps) |
| Fullscreen | Switches between a 1280x720 window and fullscreen |
| Screen shake | Turns camera shake on or off |
| Damage numbers | Turns the floating damage numbers on or off |
| Show FPS | Shows the frame rate in the top-left corner |
| Reset achievements | Locks every achievement again, after an "Are you sure?" confirm |

Every change is saved right away.

Achievements are listed on a grid: locked ones are greyed out, and **secret**
ones show only `???` with a cryptic hint until you earn them. A toast pops up
in the top-right corner when you unlock one.

Achievements and settings are saved to **`save.dat` next to the executable**.
It is the only file the game writes. Use **Settings > Reset achievements** to
start over (or delete the file to reset settings too). To add a new
achievement, append it to `AchievementId` in `src/achievements.h`, give it an
entry in `src/achievements.cpp`, and call `UnlockAchievement()` where it is earned.

## How to play

Enemies drop gold stars. Walk near them to pull them in and gain XP. Each level
up pauses the game and offers 3 cards: a new item, an upgrade to something you
own, or a combo that is ready.

You have **5 item slots** shared by weapons and passives (a Backpack adds a 6th).
Every item maxes at level 5. Once your slots are full, level-ups only offer
upgrades to what you own and ready combos. If everything you own is maxed, you
get filler rewards instead: **Snack Break** (heal 30% HP) or **Extra Credit**
(+5% damage for the rest of the run).

Every level-up screen has two extra buttons:

- **Skip**: you get 3 per run. Skipping gives nothing; losing the level is the penalty.
- **Re-roll**: re-rolls are a rare drop (a spinning white die). A typical run
  finds only about 2 to 4; Group Project elites are a bit more likely to drop
  one. Collected re-rolls are shown on the HUD under the kill count, and each
  one swaps the current 3 cards for 3 new ones.

**Magnet** is another rare drop (a red horseshoe magnet), slightly rarer than a
re-roll. Picking it up pulls **every** gold star on the map to you for about 5
seconds; a red bar on the HUD shows the time left.

Drop odds live in `src/game.h` (`kRerollDropChance`, `kMagnetDropChance` and
their elite versions). After the third drop of a kind in one run, each extra
one gets much less likely, so big-kill runs don't flood you with them.

The XP curve starts quick, ramps up steeply from about level 14 to 40, then
grows slowly. A typical build (5-6 items plus a couple of combos, ~37-42 levels)
sits around level 30 at 10:00 and finishes maxing out around the 15:00 boss
fight. A run going for all three ultimates needs level ~52 by 15:00, which only
a strong run with lots of kills gets to.

**Weapons:** Paper Plane, Stapler, Dog, Lighter, Pencil, Ruler, Scissors,
Glue Stick (sticky puddles that slow and lightly damage), Highlighter (marks
nearby enemies; marked enemies take +25% damage from everything).
**Passives:** Backpack, Sharpener, Hall Pass (dash), Detention (cursed),
Calculator (crit chance for all weapons; crits deal double damage and show an
orange number with a `!`).

Glue Stick, Highlighter and Calculator are useful on their own but have **no
combo**. Every slot they take is one fewer for combo ingredients.

### Combos and ultimates

A combo needs **both** of its ingredients at **max level (5)**. Ultimates need
both of their ingredients (a combo plus another combo or a maxed item) owned and
maxed. When the requirements are met, your next level-up offers it (combo cards
glow and always show up first). Picking it merges the ingredients into **one
slot**, freeing the other. A passive that gets merged keeps its effect without
taking a slot.

Recipes are **never shown in game**: not on the level-up cards and not on the
HUD. Instead each item's card carries a short flavor line hinting at its
partner, e.g. Dog: *"A good boy... but he's always staring at your lighter."*
A combo card's flavor line hints at its ultimate.

Spoilers for the full recipe list:

| Combo | Recipe | What it does |
| --- | --- | --- |
| Hellhound | Dog (Lv 5) + Lighter (Lv 5) | Fire-breathing hounds that torch enemies and leave burning trails |
| Fighter Jet | Paper Plane (Lv 5) + Stapler (Lv 5) | Jets circle the screen strafing enemies with staples |
| Mechanical Pencil Minigun | Pencil (Lv 5) + Sharpener (Lv 5) | Constant stream of lead at the nearest enemies |
| Running with Scissors | Scissors (Lv 5) + Hall Pass (Lv 5) | Every dash flings blades in a spiral and leaves a slicing trail |
| Principal's Yardstick | Ruler (Lv 5) + Detention (Lv 5) | Giant screen-wide sweeps; Detention's extra spawns (purple corner) drop bonus XP |

| Ultimate | Recipe | What it does |
| --- | --- | --- |
| Devil Dog Gone Wild | Hellhound + Backpack (Lv 5) | A 3-dog fire team in military helmets advances in formation with flamethrowers; kills explode in chaining fireballs |
| Pop Quiz Air Cav | Fighter Jet + Mechanical Pencil Minigun | Helicopters fly over every few seconds on strafing and bombing runs, dropping rows of exploding pencils; the minigun keeps firing |
| Expelled | Running with Scissors + Principal's Yardstick | Every dash is a screen-clearing charge; elites hit are deleted |

A banner announces each combo or ultimate when it unlocks.

### Secret stage: Operation Homework (spoilers)

If you own **all three ultimates** (Devil Dog Gone Wild, Pop Quiz Air Cav and
Expelled) **before the boss spawns**, the secret stage starts the moment the
third ultimate forms: a big **OPERATION HOMEWORK** banner and a short fade, and
the classroom turns into a jungle (grass, mud, ferns and palm trees). Getting
the third ultimate after the boss has spawned does nothing special.

In the jungle:

- The music switches to **"Swamp Stomp"**, an original swampy rock loop.
- Homework wears bandanas and some of it throws crumpled paper at you;
  bandana'd Group Projects throw rings of paper.
- Enemies spawn 40% faster and have 60% more HP.
- At the boss time the regular boss is replaced by **The Final Exam: Jungle
  Ops**: far more HP, faster and denser paper patterns (double rings, 5-arm
  spirals, triple aimed volleys, paper streams) and it calls in bandana'd
  Group Projects. Beating it shows a special **Mission Accomplished** screen
  and unlocks the secret **Jungle Graduate** achievement.

Getting there takes about 62 level-up picks (11 items to level 5 plus 8
merges) while juggling only 5-6 slots, so it needs a strong, focused run.

The boss spawn time is a single value, `cfg::kBossSpawnTime` in
`src/config.h` (15:00 by default). The secret stage deadline uses the same
value, and the late-game ramp starts 5 minutes before it.

### The homework

| Enemy | Arrives | Notes |
| --- | --- | --- |
| Worksheet | 0:00 | Basic and slow |
| Pop Quiz | 1:00 | Fast, fragile, comes in packs |
| Essay | 3:00 | Splits into 3 Pages when killed |
| Group Project (elite) | 4:00, every 2 min; every minute from 10:00; in pairs from 13:00 | Summons Worksheets, drops a chest worth a free level-up |
| Textbook | 5:00 | Slow tank that shoves you back |
| **The Final Exam** (boss) | 15:00 | Paper rings, spirals and aimed fans; summons Pop Quizzes. Beat it to win |
| **The Final Exam: Jungle Ops** (secret boss) | 15:00, secret stage only | See the secret stage section above |

Spawn rate, wave size and enemy HP step up every minute, spread over the full
15 minutes. From **10:00** the ramp gets steeper so the late game stays tense:

- Enemy HP climbs faster (+40% per minute instead of +18%), waves get bigger
  and come faster every minute.
- The mix shifts toward Essays and Textbooks.
- Every 40 seconds a **rush** of homework appears in a ring around you and
  closes in (Essays join the ring from 12:00).
- Group Projects show up every minute, and two at a time from 13:00.

Spawner tuning lives in `src/spawner.cpp` / `src/spawner.h`. Arrows at the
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

## Sound and music

All audio is **original and synthesized from code** by `tools/gen_audio.py`
(Python 3 standard library only, no samples or downloads). The generated files
are committed, so you only need to run the script if you change it:

```bash
python3 tools/gen_audio.py
```

| File | Used for |
| --- | --- |
| `assets/sfx/shoot.wav` | A weapon fires a projectile |
| `assets/sfx/hit.wav` | An enemy takes damage |
| `assets/sfx/enemy_death.wav` | An enemy is destroyed (paper crumple) |
| `assets/sfx/level_up.wav` | Level up |
| `assets/sfx/combo.wav` | Combo or ultimate unlocked |
| `assets/sfx/player_hurt.wav` | You take damage |
| `assets/sfx/achievement.wav` | Achievement unlocked |
| `assets/sfx/menu_select.wav` | Menu navigation |
| `assets/music/hallway_hustle.wav` | "Hallway Hustle", a 32 second chiptune loop (120 BPM) |
| `assets/music/swamp_stomp.wav` | "Swamp Stomp", a 30 second swampy 60s-style rock shuffle (96 BPM) for the secret stage |

The `assets/` folder is copied next to the executable on every build. If the
audio device or any file is missing, that sound is skipped and the game keeps
running. If `swamp_stomp.wav` is missing, the secret stage keeps the normal
music. Rapid repeats of the same sound are throttled so a big swarm stays listenable.

## Visual feedback

- Enemies flash white when hit and show floating damage numbers (big hits in gold).
- The screen shakes on big explosions, elite and boss kills, combo unlocks and when you get hurt.
- A red pulse around the screen edge shows when you take damage.

## Code layout

| File | Purpose |
| --- | --- |
| `src/main.cpp` | Window setup and main loop |
| `src/game.*` | Game state, update order, shared queries (nearest enemy, damage) |
| `src/player.*` | Player movement, HP, knockback |
| `src/enemy.*` | Enemy types, boss/elite behaviour (incl. Jungle Ops), bandana shooters, slows and marks, crowd separation, contact damage |
| `src/spawner.*` | Off-screen spawning, unlock schedule, difficulty ramp, boss timing |
| `src/weapon.*` | Weapon base class and the 9 base weapons |
| `src/combo_weapon.*` | The 5 combos and 3 ultimates |
| `src/items.*` | Item catalogue: names, descriptions, level-up text, flavor hints, combo recipes |
| `src/effect.*` | Short visual effects (explosions, shockwaves) and damage numbers |
| `src/pickup.*` | Gold star (XP) drops, star pull-in, elite chests, re-roll and magnet drops |
| `src/projectile.*` | Player projectiles and the boss's paper bullets |
| `src/render.*` | All world drawing incl. the jungle map (swap shapes for sprites here) |
| `src/ui.*` | HUD, level-up picker, banners, toasts, shared UI widgets |
| `src/menu.*` | Main menu, achievements page, pause and end-of-run screens |
| `src/settings.h`, `src/settings_menu.*` | Settings values and the Settings page (sliders, toggles, reset confirm) |
| `src/achievements.*` | Achievement list and unlock state |
| `src/save_file.*` | Reads and writes `save.dat` (achievements + settings) |
| `src/audio.*` | Sound effects and music (skips missing files gracefully) |
| `tools/gen_audio.py` | Synthesizes every sound and the music loop into `assets/` |
| `src/config.h` | Screen, map and global constants, including the boss spawn time |

## Progress

- [x] Stage 1: window, player movement, camera, Worksheet enemy, Pencil weapon, HP, game over
- [x] Stage 2: XP, leveling, level-up picker, all weapons and passives
- [x] Stage 3: all enemy types, spawn ramping, boss, win screen
- [x] Stage 4: combos and ultimates, shared item slots, filler rewards, slower XP curve
- [x] Stage 4b: combos need both ingredients maxed, hidden recipes with flavor hints, Skip and Re-roll, Devil Dog fire team, Air Cav helicopters
- [x] Stage 5: main menu, achievements + save file, pause/stats screens, sound and music, visual polish
- [x] Stage 6: Glue Stick, Highlighter, Calculator, rarer re-rolls, Magnet drop, secret stage Operation Homework and Jungle Ops boss
- [x] Boss moved to 15:00 with a longer enemy ramp, tougher 10:00-15:00 late game and a re-tuned XP curve
- [x] Settings page, build cleanup
- [ ] Stage 7: balance pass
