#include <iostream>
#include <fstream>
#include <chrono>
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
    std::cout<< "Successfully initialized tables\n";
    int i=0;
    std::vector<std::string> testcases;
    while (std::getline(file, line)){
        testcases.push_back(line);
    }

    // while(i<5){
    //     std::cout<< "For i = "<<i<< std::endl;
    //     for (auto test : testcases){
    //         board.load_fen(test);
    //         std::cout<< perft(i , board)<< std::endl;
    //     }
    //     std::cout<<std::endl;
    //     i++;
    // }

    uint64_t totalNodes = 0;
    long long totalMs = 0;

    for(int i=0; i<testcases.size(); ++i){
        uint64_t nodesAtDepth[6];
        long long msAtDepth[6];

        for(int j=0; j<6; ++j){
            board.load_fen(testcases[i]);
            auto start = std::chrono::steady_clock::now();
            nodesAtDepth[j] = perft(j , board);
            auto end = std::chrono::steady_clock::now();
            msAtDepth[j] = std::chrono::duration_cast<std::chrono::milliseconds>(end-start).count();
            std::cout<< nodesAtDepth[j]<< " ";
        }
        std::cout<<std::endl;

        // nps line kept separate from the raw node-count line above so the
        // counts stay diffable against reference perft values.
        std::cout<<"  nps: ";
        for(int j=0; j<6; ++j){
            uint64_t nps = msAtDepth[j] > 0 ? nodesAtDepth[j] * 1000 / msAtDepth[j] : nodesAtDepth[j];
            std::cout<< nps << " ";
        }
        std::cout<<std::endl;

        totalNodes += nodesAtDepth[5];
        totalMs += msAtDepth[5];
    }

    uint64_t overallNps = totalMs > 0 ? totalNodes * 1000 / totalMs : totalNodes;
    std::cout<<"Test loop ended\n";
    std::cout<<"Depth-5 totals -> nodes: "<<totalNodes<<"  time: "<<totalMs<<"ms  nps: "<<overallNps<<std::endl;
    file.close();
    return 0;
}
