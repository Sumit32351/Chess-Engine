#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <thread>

#include <gameController.h>
#include <lookup.h>


void activateController(){
   
    LOOKUP::init();
    gameController C;

    std::string line;
    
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

        else if(cmd == "setoption")
        {
            // setoption name <name, may contain spaces> value <value>
            std::string token, name, value;
            iss >> token; // "name"

            while(iss >> token && token != "value"){
                if(!name.empty())
                    name += ' ';
                name += token;
            }

            iss >> value;

            C.setOption(name, value);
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

                // consume the "moves" keyword 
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
                moves_made.emplace_back(move);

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
                    if(iss >> value)
                        limits.wtime = std::stoll(value);
                }
                else if(option == "btime"){
                    if(iss >> value)
                        limits.btime = std::stoll(value);
                }
                else if(option == "winc")
                {
                    if(iss >> value)
                        limits.winc = std::stoll(value);
                }
                else if(option == "binc")
                {
                    if(iss >> value)
                        limits.binc = std::stoll(value);
                }
                else if(option == "movestogo")
                {
                    if(iss >> value)
                        limits.movestogo = std::stoi(value);
                }
                else if(option == "depth")
                {
                    if(iss >> value)
                        limits.depth = std::stoi(value);
                }
                else if(option == "nodes")
                {
                    iss >> value;   // not supported yet
                }
                else if(option == "mate")
                {
                    iss >> value;   // not supported yet
                }
                else if(option == "movetime")
                {
                    if(iss >> value)
                        limits.movetime = std::stoll(value);
                }
                else if(option == "infinite")
                {
                    limits.infinite = true;
                }
                else
                {
                    // ponder / searchmoves / unknown tokens are skipped
                }

            }

            C.go(limits);

        }
        else if(cmd == "stop")
        {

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