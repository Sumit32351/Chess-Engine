#include <iostream>
#include "perft.h"
#include "moveGenerator.h"


uint64_t perft(int depth, BitBoard& board) {
    // Base Case: If we reach the target depth, this is 1 valid leaf node.
    if (depth <= 0) 
        return 1ULL;
    

    MoveList list;
    GenerateMoves(board, list); // Fill the pseudo-legal moves
    uint64_t nodes = 0;
    std::cout<< "movelist generated\n";
    for (int i = 0; i < list.size(); ++i) {
        
        uint16_t move = list[i] ;
        
        // 1. Make the move. If it leaves our King in check, MakeMove undoes it 
        // internally and returns false. We just skip it.
        if (!board.MakeMove(move)) {
            continue; 
        }
        
        // 2. Recursively count nodes for the next depth
        nodes += perft(depth - 1, board);
        
        // 3. Undo the move to restore the board state
        board.UnMakeMove(move);
    }

    return nodes;
}

void perft_divide(int depth, BitBoard& board) {
    if (depth == 0) return;

    MoveList list;
    GenerateMoves(board, list);
    uint64_t total_nodes = 0;

    std::cout << "Perft Divide Depth " << depth << "\n";

    for (int i = 0; i < list.size(); ++i) {
        uint16_t move = list[i];
        
        if (!board.MakeMove(move)) continue;
        
        uint64_t branch_nodes = perft(depth - 1, board);
        board.UnMakeMove(move);
        
        // Print the move in standard algebraic notation (e.g., e2e4)
        print_move(move); 
        std::cout << ": " << branch_nodes << "\n";
        
        total_nodes += branch_nodes;
    }

    std::cout << "\nTotal Nodes: " << total_nodes << "\n";
}