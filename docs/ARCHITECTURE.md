# Architecture

Ho Ho Horde is a Christmas survivors game: light twelve houses before midnight while the crowd closes in. Behind each door is a short mini game taken from another of our games. The whole game is one C core with no libraries, no floating point and no memory allocation, so every platform draws the same pixels from the same seed and input.

## How it runs

The core is reached through a handful of calls in `core/hohohorde.h`. A platform shell sends input, calls `hh_tick` sixty times a second, shows the picture from `hh_frame` and plays the samples from `hh_sound`. The core draws its own picture and makes its own music and effects.

| Platform | Shell |
|---|---|
| Browser | `shells/web/web.c`, compiled to `site/hohohorde.wasm`, run by `site/game.js` on a canvas |
| Mac | `shells/mac/main.m` (Cocoa) |
| iPhone and iPad | `shells/ios/main.m` (UIKit), with a safe area for notches |
| Windows | `shells/win/main.c` (Win32) |
| Linux | `shells/sdl/main.c` (SDL2) |
| Joshua Tree | `shells/jt/hohohorde.c`, with the core copied in by `tools/jt.sh` |

## Files

| File | What it does |
|---|---|
| `core/hohohorde.c` | Includes every part below so the game compiles as one file |
| `core/base.h` | Types, integer math and everything the game remembers, in one struct |
| `core/rules.h` | Tables of enemies, items and words |
| `core/sim.h` | The night itself. All game randomness is drawn here |
| `core/doors.h` + `doorview.h` | The twelve mini games and how they are drawn |
| `core/menu.h` | Title, hero pick, cards, pause and end screens, and the calls shells make |
| `core/draw.h` + `ui.h` | The town, lamp light, sprites and on-screen display, in a fixed palette |
| `core/synth.h` | Music box carols and sound effects |
| `core/bot.h` | Plays the game through the same buttons as a person |
| `core/art.h` | Sprites, written by `tools/art.py` |
| `shells/check.h` | A minute of bot play that prints a fingerprint of the picture |
| `tools/check.c`, `tools/doors.c` | Play whole nights and every mini game with no window |
| `tools/film.c`, `shot.c`, `store.c`, `steam.py` | Record videos and store pictures from the real game |
| `site/index.html`, `site/carol.js` | Landing page and its animated footer |

## Determinism

Positions are fixed point integers. Random numbers are used only in the simulation and the door games, never in drawing. Each app can run the same seeded minute with `--check` and print a number; CI fails if Linux, Windows and Mac disagree.

## Where data lives

The core saves up to 64 bytes: best nights and settings. Each shell stores them in its own way: `localStorage` in the browser, `UserDefaults` on Apple devices, a small file in the user's app data folder on Windows and Linux, and `HOHO.SAV` on Joshua Tree. There is no account or server.

## Build and deploy

No build system beyond short scripts. `tools/web.sh` compiles the WebAssembly with the zig compiler (fetched by `uv`), `tools/mac.sh` builds a universal Mac app, and `tools/ios.sh` builds the iPhone and iPad app with no Xcode project.

`.github/workflows/check.yml` plays nights with no window on Linux, Windows and Mac, builds each app, compares the fingerprints, and publishes a release on a version tag. `ios.yml` builds the iOS app and plays it on simulators.

`tools/site.sh` rebuilds the WebAssembly, shrinks the videos and deploys `site/` to `hohohorde.jaybulb.com` with Wrangler.
