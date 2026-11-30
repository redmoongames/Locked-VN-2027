# Locked-VN-2027 · «Взаперти»

[![CI](https://github.com/redmoongames/Locked-VN-2027/actions/workflows/ci.yml/badge.svg)](https://github.com/redmoongames/Locked-VN-2027/actions/workflows/ci.yml)
![platforms](https://img.shields.io/badge/platforms-macOS%20%7C%20Windows%20%7C%20Linux-2ea043)
![license](https://img.shields.io/badge/license-Unlicense%20%2B%20CC0-blue)

A from-scratch **C++20 / SDL3** port of the visual novel **«Взаперти» (Locked)** by
[Redmoon Games](https://vk.com/redmoongames), built to run natively on **macOS,
Windows and Linux** — no Unity, no runtime, no Electron.

The original game shipped in 2019–2020 as a Unity project (`locked2018`) and on
Steam (appid 1254280). This repository is the 2027 rewrite: a small custom VN
engine, the original script, the original art and audio, and a build that produces
a single native executable.

> Status: **playable vertical slice** — the full RU script runs from the intro to
> the credits, with dialogue, choices, flags, endings, music, sound, saves and a
> RU/EN interface. See [docs/PORTING.md](docs/PORTING.md) for what is still rough.

![Main menu](docs/screenshots/menu.png)
![Dialogue](docs/screenshots/dialogue.png)
![Choice](docs/screenshots/choice.png)
![Settings](docs/screenshots/settings.png)

## Pixel mansion preview

Explore the mansion and its basement, talk to Hoshi and Mari, and spend memory
orbs on repairs. The standalone app in [GitHub Releases](https://github.com/redmoongames/Locked-VN-2027/releases)
opens the mansion with the pixel interface and supports Apple Silicon and Intel
Macs running macOS 12 or later.

```bash
./build/macos/locked --mansion-props --pixel-ui
```

Move with WASD or the arrow keys, interact with E, talk and advance dialogue
with Enter, and strike with Space. The public checkout includes the project’s
original exploration sprites. Older comparison modes that require external
art packs are documented in [docs](docs/exploration_comparison.md).

![Pixel mansion](docs/screenshots/pixel_mansion.png)

## Build

Requirements: CMake ≥ 3.24, a C++20 compiler, SDL3 + SDL3_ttf.

```bash
# macOS
brew install cmake ninja sdl3 sdl3_ttf
cmake --preset macos
cmake --build --preset macos
./build/macos/locked

# or a self-contained .app with the assets inside
cmake --preset macos-release
cmake --build --preset macos-release --target bundle
open build/macos-release/Locked-VN-2027.app
```

The bundle is ad-hoc signed so it runs on the machine that built it; shipping it to
other Macs needs a Developer ID certificate and notarization.

```powershell
# Windows (let CMake fetch and build SDL3, or point CMAKE_PREFIX_PATH at vcpkg)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
build\locked.exe
```

```bash
# Linux
sudo apt install build-essential cmake ninja-build libsdl3-dev libsdl3-ttf-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/locked
```

If SDL3 is not installed system-wide, CMake downloads and builds SDL3 3.4.20 and
SDL3_ttf 3.2.2 from source (`FetchContent`). Everything else — image decoding
(`stb_image`), audio (`miniaudio`), JSON (`nlohmann/json`) — is vendored in
`third_party/`, so the only real dependency is SDL3.

## Play

```bash
./build/macos/locked --lang ru
./build/macos/locked --lang en
```

| Input | Action |
|---|---|
| LMB / Space / Enter | advance, finish the typewriter, pick a choice |
| Esc | pause / back |
| ↑ ↓ ← → | menu navigation |
| F11 | fullscreen |
| F5 | hot-reload the script (dev builds) |

Saves and settings live in the OS user directory (`SDL_GetPrefPath`):
macOS `~/Library/Application Support/RedmoonGames/Locked-VN-2027`,
Windows `%APPDATA%\RedmoonGames\Locked-VN-2027`,
Linux `~/.local/share/RedmoonGames/Locked-VN-2027`.

## Command line

```bash
locked --check                  # parse the script, print diagnostics and missing assets
locked --replay                 # headless playthrough, always picking option 1
locked --shot out.png --skip 120 --choice 1
locked --assets /path/to/assets --lang en
```

`vncc` is the standalone script checker (no SDL needed, cheap for CI):

```bash
./build/macos/vncc assets/script/TestScript-RU.txt --assets assets
```

## Repository layout

```
src/engine/   window, renderer, textures, fonts, audio, input
src/vn/       script parser + VM, stage (bg/character/effects), screens, saves
src/tools/    vncc — script compiler / asset validator
docs/         design notes, script reference, porting log
assets/       art, music, sounds, fonts, script (CC0)
third_party/  stb_image, stb_image_write, miniaudio, nlohmann/json
```

The original Unity sources stay untouched in their private repository; only the
content needed for the port lives here.

## Tests

```bash
ctest --test-dir build/macos --output-on-failure
```

* parser/VM unit tests (`vz_tests`)
* script + asset validation for both languages (`vncc --assets`)
* headless end-to-end playthrough (`locked --replay`)

## Credits

* Story, art, music, sound: **Redmoon Games** — Александр Тверской, Андрей Болотин,
  Леонид Немченко, Мария Веретина, Артём Гаврилов, Сергей Злобин, Динара Тульпарова,
  Валерия Архипова, Екатерина Крашевская.
* Original engine: Unity 2018.4 LTS.
* C++ port: Redmoon Games, 2027.

## License

Code — **Unlicense** (public domain). Art, music and script — **CC0 1.0**.
See [LICENSE](LICENSE) and [LICENSE-ASSETS](LICENSE-ASSETS).
