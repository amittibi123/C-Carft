# C-Carft

C-Carft is a 3D voxel sandbox game written in C. It uses SDL2 to create the window and handle input, and OpenGL to render the world. The project includes procedurally generated chunks, a first-person player and camera, block interaction, items and tools, an inventory, entities, and save-game support.

## Features

- 3D block-based world divided into chunks.
- First-person movement and camera controls.
- Breaking blocks and using items.
- Inventory and hotbar.
- Dropped item entities and basic entity handling.
- Save metadata and chunk data stored locally.
- SDL2, OpenGL, and SDL2_image based rendering.

## Dependencies

On Linux, you need:

- A C compiler (GCC or Clang).
- GNU Make.
- SDL2 development files.
- SDL2_image development files.
- OpenGL development files.
- pthread support (provided by the standard Linux C toolchain).

### Install dependencies on Ubuntu / Debian

Run:

```bash
sudo apt update
sudo apt install build-essential make pkg-config libsdl2-dev libsdl2-image-dev libgl1-mesa-dev
```

The Makefile uses `sdl2-config` to obtain SDL2 compiler and linker flags. The SDL2 development package installs this utility.

## Build and run

Clone the repository and enter its directory:

```bash
git clone https://github.com/amittibi123/C-Carft.git
cd C-Carft
```

Build the game:

```bash
make
```

Run it:

```bash
./game
```

You can also build and launch it with:

```bash
make run
```

To remove the executable and object files:

```bash
make clean
```

Build from the repository root so the game can find its relative asset and save paths. The texture atlas is stored at `textures/atlas.png`; keep the `textures` directory alongside the executable's working directory (normally the repository root).

## Controls

| Input | Action |
| --- | --- |
| W / A / S / D | Move |
| Mouse | Look around while the mouse is captured |
| Left mouse button (hold) | Break the targeted block |
| Right mouse button | Use the selected item |
| E | Open or close the inventory |
| Mouse wheel | Change the selected hotbar slot |
| 1–9 | Select a hotbar slot |
| Tab | Capture or release the mouse |
| Esc | Close the inventory or open the pause menu |

## Project layout

- `main.c` — application setup, game loop, input handling, update, and rendering.
- `world.c`, `chank.c`, `block.c` — world, chunk, and block logic.
- `camera.c` — camera and perspective setup.
- `entities/` — player and entity logic.
- `items/` — item definitions, item entities, block items, and tools.
- `inventory/` — inventory and hotbar.
- `model/` — model-related code.
- `textures/` — texture atlas used by the game.
- `savegame.c` — save metadata and save paths.
- `Makefile` — Linux/macOS build configuration.

## Notes

- The Makefile has a macOS-specific OpenGL link configuration; the instructions above are for Linux.
- The game creates local save data when you play. The `saves/` and `chunks_bin/` directories are ignored by Git.
- If compilation fails because a dependency cannot be found, verify that its development package is installed and that `sdl2-config --cflags` and `sdl2-config --libs` work.
