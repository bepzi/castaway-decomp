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

extern "C" int LLStartup(int nLists, int nNodes);
extern "C" int LLShutdown();
extern "C" int LLPushTracer(LL* pLL);
extern "C" int LLPopTracer(LL* pLL);
extern "C" void LLCreate(LL** ppLL, const char* sName, void (*pFreeCB)(void*));
extern "C" void LLDestroy(LL** ppLL);
extern "C" void LLDeleteNode(LL* pLL, LLNode* pNode);
extern "C" void LLAddNode(LL* pList, LLNode* pNode);
extern "C" LLNode* LLAddData(LL* pLL, void* pData);
extern "C" void LLRemoveNode(LL* pList, LLNode* pNode);
extern "C" LLNode* LLFindNode(LL* pLL, void* pData);

#endif
