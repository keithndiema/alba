# Alba

**A C++ puzzle-platformer about keeping your *omwoyo* (heart, spirit) up.**

![Alba gameplay: a painted kitenge bridge vanishes as Kizikiza eats it](docs/screenshots/alba.gif)

Kato, a young naked mole rat, paints solid blocks into existence with his
brush (*ekkalaamu*). Kizikiza, a six-legged smoky shadow, follows him
everywhere and **eats whatever he paints**. Feed it sweet jackfruit (*ffene*)
and it falls asleep: heavy, solid, and suddenly useful as a step. Every level
ends with a hug from a friend, and the burrow gets a little lighter. *Alba*
means **dawn**.

Made by **The Alba authors** (, ), supervised by **a mentor**.
Written in **C++17** with **raylib 5.5**. Runs on **Android, Linux, Windows
and the web** from one code base.

| | |
|---|---|
| ![Title](docs/screenshots/screen_title.jpg) | ![Level select](docs/screenshots/screen_levels.jpg) |
| ![Level 4: standing on the sleeping shadow](docs/screenshots/level_4.jpg) | ![Level 8: in the dark, paint glows](docs/screenshots/level_8.jpg) |

## Features

- 8 hand-made levels, each teaching one idea, and **each one proven solvable
  by an automated playthrough test**.
- Painting with an ink budget; Kizikiza's Follow → Hunt → Eat → Sleep AI;
  moving ledges; pressure plates and gates; friends whose hugs shrink the
  shadow; a dark burrow where your paint glows.
- Game feel: variable jump height, coyote time, jump buffering, squash and
  stretch, particles, screen shake, a look-ahead camera and eased menus.
- 100% original, procedural art (kitenge patterns, murram soil, banana
  plants) and synthesised sound: a Karplus–Strong harp loop inspired by the
  Ugandan adungu, plus 17 sound effects.
- Multi-touch controls: keep running with one thumb while you paint with
  another finger. Android Back pauses the game, phones vibrate, and progress
  is saved.

## Controls

| Action | Touch | Keyboard / mouse |
|---|---|---|
| Move | ◀ ▶ (bottom left) | ← → or A D |
| Jump (hold = higher) | JUMP | Space, W, ↑ or Z |
| Paint mode on/off | PAINT | Q, Tab or C |
| Paint a block | drag on the burrow while in paint mode | drag with the left mouse in paint mode, or the right mouse at any time |
| Feed Kizikiza | FEED (pulses when you can) | E, F or X |
| Pause | ⏸ or Android Back | P or Esc |
| Hint / restart | ⓘ | H / R |

## Build and run

### Linux (Fedora)

```bash
sudo dnf install gcc-c++ cmake ninja-build git libX11-devel libXrandr-devel \
    libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel \
    alsa-lib-devel wayland-devel libxkbcommon-devel
cmake -S . -B build && cmake --build build -j && ./build/alba
```

The first configure downloads the raylib 5.5 source (~42 MB) and doctest
(0.3 MB). To reuse an already-extracted raylib and save data, add
`-DFETCHCONTENT_SOURCE_DIR_RAYLIB=/path/to/raylib-5.5`.

Useful flags:

```bash
./build/alba --mobile-preview            # always show the touch buttons (mouse = finger)
./build/alba --level 5 --autoplay        # watch the verified solution
./build/alba --size 1600x720             # a 20:9 phone-shaped window
./build/alba --fps                       # FPS counter (prints an average on exit)
./build/alba --level 3 --frames 120 --screenshot out.png   # headless screenshot
./build/alba_tests                       # all unit + playthrough tests
make report                              # PDF + DOCX report (needs: sudo dnf install pandoc texlive-xetex)
```

### Windows

Install Visual Studio 2022 (with "Desktop development with C++") and CMake, then:

```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\alba.exe
```

CI also builds a ready-to-run `alba-windows` zip on every push.

### Android (APK built in the cloud)

You do **not** need Android Studio or the ~1 GB SDK/NDK. GitHub Actions
(`.github/workflows/android.yml`) builds the APK on every push.

### Web

`.github/workflows/web.yml` builds with Emscripten and publishes to GitHub
Pages: `https://keithndiema.github.io/alba/` (once Pages is enabled; see
below).

## Install on your phone

1. On GitHub, open **Actions → android → the latest green run**, and
   download the **alba-debug-apk** artifact (a zip of a few MB). Unzip it
   to get `alba-debug.apk`.
2. **Option A: with a USB cable (adb).** One-time setup on the phone:
   *Settings → About phone → Software information*, tap **Build number** 7
   times; then *Settings → Developer options →* **USB debugging** on. Then:
   ```bash
   sudo dnf install android-tools        # provides adb (~5 MB)
   adb devices                           # accept the prompt on the phone
   adb install -r alba-debug.apk
   ```
3. **Option B: no cable.** Download the APK on the phone (from the GitHub
   Release, or send it to yourself), open it, and allow **Install unknown
   apps** for your browser or file manager when asked
   (*Settings → Apps → Special access → Install unknown apps*).
4. Open **Alba**. If anything misbehaves, `adb logcat -s raylib Alba` shows
   the game's log.

### Release signing (for `v*` tags)

1. Create a keystore once and **keep it safe**: you need the same one for
   every future update.
   ```bash
   keytool -genkeypair -v -keystore alba-release.jks -alias alba \
           -keyalg RSA -keysize 4096 -validity 10000
   base64 -w0 alba-release.jks > alba-release.jks.b64
   ```
2. On GitHub: **Settings → Secrets and variables → Actions → New repository
   secret**, and add:
   `ALBA_KEYSTORE_BASE64` (the contents of the `.b64` file),
   `ALBA_KEYSTORE_PASSWORD`, `ALBA_KEY_ALIAS` (`alba`) and `ALBA_KEY_PASSWORD`.
3. Tag and push: `git tag v1.0.0 && git push origin v1.0.0`. The workflow
   builds a signed `alba-v1.0.0.apk` and attaches it to a GitHub Release.
   Never commit the `.jks` file (it is in `.gitignore`).

### Enable the web version

**Settings → Pages → Build and deployment → Source: GitHub Actions.**

## Architecture

![Architecture](docs/diagrams/architecture.png)

| Layer | Contents | raylib? |
|---|---|---|
| `src/core` | Vec2, Rect, easing, RNG, timers, fixed timestep, letterbox, synthesiser | no |
| `src/game` | level parser, physics, World, Kizikiza AI, save format, autopilot and solutions | no (unit-tested headless) |
| `src/platform` | RAII handles, input and touch, renderer and art, audio, files, haptics (JNI) | yes |
| `src/app` | main loop (fixed 60 Hz timestep) and the screen state machine | yes |

Read **[docs/LEARNING_GUIDE.md](docs/LEARNING_GUIDE.md)** for a guided tour
with exercises, and the **[project report](docs/report/Alba_Project_Report.md)**
([PDF](docs/report/Alba_Project_Report.pdf)) for the full write-up.

## Credits

See [CREDITS.md](CREDITS.md). The code is MIT-licensed ([LICENSE](LICENSE)).
raylib is zlib-licensed and the Comfortaa font is SIL OFL 1.1. All art and
audio are original and generated in code. Inspired by *Duru* (Twisted Ramble
Games); no names, characters or art from it are used.
