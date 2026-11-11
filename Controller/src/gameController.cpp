#include "gameController.h"
#include <iostream>
#include <algorithm>

// Click-driven front-end. Compiled only into the ChessEngine (gui) target.
#ifdef BUILD_GUI

void gameController::run(){

    U.draw(B, fromSquare, validMoves, awaitingPromotion, promotionSquare, static_cast<Color>(B.turn));

    while(true){
        // manage the destructor for Game conrtoller(future necessary)
        if(U.shouldClose() || status != RUNNING)
            break;


        //continue the running game
        // note that after the move is made by any side, 
        // the checkGameStatus() runs thus, checks that a move is possible
        // therefore, any side will have atleast 1 valid move possible if they get a turn

        if(B.turn == bot){
            
            uint16_t move = E.getBestMove(B);
            B.MakeMove(move);
            U.draw(B, fromSquare , validMoves, awaitingPromotion, promotionSquare, static_cast<Color>(B.turn));
            B.push_move(move);
            refreshAllValidMoves();
            updateGameStatus();

            
            print_previous_move();

        }else{

            //listen if user did some action, reiterate if user did not do some action
            if(!U.listenToUserAction())
                continue;

            //resetListener for ui since we already entered decision loop
            U.resetListener();

            if(awaitingPromotion){
                resolvePromotionSelection();
            } else {
                //Invalid actions have no effect on board state
                if(!userActionIsValid())
                    continue;

                //std::cout<<"User action valid\n";
                manifestUserAction();
            }
            // std::cout<<"User made an action\n";

            U.draw(B, fromSquare, validMoves, awaitingPromotion, promotionSquare, static_cast<Color>(B.turn));
            refreshAllValidMoves();
            updateGameStatus();

        }
    }
}


bool gameController::userActionIsValid(){
    uint8_t clickedSquare = U.getClickedSquare();
    
    if(B.color[clickedSquare] == B.turn) 
        return true;

    if(fromSquare < 64){
        uint16_t unflaggedMove = (fromSquare << 10) | (clickedSquare <<4);

        if(validMoves.containsUnflaggedMove(unflaggedMove))
            return true;
        
    }

    return false;
}


// false if move was selecting a piece, true if move a piece
void gameController::manifestUserAction(){
    Square clickedSquare{U.getClickedSquare()};

    //Selecting a self color wil always laed to a selecting first square
    if(B.color[clickedSquare] == B.turn){
        fromSquare = clickedSquare;
        validMoves.clear();
        E.legalMovesForSquare(B, fromSquare, validMoves);
        return;
    }

    // if no square is chosen previously and then clicked square is not of same turn,
    // can't be played
    if(fromSquare == NO_SQUARE)
        return;


    uint16_t unflaggedMove = (fromSquare << 10) | (clickedSquare <<4);
    uint16_t move = validMoves.findUnflaggedMove(unflaggedMove);

    // Promotions always come in a group of (up to) 4 flagged variants for the
    // same from/to square - pause and let the player pick instead of guessing.
    if((move & flag_mask) >= PROMOTE_TO_KNIGHT){
        promotionMoves.clear();
        for(int i = 0; i < validMoves.size(); ++i){
            if((validMoves[i] & (from_mask | to_mask)) == unflaggedMove)
                promotionMoves.push_back(validMoves[i]);
        }
        promotionSquare = clickedSquare;
        awaitingPromotion = true;
        return;
    }

    if(B.MakeMove(move)){
        fromSquare = NO_SQUARE;
        validMoves.clear();

        B.push_move(move);
        print_previous_move();
    }

}

PieceType gameController::promotionChoiceForClick(Square clicked) const{
    static const PieceType order[4] = {QUEEN, ROOK, BISHOP, KNIGHT};

    int col = promotionSquare % 8;
    if(clicked % 8 != col)
        return NONE;

    int destRow = promotionSquare / 8;
    int clickedRow = clicked / 8;
    int offset = (B.turn == WHITE) ? (destRow - clickedRow) : (clickedRow - destRow);

    if(offset < 0 || offset > 3)
        return NONE;

    return order[offset];
}

