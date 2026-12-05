# Credits

**Alba** — a C++ puzzle-platformer about keeping your *omwoyo* (spirit) up.

| Role | Who |
|---|---|
| Design, code, levels | The Alba authors () |
| Supervisor | a mentor, ,  |
| Development assistance | AI pair-programming with Claude (Anthropic), used as a coding mentor |

## Third-party software and assets

| Item | Author | Licence | How it is used |
|---|---|---|---|
| [raylib 5.5](https://www.raylib.com) | Ramon Santamaria and contributors | zlib/libpng | Window, input, drawing, audio, Android glue (fetched by CMake, not stored in the repo) |
| [doctest 2.4.12](https://github.com/doctest/doctest) | Viktor Kirilov | MIT | Unit tests (fetched by CMake) |
| Comfortaa Bold font | Johan Aakerlund | SIL Open Font License 1.1 (`assets/fonts/OFL.txt`) | All in-game text |

## Original content

Everything else is original and made for Alba:

- **Art:** every character, tile, pattern, background and icon is drawn in code
  (`src/platform/Art.cpp`, `src/platform/WorldRenderer.cpp`, `tools/make_icon.py`).
  No image files were downloaded.
- **Sound and music:** synthesised in code (`src/core/Synth.cpp`). The music
  uses Karplus–Strong plucked strings in a pentatonic scale, loosely inspired
  by the adungu (Ugandan bow harp). No audio files were downloaded.
- **Levels:** hand-made text files in `assets/levels/`.

No CC0 or other downloaded art or audio assets are used.

## Inspiration

*Duru* by Twisted Ramble Games inspired the idea of a companion shadow that
stands for a heavy feeling. Alba uses none of Duru's names, characters, art,
levels or story. Kato, Kizikiza, Nakato, Mukisa, Apio and Wanjala are original
characters with Ugandan names.
