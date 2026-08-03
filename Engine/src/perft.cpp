#include <iostream>
#include <perft.h>
#include <moveGenerator.h>
#include <movelist.h>


uint64_t perft(int depth, BitBoard& board) {
    // Base Case: If we reach the target depth, this is 1 valid leaf node.
    if (depth <= 0) 
        return 1ULL;
    

    MoveList list;
    GenerateMoves(board, list); // Fill the pseudo-legal moves
    uint64_t nodes = 0;
    for (int i = 0; i < list.size(); ++i) {    
        uint16_t move = list[i];
        
        // 1. Make the move. If it leaves our King in check, MakeMove undoes it 
        // internally and returns false. We just skip it.
        if (!board.MakeMove(move)) 
            continue; 
        
        
        // 2. Recursively count nodes for the next depth
        nodes += perft(depth - 1, board);
        
        // 3. Undo the move to restore the board state
        board.UnMakeMove(move);
    }
    list.clear();
    return nodes;
}

void perft_divide(int depth, BitBoard& board) {
    if (depth == 0) return;

    MoveList list;
    GenerateMoves(board, list);
    uint64_t total_nodes = 0;

    std::cout << "Perft Divide Depth " << depth << "\n";

    // DEBUG: Save the exact state of the board before the loop
    uint64_t orig_pieces_white = board.PIECES[1];
    uint64_t orig_pieces_black = board.PIECES[0];
    uint8_t orig_castling = board.castling_rights;

    for (int i = 0; i < list.size(); ++i) {
        uint16_t move = list[i];
        
        if (!board.MakeMove(move)) continue;
        
        uint64_t branch_nodes = perft(depth - 1, board);
        board.UnMakeMove(move);
        
        // DEBUG: Verify the board was restored correctly
        if (board.PIECES[1] != orig_pieces_white || 
            board.PIECES[0] != orig_pieces_black ||
            board.castling_rights != orig_castling) {
            
            std::cout << "\n====================================\n";
            std::cout << "BUG FOUND! UnMakeMove failed on move: ";
            print_move(move);
            std::cout << "Board state was corrupted!\n";
            std::cout << "====================================\n";
            break; // Stop here so we can investigate this specific move
        }

        print_move(move); 
        std::cout << ": " << branch_nodes << "\n";
        total_nodes += branch_nodes;
    }

    std::cout << "\nTotal Nodes: " << total_nodes << "\n";
}


// void perft_divide(int depth, BitBoard& board) {
//     if (depth == 0) return;

//     MoveList list;
//     GenerateMoves(board, list);
//     uint64_t total_nodes = 0;

//     std::cout << "Perft Divide Depth " << depth << "\n";

//     for (int i = 0; i < list.size(); ++i) {
//         uint16_t move = list[i];
        
//         if (!board.MakeMove(move)) continue;
        
//         uint64_t branch_nodes = perft(depth - 1, board);
//         board.UnMakeMove(move);
        
//         // Print the move in standard algebraic notation (e.g., e2e4)
//         print_move(move); 
//         std::cout << ": " << branch_nodes << "\n";
        
//         total_nodes += branch_nodes;
//     }

//     std::cout << "\nTotal Nodes: " << total_nodes << "\n";
// }