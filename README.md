# Chess Engine

A bitboard-based chess engine with two front-ends, built together as separate
executables: an OpenGL/GLFW GUI and a UCI (Universal Chess Interface)
stdin/stdout front-end.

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

**UCI protocol** (`ChessEngineUCI`)
- `uci`, `isready`, `ucinewgame`, `position` (startpos/FEN + move list), `go`
  (`movetime`/`depth`), `stop`, `quit`
- Search runs on a background thread, so the engine stays responsive to `stop`/`isready` while
  thinking
- See `notes/uci_reference.md` for the full protocol and `plans/next_step.md` for what's still
  missing (`setoption`, `info` output, clock-based time management)

**GUI** (`ChessEngineGUI`)
- OpenGL/GLFW board rendering with piece sprites
- Click-to-move input, legal-move highlighting, and a promotion-piece picker
- Play against the built-in engine or another human on the same board

## Directory structure

```
.
├── CMakeLists.txt        # Build config; builds ChessEngineGUI (gui) and ChessEngineUCI (uci)
├── assets/                # Piece sprites, copied into build/ by CMake (ChessEngineGUI target only)
│
├── Engine/                # Core chess engine — no dependency on GUI or Controller
│   ├── include/           # BitBoard, MoveList, move generation, search, eval headers
│   └── src/
│
├── GUI/
│   ├── main.cpp            # GUI entry point: constructs gameController, calls run()
│   ├── include/            # glad, stb_image, shaders, textures
│   └── src/                # OpenGL/GLFW rendering and mouse-click handling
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

`Engine/`, `GUI/`, and `Controller/` each have their own independent `include/`
and `src/`. Other top-level files/folders (`notes/`, `plans/`, `concurrency/`,
`answers.txt`, etc.) are scratch/dev notes and are not part of the build.

## Requirements

- C++20 compiler
- CMake >= 3.10
- `glfw3` for the GUI build only (macOS: `brew install glfw`)
- macOS (CMake links `-framework OpenGL` for the GUI build)

## Build

A single configure builds both front-ends as separate executables:
`build/ChessEngineGUI` (GUI) and `build/ChessEngineUCI` (UCI). They share
`Engine/`/`Controller/` sources, compiled separately per target so
`gameController`'s `#ifdef BUILD_GUI` sections compile in for `ChessEngineGUI`
and out for `ChessEngineUCI`.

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

Build just one target:

```sh
make ChessEngineGUI    # GUI only
make ChessEngineUCI    # UCI only
```

## Running

```sh
# GUI
./build/ChessEngineGUI

# UCI (can be driven by hand, or by any UCI-compatible GUI/tool)
printf 'uci\nisready\nposition startpos\ngo movetime 1000\nquit\n' | ./build/ChessEngineUCI
```
