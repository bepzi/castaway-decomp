#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_BEHAVIORNODE_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_BEHAVIORNODE_H

struct BehaviorNodeParam
{ signed short params[4]; };

struct BehaviorNode
{
    enum CodeFlag
    {
        kNodeCodeBreak = 1 << 15,
    };

    signed short GetTreeID() const { return _treeID & ~kNodeCodeBreak; }

    signed short GetPrimCode() const { return _primCode & ~kNodeCodeBreak; }

    union
    {
        signed short _treeID;
        signed short _primCode;
    };

    unsigned char trueTrans;
    unsigned char falseTrans;
    BehaviorNodeParam param;
};

#endif
