#include <iostream>
#include <string>
#include <vector>
#include <thread>

#include <movelist.h>
#include "bitboard.h"
#include "engine.h"

// BUILD_GUI is defined only when compiling this source into the ChessEngine
// (gui) target, not ChessEngineUCI - see CMakeLists.txt.
#ifdef BUILD_GUI
#include <userInterface.h>
#endif

// options for go command
// Records what the GUI actually sent; go() turns it into a time budget.
struct GoLimits{

    long long wtime = -1, btime = -1;   // ms left on each clock, -1 = not given
    long long winc = 0, binc = 0;       // increment per move in ms
    int movestogo = 0;                  // moves to the next time control, 0 = sudden death
    long long movetime = -1;            // exact ms for this move, -1 = not given
    int depth = -1;                     // plies of nominal search (without quiescence), -1 = not given
    bool infinite = false;              // search until `stop`

};


class gameController{
private:

    // Centralized board manager
    BitBoard B;

#ifdef BUILD_GUI
    UserInterface U;
#endif

    Engine E;
    GAME_STATUS status = RUNNING;

    const Color bot;

    std::thread searchThread; // owns the background search go() spawns; joined in ~gameController and before each new go()

    // selected piece related data
    Square fromSquare = NO_SQUARE;


    MoveList allValidMoves; //every legal move for the side to move in the current position, once per ply
    MoveList validMoves; // an array showing possible valid moves by the selected piece


    // pending promotion-piece selection
    bool awaitingPromotion = false;
    Square promotionSquare = NO_SQUARE;   // destination square of the pending promotion
    MoveList promotionMoves;              // the candidate flagged moves for that destination

#ifdef BUILD_GUI
    PieceType promotionChoiceForClick(Square clicked) const;
#endif

    void print_previous_move();

    // stops the running search (if any) and joins its thread
    void stopSearch();
    
public:
    gameController(Color botColour) : bot(botColour){
#ifdef BUILD_GUI
        // The GUI has no Threads option, so it keeps searching on every core.
        E.setThreads(std::thread::hardware_concurrency());
#endif
        B.init();
        refreshAllValidMoves();
    }

    // UCI mode: no fix engine colour, the engine always plays whichever
    // side is to move in the position the GUI sent.
    gameController() : gameController(NO_COLOR) {}

    ~gameController();

#ifdef BUILD_GUI
    void run();

    bool userActionIsValid();

    // false if move was selecting a piece, true if move a piece
    void manifestUserAction();

    // resolves the second click of a promotion (piece choice or cancel)
    void resolvePromotionSelection();
#endif

    void updateGameStatus();

    // regenerates allValidMoves for the current position (call after every move)
    void refreshAllValidMoves();

    const MoveList& getAllValidMoves() const { return allValidMoves; }

    
    //     UCI API  //
    // currenlty only essential commands
    
    void uci();

    void isReady();

    // setoption name <name> value <value>
    void setOption(const std::string& name, const std::string& value);

    void reset();

    void move(const std::vector<std::string>& moves_made, const std::string& fen);

    // uci long algebric move -> uin16_t move
    uint16_t parseMove(const std::string& move);

    // searches under the given limits, prints one `bestmove` line
    void go(const GoLimits& limits);

    // packed move -> UCI long algebraic
    static std::string moveToUci(uint16_t move);

};
