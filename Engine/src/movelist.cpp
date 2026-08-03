#include <cstdlib>
#include <movelist.h>


MoveList::MoveList() : m_count(0) {}
    
void MoveList::push_back(uint16_t move){
    m_moves[m_count++] = move;
}

int MoveList::size() const {
    return m_count;
}
    
void MoveList::clear(){
    m_count = 0;
}

uint16_t MoveList::operator[](int index) const {
    return m_moves[index];
}

uint16_t& MoveList::operator[](int index) {
    return m_moves[index];
}
    
uint16_t* MoveList::begin() { 
    return &m_moves[0]; 
}

uint16_t* MoveList::end() { 
    return &m_moves[0]+ m_count; 
}

const uint16_t* MoveList::begin() const { 
    return &m_moves[0]; 
}

const uint16_t* MoveList::end() const{ 
    return &m_moves[0]+ m_count; 
}  

bool MoveList::containsMove(uint16_t move) const{
    for(int i=0; i<m_count; ++i){
        if(move == m_moves[i]) return true;
    }

    return false;
}

// notice containsMove must be used before this
uint16_t MoveList::findMove(uint16_t move) const{
    for(int i=0; i<m_count; ++i){
        if(move == m_moves[i]) return m_moves[i];
    }
    return 0;
}


bool MoveList::containsUnflaggedMove(uint16_t move) const{
    for(int i=0; i<m_count; ++i){
        if(m_moves[i] >> 4 == move >> 4) return true;
    }
    return false;
}

// notice containsUnflaggedMove must be used before this
uint16_t MoveList::findUnflaggedMove(uint16_t move) const{
    for(int i=0; i<m_count; ++i){
        if(move >> 4 == m_moves[i] >> 4) return m_moves[i];
    }
    return 0;
}
    