# Escape from Pistachio

Fight through five dessert-themed stages and defeat King Pistachio. This university OOP project uses C++17, Qt 6 and CMake.

[Two-person presentation and study guide](index.html) · [Class diagram and OOP guide](docs/OOP.md)

## Windows

Install Visual Studio 2022 or newer with **Desktop development with C++**, CMake 3.24 or newer, and a matching Qt 6.2+ MSVC x64 kit with **Qt Multimedia**. Open Developer PowerShell for Visual Studio and replace the example Qt path with your kit's path.

```powershell
cmake -S . -B .local/build-qt -A x64 -DCMAKE_PREFIX_PATH="C:/Qt/6.7.3/msvc2022_64"
cmake --build .local/build-qt --config Release --parallel
.\.local\build-qt\Release\escape_from_pistachio.exe
```

CMake copies the game data and runs `windeployqt` when the kit provides it. Keep the copied `levels/`, `assets/`, Qt DLLs and plugin folders beside the executable. The game has fallback art and synthesized sounds for missing optional assets.

## Linux

Use a C++17 compiler, CMake 3.24 or newer and Qt 6.2 or newer. Debian and Ubuntu provide the required Qt modules in these packages.

```sh
sudo apt install build-essential cmake qt6-base-dev qt6-multimedia-dev
cmake -S . -B .local/build-qt -DCMAKE_BUILD_TYPE=Release
cmake --build .local/build-qt --parallel
./.local/build-qt/escape_from_pistachio
```

## Embed in another Qt game

Add this repository as a CMake subdirectory in the host project and link the host executable against the game widget.

```cmake
add_subdirectory(pistachio-run-main)
target_link_libraries(your_game PRIVATE Pistachio::Game)
```

Within your existing `QApplication`, include `pistachio/Game.hpp` and add the widget to a layout or a stacked page.

```cpp
auto* gameWidget = new pistachio::Game(gameDataPath, parentWidget);
layout->addWidget(gameWidget);
gameWidget->setFocus();
```

Pass a `std::filesystem::path` to the game's source folder, its original `assets/` folder, or a packaged folder containing `levels/` and `assets/`. When added as a subdirectory, the standalone executable is disabled by default. The in-game Quit action closes the game widget. The host owns its application event loop and copies the game data when packaging its executable.

## Controls and rules

| Key | Action |
| --- | --- |
| A / D or Left / Right | Move |
| W | Jump through raised platforms and land on top |
| Shift | Sprint |
| L or left mouse button | Attack with the selected weapon |
| 1 / 2 / 3 / 4 | Fists / Butter Knife / Lotus Gun / Nutella Bomb |
| Esc | Pause or resume |
| R | Retry from the game-over screen |

You start with five lives. An accepted hit or a fall costs one. A surviving fall returns you to the last checkpoint. Heart pickups and checkpoints restore lives up to five. The camera shakes briefly when the last life is lost.

Collect nuts for points and use keys to open marked crates. Weapons have separate cooldowns. The Lotus Gun and Nutella Bomb use ammo. Enemy hits can apply status effects, including frost slowdown and a jammed gun. King Pistachio guards the last exit.

## Project layout

| Location | Contents |
| --- | --- |
| `game/window/` | Qt entry point, input and screen transitions |
| `game/actors/` | Player, enemies, weapons, projectiles, pickups and crates |
| `game/world/` | Level loading and updates, terrain, collisions, combat and loot |
| `game/graphics/` | Rendering, camera, animation, HUD and media |
| `game/tests/` | Headless tests and fixture data |
| `assets/` | Artwork, levels, original art archive and atlas processor |
| `.local/` | Ignored build output |
| `docs/` | Presentation notes and detailed OOP guide |

## Tests and artwork

Run the existing suite with `ctest --test-dir .local/build-qt -C Release --output-on-failure`. Configure with `-DPISTACHIO_BUILD_GAME=OFF` to build the core tests without Qt. On a single-config generator such as Ninja on Linux, omit `-C Release`.

The runtime uses `assets/processed/atlas.txt` to find animation frames and pivots. `manifest.json` contains the same data for inspection. `assets/panoramas/bg1.png` through `bg3.png` contain the street, factory and palace images. The game dims them at render time.

To regenerate the atlases with Python 3.10 or newer, run `python -m pip install Pillow==12.3.0` and `python assets/process_assets.py` from the project folder. The processor reads the unmodified PNG originals and concept sheets directly from `assets/pistachio_assets.zip`. Optional TTF fonts and WAV sounds go in `assets/fonts/` and `assets/audio/`. [Asset credits](assets/README.md)
