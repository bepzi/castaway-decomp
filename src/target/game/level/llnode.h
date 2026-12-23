#ifndef TARGET_GAME_LEVEL_LLNODE_H
#define TARGET_GAME_LEVEL_LLNODE_H

struct LLNode
{
    enum UsrFlag
    {
        kUsrFlagKeepDataShift = 30,
        kUsrFlagNotPooledShift = 31,
        kUsrFlagKeepData = 1 << kUsrFlagKeepDataShift,
        kUsrFlagNotPooled = 1 << kUsrFlagNotPooledShift
    };

    LLNode* pNext;
    LLNode* pPrev;
    void* pData;
    int nUsrFlags;
};

#endif
