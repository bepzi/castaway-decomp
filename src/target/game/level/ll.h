#ifndef TARGET_GAME_LEVEL_LL_H
#define TARGET_GAME_LEVEL_LL_H

struct LLNode;

struct LL
{
    int nUsrFlags;
    char sName[128];
    int nNumElements;
    LLNode* pHead;
    LLNode* pTail;
    LLNode* pTracer;
    void (*pFreeCB)(void*);
};

#endif
