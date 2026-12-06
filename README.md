# Chess Engine

[![CI](https://github.com/Sumit32351/Chess-Engine/actions/workflows/ci.yml/badge.svg)](https://github.com/Sumit32351/Chess-Engine/actions/workflows/ci.yml)

A bitboard-based chess engine that speaks the UCI (Universal Chess Interface)
protocol over stdin/stdout, so it can be played through any UCI-compatible GUI
(Cute Chess, Arena, etc.) or driven by hand from a terminal.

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
- Lazy SMP: parallel search across multiple CPU cores, with thread-local node counters to
  avoid cache contention
- Draw detection: threefold repetition, insufficient material, and the fifty-move rule
- Per-search diagnostics: depth reached, node count, nps, effective branching factor, TT hit
  rate, first-move-cutoff rate

**UCI protocol**
- Commands: `uci`, `isready`, `ucinewgame`, `setoption`, `position` (startpos/FEN + move
  list), `go`, `stop`, `quit`
- `go` options: `wtime`/`btime`, `winc`/`binc`, `movestogo`, `movetime`, `depth`, `infinite`
- Clock-based time management: turns the clock into a soft and hard limit per move and never
  spends more than half the remaining time
- Options: `Threads` (default 1) and `Hash` (transposition table size)
- Prints `info` lines during search (depth, score cp/mate, nodes, nps, time, pv)
- Search runs on a background thread, so the engine stays responsive to `stop`/`isready` while
  thinking
- Illegal or unrecognised moves in a `position` command are rejected instead of corrupting
  the board
- See `uci/reference.md` for the protocol reference

## Directory structure

```
.
├── CMakeLists.txt        # Build config; builds the single `engine` executable
│
├── Engine/                # Core chess engine — no dependency on Controller or uci
│   ├── include/           # BitBoard, MoveList, move generation, search, eval headers
│   ├── src/
│   └── tests/             # Perft correctness harness
│
├── Controller/            # Glue layer: owns BitBoard + Engine, handles UCI commands,
│   ├── include/           #   time management and the background search thread
│   └── src/
│
└── uci/
    ├── src/main.cpp       # Entry point: reads stdin, drives gameController
    └── reference.md       # UCI protocol reference
```

`Engine/` and `Controller/` each have their own independent `include/` and `src/`.
Other top-level files and folders (`notes/`, `plans/`, `concurrency/`, `books/`,
`answers.txt`, etc.) are scratch/dev notes and are not part of the build.

## Requirements

- C++20 compiler
- CMake >= 3.10

## Build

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

This produces `build/engine`. The default build type is Release.

## Running

Point any UCI-compatible GUI at `build/engine`, or drive it by hand:

```sh
printf 'uci\nisready\nposition startpos\ngo movetime 1000\nquit\n' | ./build/engine
```

Example with options and a clock:

```sh
printf 'uci\nsetoption name Threads value 4\nsetoption name Hash value 128\nisready\nposition startpos moves e2e4 e7e5\ngo wtime 60000 btime 60000 winc 1000 binc 1000\n' | ./build/engine
```

## Strength

Measured by playing Stockfish limited to fixed `UCI_Elo` levels (300 games, 5+0.05, 1 thread,
64 MB hash, colour-reversed pairs from `8moves_v3`), engine version `39c0d90`:

| Stockfish UCI_Elo | Result (W-L-D) | Elo difference | Implied rating |
|---|---|---|---|
| 1600 | 59-31-10 | +100 ± 68 | 1700 |
| 1800 | 50-38-12 | +42 ± 65 | 1842 |
| 2000 | 35-49-16 | -49 ± 64 | 1951 |

Roughly **1800 Elo** (±40) on Stockfish's `UCI_Elo` scale. That scale is calibrated for longer
time controls, so treat it as an estimate and not a CCRL rating.

Reproduce with `scripts/elo_gauntlet.sh` (needs `cutechess-cli`, Stockfish and an opening book;
see the header of the script for the options).

## Testing

Move generation is verified with perft: `Engine/tests/perft_test.cpp` checks node counts for the
standard reference positions (start position, Kiwipete and positions 3-6 from the Chess
Programming Wiki) against known-good values and exits non-zero on any mismatch.

```sh
ctest --test-dir build --output-on-failure
```

CI (`.github/workflows/ci.yml`) builds on Linux and macOS, runs the perft tests, and smoke-tests
the UCI loop on every push and pull request.
