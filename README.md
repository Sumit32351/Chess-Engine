# Chess Engine

A bitboard-based chess engine with two mutually exclusive front-ends: an
OpenGL/GLFW GUI and a UCI (Universal Chess Interface) stdin/stdout front-end.

## Directory structure

```
.
├── CMakeLists.txt        # Build config; BUILD_MODE selects gui (default) or uci
├── main.cpp              # GUI entry point: constructs gameController, calls run()
├── assets/                # Piece sprites, copied into build/ by CMake (gui build only)
│
├── Engine/                # Core chess engine — no dependency on UI or Controller
│   ├── include/           # BitBoard, MoveList, move generation, search, eval headers
│   └── src/
│
├── UI/                     # OpenGL/GLFW rendering and mouse-click handling
│   ├── include/            # glad, stb_image, shaders, textures
│   └── src/
│
├── Controller/             # Glue layer: owns BitBoard + UserInterface + Engine,
│   ├── include/            #   drives the game loop / UCI command handling
│   └── src/
│
├── uci/
│   ├── main.cpp            # UCI entry point: reads stdin, drives gameController
│   └── reference.md        # UCI protocol reference
│
└── obsolete/, src/         # Pre-refactor leftovers — not part of the active build
```

`Engine/`, `UI/`, and `Controller/` each have their own independent `include/`
and `src/`. Other top-level files/folders (`notes/`, `plans/`, `concurrency/`,
`answers.txt`, etc.) are scratch/dev notes and are not part of the build.

## Requirements

- C++17 compiler
- CMake >= 3.10
- `glfw3` for the GUI build only (macOS: `brew install glfw`)
- macOS (CMake links `-framework OpenGL` for the GUI build)

## Build

The GUI and UCI front-ends are mutually exclusive — exactly one executable is
built per configure. `BUILD_MODE` is cached, so it sticks until you pass it
again; reconfigure the same build dir with the other value to switch (no need
to wipe it).

### GUI (default) — produces `build/ChessEngine`

```sh
mkdir -p build && cd build
cmake ..
make
```

### UCI — produces `build/ChessEngineUCI`

```sh
mkdir -p build && cd build
cmake .. -DBUILD_MODE=uci
make
```

## Running

```sh
# GUI
./build/ChessEngine

# UCI (can be driven by hand, or by any UCI-compatible GUI/tool)
printf 'uci\nisready\nposition startpos\ngo movetime 1000\nquit\n' | ./build/ChessEngineUCI
```