void gameController::resolvePromotionSelection(){
    Square clickedSquare{U.getClickedSquare()};
    PieceType chosen = promotionChoiceForClick(clickedSquare);

    if(chosen != NONE){
        for(int i = 0; i < promotionMoves.size(); ++i){
            Flag flag = static_cast<Flag>(promotionMoves[i] & flag_mask);
            PieceType flagPiece = NONE;

            switch(flag){
                case PROMOTE_TO_QUEEN:
                case CAPTURE_PROMOTE_TO_QUEEN:
                    flagPiece = QUEEN; break;
                case PROMOTE_TO_ROOK:
                case CAPTURE_PROMOTE_TO_ROOK:
                    flagPiece = ROOK; break;
                case PROMOTE_TO_BISHOP:
                case CAPTURE_PROMOTE_TO_BISHOP:
                    flagPiece = BISHOP; break;
                case PROMOTE_TO_KNIGHT:
                case CAPTURE_PROMOTE_TO_KNIGHT:
                    flagPiece = KNIGHT; break;
                default:
                    break;
            }

            if(flagPiece == chosen){
                B.MakeMove(promotionMoves[i]);
                break;
            }
        }
    }

    // Whether resolved or cancelled (click landed outside the menu), the
    // pending selection is done and the piece is deselected either way.
    awaitingPromotion = false;
    fromSquare = NO_SQUARE;
    validMoves.clear();
    promotionMoves.clear();
}

#endif // BUILD_GUI


gameController::~gameController(){
    stopSearch(); // stop for quit() reason
}


// Ends any search still running and waits for its `bestmove` to be printed.
void gameController::stopSearch(){
    stop.store(true, std::memory_order_relaxed);

    if(searchThread.joinable())
        searchThread.join();
}


// Milliseconds held back from every movetime so that it covers pipe latency and the thread join.
static const long long MOVE_OVERHEAD_MS = 30;

// With no `movestogo`, assume the game lasts this many more moves.
static const int DEFAULT_MOVES_TO_GO = 25;

// The hard limit (search aborted mid-iteration) is this many times the soft one
// (no new iteration started), so an iteration that is nearly done can finish.
static const long long HARD_LIMIT_FACTOR = 3;


void gameController::uci(){

    B.init();

    std::cout << "id name SMW 1.0"<< std::endl;
    std::cout << "id author SMW fan"<< std::endl;
    std::cout << "option name Threads type spin default 1 min 1 max 256" << std::endl;
    std::cout << "option name Hash type spin default 64 min 1 max 4096" << std::endl;
    std::cout << "uciok"<< std::endl;

    return;
}


void gameController::setOption(const std::string& name, const std::string& value){

    stopSearch(); // options must not change under a running search

    try{
        if(name == "Threads")
            E.setThreads(static_cast<size_t>(std::clamp(std::stoi(value), 1, 256)));
        else if(name == "Hash")
            E.setHashMB(static_cast<size_t>(std::clamp(std::stoi(value), 1, 4096)));
    }
    catch(const std::exception&){
        std::cerr << "bad value for option " << name << ": " << value << std::endl;
    }

}


void gameController::isReady(){

    std::cout << "readyok" << std::endl;
    return;
}


void gameController::reset(){
    stopSearch(); // the search must not be running while the board changes

    E.newGame();
    B.init();
    status = RUNNING;

    fromSquare = NO_SQUARE;
    validMoves.clear();

    awaitingPromotion = false;
    promotionSquare = NO_SQUARE;
    promotionMoves.clear();

    refreshAllValidMoves();

}


void gameController::move(const std::vector<std::string>& moves_made, const std::string& fen){

    stopSearch(); // the search must not be running while the board changes

    B.load_fen(fen);
    
    // Each move has to be resolved against the position as it stands *after* the
    // previous one, so allValidMoves is refreshed every step rather than once.
    for(const std::string& played : moves_made){
        refreshAllValidMoves();

        uint16_t m = parseMove(played);

        // An unrecognised move means the rest of the list is meaningless too, and
        // MakeMove(0) would play "a1a1" and silently corrupt the board.
        if(m == 0){
            std::cerr << "unrecognised move in position command: " << played << std::endl;
            break;
        }

        B.MakeMove(m);
        B.push_move(m);

    }

    refreshAllValidMoves();

}


