#include <iostream>
#include <fstream>
#include "lookup.h"
#include "perft.h"

int main(){
    std::ifstream file("test.txt");
    if (!file.is_open()) {
        std::cerr << "Error: Could not open the file!\n";
        return 1;
    }else{
        std::cout<< "Successfully opened the file\n";
    }

    LOOKUP::init();
    std::string line;
    
    BitBoard board;
    board.init_board();
    std::cout<<"Initilized bitboard\n";
    int i=0;
    while (std::getline(file, line)){
        i++;
        board.load_fen(line);
        std::cout<< perft(1, board)<< std::endl;
        std::cout<<i<< std::endl;
    }

    std::cout<<"Test loop ended\n";
    file.close();

    return 0;
}