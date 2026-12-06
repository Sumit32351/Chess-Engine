// Self-contained perft correctness test.
//
// Move-generation bugs show up as wrong node counts, so every position here is
// checked against the reference values from the Chess Programming Wiki
// (https://www.chessprogramming.org/Perft_Results). The program exits non-zero
// on any mismatch, which is what CTest and CI key off.

#include <cstdint>
#include <iostream>
#include <vector>

#include "bitboard.h"
#include "lookup.h"
#include "perft.h"

namespace {

struct PerftCase {
    const char* name;
    const char* fen;
    std::vector<uint64_t> nodes;   // nodes[d - 1] == perft(d)
};

const std::vector<PerftCase> CASES = {
    {"startpos",
     "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
     {20, 400, 8902, 197281, 4865609}},
    {"kiwipete (castling, pins, en passant)",
     "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
     {48, 2039, 97862, 4085603}},
    {"position 3 (en passant, discovered checks)",
     "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
     {14, 191, 2812, 43238, 674624}},
    {"position 4 (promotions, castling through check)",
     "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
     {6, 264, 9467, 422333}},
    {"position 5 (promotion with capture)",
     "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
     {44, 1486, 62379, 2103487}},
    {"position 6 (middlegame)",
     "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
     {46, 2079, 89890, 3894594}},
};

}  // namespace

int main() {
    LOOKUP::init();

    int checks = 0;
    int failures = 0;

    for (const PerftCase& tc : CASES) {
        BitBoard board;
        board.init();

        for (size_t i = 0; i < tc.nodes.size(); ++i) {
            const int depth = static_cast<int>(i) + 1;

            board.load_fen(tc.fen);
            const uint64_t got = perft(depth, board);
            const bool pass = (got == tc.nodes[i]);

            ++checks;
            if (!pass) ++failures;

            std::cout << (pass ? "PASS " : "FAIL ") << tc.name << "  depth " << depth
                      << "  expected " << tc.nodes[i] << "  got " << got << "\n";
        }
    }

    std::cout << "\n" << checks << " perft checks, " << failures << " failure(s)\n";
    return failures == 0 ? 0 : 1;
}
