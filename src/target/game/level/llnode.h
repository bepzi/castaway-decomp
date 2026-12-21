#ifndef TARGET_GAME_LEVEL_LLNODE_H
#define TARGET_GAME_LEVEL_LLNODE_H

struct LLNode
{
    enum UsrFlag
    {
        kUsrFlagKeepData = 1 << 30,
        kUsrFlagNotPooled = 1 << 31,
    };

    LLNode* pNext;
    LLNode* pPrev;
    void* pData;
    int nUsrFlags;
};

#endif
