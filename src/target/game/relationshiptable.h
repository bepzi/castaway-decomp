#ifndef TARGET_GAME_RELATIONSHIPTABLE_H
#define TARGET_GAME_RELATIONSHIPTABLE_H

#include "common/base/core/e_locstring.h"

struct RelationshipTable
{
    int simGUID;
    unsigned int smallHead;
    unsigned int largeHead;
    ELocString description;
    ELocString firstName;
    ELocString lastName;
};

#endif
