#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_EDITHBEHAVIORTREE_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_EDITHBEHAVIORTREE_H

#include "target/game/simulator/objectdata/behaviornode.h"

struct EdithBehaviorTree
{
    signed short structVersion;
    signed short numNodes;
    unsigned char type;
    unsigned char numParams;
    unsigned char numLocals;
    unsigned char unused1;
    int treeVersion;
    BehaviorNode nodes[1];
};

#endif
