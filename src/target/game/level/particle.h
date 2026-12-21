#ifndef TARGET_GAME_LEVEL_PARTICLE_H
#define TARGET_GAME_LEVEL_PARTICLE_H

#include "target/game/level/pvector4.h"

struct LLNode;

struct particle
{
    LLNode* pNext;
    LLNode* pPrev;
    void* pad[2];
    PVector4 Pos;
    PVector4 Vel;
    PVector4 PrevPos;
    PVector4 PPrevPos;
};

#endif
