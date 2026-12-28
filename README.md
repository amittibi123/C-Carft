# C-Carft

C-Carft is a 3D voxel sandbox game written in C. It is inspired by block-based games: the player can explore a procedurally generated world made of chunks, interact with blocks, collect items, and manage an inventory. The project uses SDL2 for the window and input, and OpenGL for 3D rendering.

## Features

- Procedurally generated voxel terrain, streamed in chunks.
- First-person player movement and camera controls.
- A block system with multiple terrain, building, decorative, and technology-themed block types.
- Block breaking, tools, dropped items, and item pickup.
- A hotbar and inventory interface.
- Multiple save worlds, with player state and world data stored locally.

## Dependencies

On Linux, you need:

- A C compiler (GCC or Clang).
- GNU Make.
- SDL2 development files.
- SDL2_image development files (PNG support).
- OpenGL development files and a working OpenGL driver.
- The standard C math and POSIX thread libraries (normally provided by the system toolchain).

The Makefile uses `sdl2-config` to obtain SDL2 compiler and linker flags.

## Install dependencies (Ubuntu / Debian)

```bash
sudo apt update
sudo apt install build-essential make libsdl2-dev libsdl2-image-dev libgl1-mesa-dev
```

For other Linux distributions, install the equivalent packages for a C build toolchain, SDL2, SDL2_image, and OpenGL.

## Download

Clone the repository and enter its directory:

```bash
git clone https://github.com/amittibi123/C-Carft.git
cd C-Carft
```

## Build

Compile the game from the repository root:

```bash
make
```

This creates an executable named `game` in the project root. Object files and generated dependency files are placed in `build/`.

## Run

Run the executable from the repository root:

```bash
./game
```

You can also build and run in one command:

```bash
make run
```

Run the game from the repository root because the texture atlas is loaded using the relative path `textures/atlas.png`.

## Clean build files

To remove the generated executable and object files:

```bash
make clean
```

## Save data

Save worlds are stored locally in the `saves/` directory. Generated chunk data is stored inside each world's save directory. These runtime files are ignored by Git.

## Project structure

```text
.
├── entities/       # Player and entity logic
├── inventory/      # Inventory and hotbar
├── items/          # Items, block items, dropped items, and tools
├── model/          # 3D model data and rendering
├── textures/       # Texture atlas used by the game
├── block.c/.h      # Block types and block rendering
├── chank.c/.h      # Chunk data and chunk operations
├── world.c/.h      # World generation, storage, and rendering
├── camera.c/.h     # First-person camera
├── savegame.c/.h   # Save-world management
├── manu.c/.h       # Main menu and world selection
├── main.c          # Application entry point and game loop
└── Makefile        # Build configuration
```

## Notes

- The project currently targets Linux and macOS through the Makefile.
- The Makefile links SDL2, SDL2_image, OpenGL, the math library, and pthreads.
- If the game cannot find the texture atlas, make sure you launched it from the repository root.
