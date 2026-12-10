# Alba: Design Overview

How the game is put together, how it is tested, and what is left to do.

## 1. Summary

Alba is a 2D puzzle-platformer written in C++17 with the raylib library. It
runs on Android, Linux, Windows and in a web browser from a single code base.
The player controls Kato, who paints blocks to climb and cross gaps. A shadow
creature, Kizikiza, eats those blocks, but if Kato feeds it jackfruit it falls
asleep and becomes a solid step. The game uses the "heavy shadow" as a gentle
picture of low mood: rest, kindness and friends make it smaller.

## 2. Goals

The project has three aims:

1. **Written in C++**, so it can be used to learn C++.
2. **Runs smoothly on Android phones.**
3. **Looks and feels polished**, like a good mobile game.

| Goal | Result |
|---|---|
| Learn modern C++ | Uses classes, RAII, smart pointers, templates, `std::variant` and the STL, with no compiler warnings |
| One code base, many platforms | Android, Linux, Windows and web builds, all checked automatically on every push |
| Polished feel | Smooth jumping, squash-and-stretch, particles, screen shake, eased menus, steady 60 FPS |
| Good levels | 8 levels, each one tested to prove it can be solved |

## 3. How it is built

The code is split into four layers. Each layer only uses the ones below it.

![Architecture](diagrams/architecture.png)

- **core**: maths, timers and the sound synthesiser.
- **game**: all the rules (physics, painting, Kizikiza). It has no graphics,
  so it can be tested without opening a window.
- **platform**: drawing, touch input, audio, files, vibration.
- **app**: the main loop and the screens (title, levels, play, pause, etc.).

The game updates exactly 60 times a second, whatever the screen's frame rate,
so the physics behaves the same on every device. Everything is drawn on a
1280×720 canvas and scaled to fit the phone's screen.

Kizikiza's behaviour is a simple state machine:

![Kizikiza states](diagrams/kizikiza.png)

**Follow** Kato → **Hunt** a painted block → **Eat** it → and, when fed,
**Sleep** for 14 seconds as a solid block.

## 4. Testing

- **58 automated tests (865 checks), all passing.** They cover maths, physics,
  painting, Kizikiza's states, level loading and saving.
- **Playthrough tests:** a scripted "robot player" completes every level. Each
  level also has a test showing it *cannot* be solved without its key idea
  (for example, level 4 cannot be finished without the sleeping Kizikiza).
- **Performance:** about 59–60 FPS on a laptop with Intel HD 520 graphics.
- **Automatic builds:** every push builds and tests the game on Linux and
  Windows, and builds the Android app and web version.

| Level | Idea it teaches |
|---|---|
| 1 First Light | walk and jump |
| 2 First Stroke | paint a step |
| 3 Hungry Shadow | Kizikiza eats paint, so hurry |
| 4 Sweet Ffene | feed it to make a solid step |
| 5 Rolling Ledges | moving platforms |
| 6 Heavy Heart | Kizikiza's weight holds down a plate |
| 7 Friends Nearby | a friend's hug shrinks Kizikiza |
| 8 Night Burrow | darkness; everything combined |

## 5. Results

![Level 4: standing on the sleeping shadow](screenshots/level_4.jpg)

The finished game has 8 levels, 9 screens, 6 original characters, 17 sound
effects and a looping harp tune. All art and sound are generated in code, so
the download is small and there are no copyright issues.

## 6. Problems and fixes

| Problem | Fix |
|---|---|
| Physics changed with frame rate | Fixed 60-updates-per-second loop |
| A sleeping Kizikiza could appear inside a wall | Push it out towards Kato, and add a test |
| Textures showed black on phones | Use texture settings that older phone GPUs support |
| The Android build failed with an older CMake | Only use the newer option on CMake 3.24 and later |
| Limited mobile data | Large Android tools run in the cloud (GitHub Actions), not on the laptop |

## 7. Limitations and next steps

- **Not yet tested on a real phone.** The Android app builds, but still needs
  to be played on a real phone.
- Web saves are lost when the page reloads.
- Only 8 levels; a level editor and more levels would be good next steps.
- Accessibility: colour-blind palettes and remappable controls.

## 8. Conclusion

Alba is a real, tested, multi-platform C++ program that is small enough to
read in full, which makes it a good place to learn C++. It plays smoothly on desktop and is ready for
testing on Android. It also shows that a game about a heavy shadow can be
warm: kindness, rest and friends are what make the darkness smaller.

## Declaration of AI assistance

Alba was built with an AI coding assistant (Claude, by Anthropic) as a mentor
and pair programmer. It helped with design, code, tests and documentation.
[LEARNING_GUIDE.md](LEARNING_GUIDE.md) walks through every part of the code so
you can study and extend it yourself.
