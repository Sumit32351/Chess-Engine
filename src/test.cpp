#include <iostream>
#include <fstream>
#include "lookup.h"
#include "perft.h"

int main(){
    std::ifstream file("test_suite/test1.txt");
    if (!file.is_open()) {
        std::cerr << "Error: Could not open the file!\n";
        return 1;
    }else{
        std::cout<< "Successfully opened the file\n";
    }

    LOOKUP::init();
    std::string line;
    
    BitBoard board;
    board.init();
    int i=0;
    std::vector<std::string> testcases;
    while (std::getline(file, line)){
        testcases.push_back(line);
    }

    while(i<5){
        std::cout<< "For i = "<<i<< std::endl;
        for (auto test : testcases){
            board.load_fen(test);
            std::cout<< perft(i , board)<< std::endl;
        }
        std::cout<<std::endl;
        i++;
    }


    std::cout<<"Test loop ended\n";
    file.close();
    return 0;
}