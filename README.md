# Chess Engine

A bitboard-based chess engine with two mutually exclusive front-ends: an
OpenGL/GLFW GUI and a UCI (Universal Chess Interface) stdin/stdout front-end.

## Features

**Engine core**
- Bitboard board representation with magic-bitboard sliding-piece move generation, plus a
  mailbox array kept in sync for O(1) piece lookups
- Zero-allocation move generation and search (`MoveList`, fixed-size `state_stack`) — no heap
  traffic on the hot path
- Make/unmake move with legality filtering via a king-safety check
- Zobrist hashing, including side to move, en passant square, and castling rights

**Search & evaluation**
- Alpha-beta search with iterative deepening, quiescence search, and MVV-LVA + TT-move-first
  move ordering
- Lock-free transposition table (XOR'd key/data scheme, depth-preferred replacement,
  mate-score normalization)
- Lazy SMP: parallel search across all available CPU cores, with thread-local node counters to
  avoid cache contention
- Draw detection: threefold repetition, insufficient material, and the fifty-move rule
- Per-search diagnostics: depth reached, node count, nps, effective branching factor, TT hit
  rate, first-move-cutoff rate

**UCI protocol** (`uci` build mode)
- `uci`, `isready`, `ucinewgame`, `position` (startpos/FEN + move list), `go`
  (`movetime`/`depth`), `stop`, `quit`
- Search runs on a background thread, so the engine stays responsive to `stop`/`isready` while
  thinking
- See `notes/uci_reference.md` for the full protocol and `plans/next_step.md` for what's still
  missing (`setoption`, `info` output, clock-based time management)

**GUI** (`gui` build mode)
- OpenGL/GLFW board rendering with piece sprites
- Click-to-move input, legal-move highlighting, and a promotion-piece picker
- Play against the built-in engine or another human on the same board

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

Or, without `cd`-ing into `build/`:

```sh
cmake -B build
cmake --build build
```

### UCI — produces `build/ChessEngineUCI`

```sh
mkdir -p build && cd build
cmake .. -DBUILD_MODE=uci
make
```

Or, without `cd`-ing into `build/`:

```sh
cmake -B build -DBUILD_MODE=uci
cmake --build build
```

## Running

```sh
# GUI
./build/ChessEngine

# UCI (can be driven by hand, or by any UCI-compatible GUI/tool)
printf 'uci\nisready\nposition startpos\ngo movetime 1000\nquit\n' | ./build/ChessEngineUCI
```
