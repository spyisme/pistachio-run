# Escape from Pistachio

Fight through five dessert-themed stages and defeat King Pistachio. This university OOP project uses C++17, SFML 3 and CMake.

[Presentation notes](docs/presentation.html) · [Class diagram and OOP guide](docs/OOP.md)

## Windows

Install Visual Studio 2022 or newer with **Desktop development with C++** and CMake 3.24 or newer. Open Developer PowerShell for Visual Studio and run these commands from the project folder.

```powershell
cmake -S . -B .local/build -A x64
cmake --build .local/build --config Release --parallel
.\.local\build\Release\escape_from_pistachio.exe
```

CMake uses an installed SFML 3 package, the local x64 SDK ZIP in `.local/dependencies/`, or the pinned SFML 3.0.2 source download. Keep the copied `levels/`, `assets/` and SFML DLLs beside the executable. The game has fallback art and synthesized sounds for missing optional assets.

## Linux

Use a C++17 compiler, CMake 3.24 or newer and SFML 3. For a Debian or Ubuntu source build with X11, install the platform dependencies first.

```sh
sudo apt install build-essential cmake libx11-dev libxrandr-dev libxcursor-dev \
  libxi-dev libudev-dev libgl1-mesa-dev libfreetype-dev libflac-dev libvorbis-dev libogg-dev
cmake -S . -B .local/build -DCMAKE_BUILD_TYPE=Release
cmake --build .local/build --parallel
./.local/build/escape_from_pistachio
```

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
| `game/` | C++ headers, sources and headless tests |
| `assets/` | Artwork, levels, original art archive and atlas processor |
| `.local/` | Ignored build output and local SFML SDK |
| `docs/` | Presentation notes and detailed OOP guide |

## Tests and artwork

Run the existing suite with `ctest --test-dir .local/build -C Release --output-on-failure`. Configure with `-DPISTACHIO_BUILD_GAME=OFF` to build the tests without SFML. On a single-config generator such as Ninja on Linux, omit `-C Release`.

The runtime uses `assets/processed/atlas.txt` to find animation frames and pivots. `manifest.json` contains the same data for inspection. `assets/panoramas/bg1.png` through `bg3.png` contain the street, factory and palace images. The game dims them at render time.

To regenerate the atlases with Python 3.10 or newer, run `python -m pip install Pillow==12.3.0` and `python assets/process_assets.py` from the project folder. The processor reads the unmodified PNG originals and concept sheets directly from `assets/pistachio_assets.zip`. Optional TTF fonts and WAV sounds go in `assets/fonts/` and `assets/audio/`. [Asset credits](assets/README.md)
