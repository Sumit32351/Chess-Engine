#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <thread>

#include <gameController.h>
#include <lookup.h>

void activateController(){
   
    // Fills the magic-bitboard attack tables. Nothing may generate moves before this.
    LOOKUP::init();

    std::string line;
    gameController C;


    while(std::getline(std::cin, line)){
        std::istringstream iss(line);
        std::string cmd;

        iss >> cmd;

        if(cmd == "uci")
        {
            C.uci();
        }
        else if(cmd == "debug")
        {
            
        }
        else if(cmd == "isready")
        {
            C.isReady();
        }
        else if(cmd == "ucinewgame")
        {
            C.reset();
        }
        else if(cmd == "position")
        {
            std::string position;
            iss >> position;
            std::string fen;

            if(position == "startpos"){
                fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

                // consume the "moves" keyword if present
                std::string token;
                iss >> token;
            }
            else
            {
                // A FEN is six space-separated fields, accumulate until the "moves" keyword or end of line.

                std::string field;
                while(iss >> field && field != "moves"){
                    if(!fen.empty())
                        fen += ' ';
                    fen += field;
                }
            }

            std::vector<std::string> moves_made;
            std::string move;

            while(iss >> move)
                moves_made.push_back(move);

            C.move(moves_made, fen);

        }

        else if(cmd == "go")

        {
            // Parameters arrive in any order
            // Unrecognised tokens are skipped, not rejected 
            // One `bestmove` has to come back out.
            
            GoLimits limits;

            std::string option;
            while(iss >> option){
                std::string value;

                if(option == "wtime"){
                    iss >> value;
                    // not used yet - needs time management
                }
                else if(option == "btime"){
                    iss >> value;
                }
                else if(option == "winc")
                {
                    iss >> value;
                }
                else if(option == "binc")
                {
                    iss >> value;

                }
                else if(option == "movestogo")
                {
                    iss >> value;
                }
                else if(option == "depth")
                {
                    if(iss >> value)
                        limits.depth = std::stoi(value);
                }
                else if(option == "nodes")
                {
                    iss >> value;
                }
                else if(option == "mate")
                {
                    iss >> value;

                }
                else if(option == "movetime")
                {
                    if(iss >> value)
                        limits.movetime = std::stoll(value);
                }
                else if(option == "infinite")
                {

                }
                else if(option == "ponder")
                {

                }
                else
                {

                }

            }

            C.go(limits);

        }
        else if(cmd == "stop")
        {
            //add the function to immediately stop search and return the currently best move
            stop.store(true, std::memory_order_relaxed);
            
        }
        else if(cmd == "quit")
        {

            break;
        }
    }
    

};

int main(){
    activateController();
}