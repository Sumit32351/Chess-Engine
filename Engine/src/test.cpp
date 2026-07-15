/*
        This file's code was entirely written by AI.
*/

#include "lookup.h"
#include "bitboard.h"
#include "moveGenerator.h"
#include "perft.h"
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>

using namespace std;

struct PerftCase {
    string fen;
    vector<int64_t> nodesByDepth; // nodesByDepth[d] == perft(d, position), -1 = unknown/not tested
};

// loads both into the same PerftCase shape as loadPerftCases, with a fixed
// 0..maxDepthSlot array per position where any depth not present in that
// line's answer is left as -1.
static vector<PerftCase> loadSparsePerftCases(const string& fenPath, const string& answerPath, int maxDepthSlot){
    vector<PerftCase> cases;

    ifstream fenFile(fenPath);
    ifstream answerFile(answerPath);
    if(!fenFile.is_open()){
        cerr << "Could not open " << fenPath << "\n";
        return cases;
    }
    if(!answerFile.is_open()){
        cerr << "Could not open " << answerPath << "\n";
        return cases;
    }

    string fenLine, answerLine;
    while(getline(fenFile, fenLine) && getline(answerFile, answerLine)){
        if(fenLine.empty())
            continue;

        PerftCase tc;
        tc.fen = fenLine;
        tc.nodesByDepth.assign(maxDepthSlot + 1, -1);

        size_t start = 0;
        while(start < answerLine.size()){
            size_t end = answerLine.find(';', start);
            string token = answerLine.substr(start, end == string::npos ? string::npos : end - start);

            size_t first = token.find_first_not_of(" \t");
            size_t last = token.find_last_not_of(" \t");
            if(first != string::npos){
                token = token.substr(first, last - first + 1);

                // token now looks like "D4 1035"
                size_t space = token.find(' ');
                if(token.size() > 1 && token[0] == 'D' && space != string::npos){
                    int depth = stoi(token.substr(1, space - 1));
                    int64_t value = stoll(token.substr(space + 1));
                    if(depth >= 0 && depth <= maxDepthSlot)
                        tc.nodesByDepth[depth] = value;
                }
            }

            if(end == string::npos)
                break;
            start = end + 1;
        }

        cases.push_back(move(tc));
    }

    return cases;
}


// Tests every depth <= maxDepth that isn't -1 (unknown/not provided) for each
// position, not just the deepest one - shallow depths are essentially free
// next to the deepest one, so this is free extra coverage.
static int runPerftSuite(const vector<PerftCase>& cases, int maxDepth, const string& label){
    int failures = 0;
    int ran = 0;

    for(size_t i = 0; i < cases.size(); ++i){
        const PerftCase& tc = cases[i];
        BitBoard board;
        bool loaded = false;

        for(int depth = 0; depth < static_cast<int>(tc.nodesByDepth.size()) && depth <= maxDepth; ++depth){
            int64_t exp = tc.nodesByDepth[depth];
            if(exp < 0)
                continue;

            if(!loaded){
                board.load_fen(tc.fen);
                loaded = true;
            }

            uint64_t got = perft(depth, board);
            bool pass = (got == static_cast<uint64_t>(exp));
            ran++;

            cout << (pass ? "PASS " : "FAIL ") << label << " position" << (i+1)
                      << " depth=" << depth
                      << " expected=" << exp
                      << " got=" << got << "\n";

            if(!pass) failures++;
        }
    }

    cout << label << ": ran " << ran << " check(s), " << failures << " failure(s)\n";
    return failures;
}

const int NUM_SUITES = 5; 
const int SUITE_MAX_DEPTH_SLOT = 8; 

// Kept low on purpose to avoid  large time lapse
const int SUITE_MAX_TESTED_DEPTH = 4;

int main(){
    auto start = chrono::steady_clock::now();
    LOOKUP::init();
    int perftFailures = 0;
    bool anyLoaded = false;

    for(int suite = 1; suite <= NUM_SUITES; ++suite){
        string fenPath = "test_suite/test" + to_string(suite) + ".txt";
        string answerPath = "test_suite/answer" + to_string(suite) + ".txt";

        vector<PerftCase> cases = loadSparsePerftCases(fenPath, answerPath, SUITE_MAX_DEPTH_SLOT);
        if(cases.empty())
            continue;
        anyLoaded = true;

        string label = "suite" + to_string(suite);

        cout << "== perft " << label << " (GenerateMoves + MakeMove/UnMakeMove) ==\n";
        perftFailures += runPerftSuite(cases, SUITE_MAX_TESTED_DEPTH, label);
    }

    if(!anyLoaded){
        cerr << "No test cases loaded - run this from build/\n";
        return 1;
    }

    int totalFailures = perftFailures;
    cout << (totalFailures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED")
              << " (" << totalFailures << " failing case(s))\n";
    auto end = chrono::steady_clock::now();
    std::cout << "Total time taken to execute all testcases : "<<chrono::duration_cast<chrono::milliseconds>(end-start).count()<< endl;
    return totalFailures == 0 ? 0 : 1;
}