uint16_t gameController::parseMove(const std::string& move){

    // compare the all valid moves with current move and then return that move
    for(int i = 0; i < allValidMoves.size(); ++i){
        if(moveToUci(allValidMoves[i]) == move)
            return allValidMoves[i];
    }

    return 0;

}


std::string gameController::moveToUci(uint16_t move){
    if(move == 0)
        return "0000";

    uint8_t from = (move & from_mask) >> 10, to = (move & to_mask) >> 4;

    std::string uci;
    uci += static_cast<char>('a' + (from & 7));
    uci += static_cast<char>('1' + (from >> 3));
    uci += static_cast<char>('a' + (to & 7));
    uci += static_cast<char>('1' + (to >> 3));

    switch(move & flag_mask){

        case PROMOTE_TO_QUEEN: 

        case CAPTURE_PROMOTE_TO_QUEEN:  
            uci += 'q'; 
            break;

        case PROMOTE_TO_ROOK:   

        case CAPTURE_PROMOTE_TO_ROOK:   
            uci += 'r'; 
            break;

        case PROMOTE_TO_BISHOP: 
        
        case CAPTURE_PROMOTE_TO_BISHOP: 
            uci += 'b'; 
            break;

        case PROMOTE_TO_KNIGHT: 
        
        case CAPTURE_PROMOTE_TO_KNIGHT: 
            uci += 'n'; 
            break;

        default: 
            break;
    }

    return uci;
}


void gameController::go(const GoLimits& limits){

    // Nothing to search 
    if(allValidMoves.size() == 0){
        std::cout << "bestmove 0000" << std::endl;
        return;
    }


    if(searchThread.joinable())
        searchThread.join(); // clear out the previous (already-finished) search

    stop.store(false, std::memory_order_relaxed); // reset at main thread

    size_t depth = limits.depth > 0 ? static_cast<size_t>(limits.depth) : MAX_PLY;

    long long myTime = (B.turn == WHITE) ? limits.wtime : limits.btime;
    long long myInc  = (B.turn == WHITE) ? limits.winc  : limits.binc;

    // soft: no new iteration is started after this. hard: the search is aborted.
    long long soft, hard;

    if(limits.movetime > 0){
        // the GUI asked for this much, so use all of it
        hard = limits.movetime - MOVE_OVERHEAD_MS;
        soft = hard;
    }
    else if(!limits.infinite && myTime >= 0){
        int movesToGo = limits.movestogo > 0 ? limits.movestogo : DEFAULT_MOVES_TO_GO;

        soft = myTime / movesToGo + myInc * 3 / 4;
        hard = std::min(soft * HARD_LIMIT_FACTOR, myTime - MOVE_OVERHEAD_MS); // never spend the whole clock
        soft = std::min(soft, hard);
    }
    else{
        // `go depth N` / `go infinite` / bare `go` - only depth or `stop` ends it
        hard = soft = static_cast<long long>(NO_TIME_LIMIT);
    }

    hard = std::max(hard, 1LL);
    soft = std::max(soft, 1LL);

    // The search gets its own copy of the board, so it never shares B with the
    // main thread that keeps reading commands.
    searchThread = std::thread([this, root = B, depth, soft, hard]() mutable {
        uint16_t best = E.getBestMove(root, static_cast<size_t>(hard), depth, static_cast<size_t>(soft));
        std::cout << "bestmove " << moveToUci(best) << std::endl;
    });

}


// Helper functions
void gameController::updateGameStatus(){

    status = E.checkGameStatus(B);

}

void gameController::refreshAllValidMoves(){

    allValidMoves.clear();
    E.allLegalMoves(B, allValidMoves);

}

void gameController::print_previous_move(){

    uint16_t move = B.get_previous_move();
    uint8_t from = (move & from_mask)>>10, to = (move & to_mask)>>4;

    std::cout << Color_names[1-B.turn]<<" "; // Since makemove flips a turn and we are printing previous move
    std::cout<< static_cast<char>('A' + from/8)<< (from%8 + 1)<< " -> ";
    std::cout << static_cast<char>('A' + to/8) << (to%8 + 1) << std::endl;

}