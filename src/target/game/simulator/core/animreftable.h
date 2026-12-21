#ifndef TARGET_GAME_SIMULATOR_CORE_ANIMREFTABLE_H
#define TARGET_GAME_SIMULATOR_CORE_ANIMREFTABLE_H

#include "common/base/core/e_vector.h"

class AnimRef;

struct AnimRefName
{ AnimRef* animName; };

struct AnimRefTable
{
    VECTOR<AnimRefName*> animNames;
    signed short resID;
};

#endif
