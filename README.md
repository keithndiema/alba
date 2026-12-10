# Alba

**A puzzle-platformer about keeping your *omwoyo* (heart, spirit) up.**

![Alba gameplay](docs/screenshots/alba.gif)

You play **Kato**, a young naked mole rat who can paint solid blocks.
**Kizikiza**, a smoky shadow, follows him and **eats whatever he paints**.
Feed it jackfruit (*ffene*) and it falls asleep, and a sleeping shadow is
something you can stand on. Each level ends with a hug from a friend.
*Alba* means **dawn**.

By **The Alba authors**, ,
supervised by **a mentor**. Written in **C++17** with **raylib 5.5**. Runs on
**Android, Linux, Windows and the web**.

| | |
|---|---|
| ![Title](docs/screenshots/screen_title.jpg) | ![Level select](docs/screenshots/screen_levels.jpg) |
| ![Level 4](docs/screenshots/level_4.jpg) | ![Level 8](docs/screenshots/level_8.jpg) |

## What's in it

- 8 levels, each teaching one idea. An automated test plays through every level to prove it can be solved.
- Art and sound are all made in code: kitenge patterns, murram soil, and a harp loop inspired by the adungu.
- Touch controls (you can run and paint at the same time), vibration, and saved progress.

## Controls

| Action | Phone | Keyboard / mouse |
|---|---|---|
| Move | ◀ ▶ | ← → or A D |
| Jump (hold to go higher) | JUMP | Space or W |
| Paint mode | PAINT, then drag | Q, then drag; or right mouse |
| Feed Kizikiza | FEED | E |
| Pause | ⏸ or Back | P or Esc |
| Hint / restart | ⓘ | H / R |

## Quick start (Linux)

```bash
sudo dnf install gcc-c++ cmake ninja-build git libX11-devel libXrandr-devel \
    libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel \
    alsa-lib-devel wayland-devel libxkbcommon-devel
cmake -S . -B build && cmake --build build -j
./build/alba          # play
./build/alba_tests    # run the tests
```

## On your phone

GitHub builds the Android app on every push. Open **Actions → android →
latest green run**, download **alba-debug-apk**, unzip it, and install
`alba-debug.apk` on the phone (allow "Install unknown apps" when asked).

Windows, web, adb install and release signing are covered in
**[docs/BUILDING.md](docs/BUILDING.md)**.

## How the code is laid out

| Folder | What it does |
|---|---|
| `src/core` | small maths and timing helpers, sound synthesiser |
| `src/game` | the rules: levels, physics, Kizikiza, saving (no graphics, fully tested) |
| `src/platform` | drawing, input, audio, files, vibration |
| `src/app` | main loop and the screens |
| `tests` | unit tests and level playthroughs |

For a guided tour with exercises, read **[docs/LEARNING_GUIDE.md](docs/LEARNING_GUIDE.md)**.
The project write-up is in **[docs/REPORT.md](docs/REPORT.md)**.

## Credits

See [CREDITS.md](CREDITS.md). The code is MIT-licensed ([LICENSE](LICENSE)).
Inspired by *Duru* (Twisted Ramble Games); every character, level and piece of art here is original.
