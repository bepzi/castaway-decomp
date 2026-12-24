#include "target/game/level/ll.h"
#include "common/engine/graphics/pool.h"
#include "target/game/level/llnode.h"
#include <string.h>

static const int kMaxTracers = 8;

static LLNode* g_LLTracerStack[kMaxTracers];
static pool* g_LLMemPool = NULL;
static pool* g_LLNodeMemPool = NULL;
static int g_LLTracerStackIndex = 0;
static int g_bLLStarted = 0;

extern "C" int LLStartup(int nLists, int nNodes)
{
    if (g_bLLStarted)
    {
        return 0;
    }

    if (PoolCreate(&g_LLMemPool, "LL", sizeof(LL), nLists) != 0 ||
        PoolCreate(&g_LLNodeMemPool, "LLNode", sizeof(LLNode), nNodes) != 0)
    {
        return -1;
    }
    memset(g_LLTracerStack, 0, sizeof(g_LLTracerStack));
    g_LLTracerStackIndex = 0;
    g_bLLStarted = 1;
    return 0;
}

extern "C" int LLShutdown()
{
    PoolDestroy(&g_LLNodeMemPool);
    PoolDestroy(&g_LLMemPool);
    g_bLLStarted = 0;
    return 0;
}

extern "C" int LLPushTracer(LL* pLL)
{
    if (g_LLTracerStackIndex >= kMaxTracers)
    {
        return -1;
    }
    g_LLTracerStack[g_LLTracerStackIndex++] = pLL->pTracer;
    return 0;
}

extern "C" int LLPopTracer(LL* pLL)
{
    if (g_LLTracerStackIndex == 0)
    {
        return -1;
    }
    pLL->pTracer = g_LLTracerStack[--g_LLTracerStackIndex];
    return 0;
}

static inline void LLInit(LL* pLL, const char* sName, void (*pFreeCB)(void*))
{
    memset(pLL, 0, sizeof(*pLL));
    strcpy(pLL->sName, sName);
    pLL->pHead = NULL;
    pLL->pTail = NULL;
    pLL->pTracer = NULL;
    pLL->pFreeCB = pFreeCB;
}

extern "C" void LLCreate(LL** ppLL, const char* sName, void (*pFreeCB)(void*))
{
    pool* const pPool = g_LLMemPool;
    LL* pLL = (LL*)PoolAlloc(pPool);
    if (pLL)
    {
        LLInit(pLL, sName, pFreeCB);
        *ppLL = pLL;
    }
}

extern "C" void LLDestroy(LL** ppLL)
{
    LLNode* pNode;

    LLPushTracer(*ppLL);
    (*ppLL)->pTracer = (*ppLL)->pHead;
    while ((pNode = (*ppLL)->pTracer) != NULL)
    {
        (*ppLL)->pTracer = (*ppLL)->pTracer->pNext;
        LLDeleteNode(*ppLL, pNode);
    }

    LLPopTracer(*ppLL);
    PoolFree(g_LLMemPool, *ppLL);
    *ppLL = NULL;
}

extern "C" void LLDeleteNode(LL* pLL, LLNode* pNode)
{
    LLRemoveNode(pLL, pNode);
    if (pLL->pFreeCB && pNode->pData && !(pNode->nUsrFlags >> LLNode::kUsrFlagKeepDataShift))
    {
        pLL->pFreeCB(&pNode->pData);
    }
    if (!(pNode->nUsrFlags >> LLNode::kUsrFlagNotPooledShift))
    {
        PoolFree(g_LLNodeMemPool, pNode);
    }
}

extern "C" void LLAddNode(LL* pList, LLNode* pNode)
{
    pNode->pNext = NULL;
    pNode->pPrev = pList->pTail;
    if (pList->pTail)
    {
        pList->pTail->pNext = pNode;
    }
    else
    {
        pList->pHead = pNode;
    }
    pList->pTail = pNode;
    pList->nNumElements++;
}

extern "C" LLNode* LLAddData(LL* pLL, void* pData)
{
    LLNode* pNode = (LLNode*)PoolAlloc(g_LLNodeMemPool);
    if (!pNode)
    {
        return NULL;
    }
    pNode->pData = pData;
    pNode->nUsrFlags = 0;
    LLAddNode(pLL, pNode);
    return pNode;
}

extern "C" void LLRemoveNode(LL* pList, LLNode* pNode)
{
    if (pNode == pList->pHead)
    {
        pList->pHead = pNode->pNext;
        if (!pList->pHead)
        {
            pList->pTail = NULL;
        }
    }
    else if (pNode == pList->pTail)
    {
        pList->pTail = pNode->pPrev;
    }

    if (pNode->pPrev)
    {
        pNode->pPrev->pNext = pNode->pNext;
    }
    if (pNode->pNext)
    {
        pNode->pNext->pPrev = pNode->pPrev;
    }

    pList->nNumElements--;
    if (pList->nNumElements < 0)
    {
        pList->nNumElements = 0;
    }

    pNode->pNext = NULL;
    pNode->pPrev = NULL;
}

extern "C" LLNode* LLFindNode(LL* pLL, void* pData)
{
    LLNode* pNode;

    pLL->pTracer = pLL->pHead;
    while ((pNode = pLL->pTracer) != NULL)
    {
        pLL->pTracer = pLL->pTracer->pNext;
        if (pNode->pData == pData)
        {
            return pNode;
        }
    }
    return NULL;
}
