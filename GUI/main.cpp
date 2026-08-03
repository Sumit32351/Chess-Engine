#include "gameController.h"
#include "lookup.h"
#include <iostream>

using namespace std;

int main(){
    LOOKUP::init();
    gameController G(BLACK);
    G.run();
    return 0;
}