#include "target/game/level/ll.h"
#include "common/engine/graphics/pool.h"
#include "target/game/level/llnode.h"
#include <string.h>

static const int kMaxTracers = 8;

static LLNode* g_LLTracerStack[kMaxTracers];
static pool* g_LLMemPool = NULL;
static pool* g_LLNodeMemPool = NULL;
static int g_LLTracerStackIndex = 0;

static inline void LLPushTracer(LL* pLL)
{
    if (g_LLTracerStackIndex < kMaxTracers)
    {
        g_LLTracerStack[g_LLTracerStackIndex++] = pLL->pTracer;
    }
}

static inline void LLPopTracer(LL* pLL)
{
    if (g_LLTracerStackIndex != 0)
    {
        pLL->pTracer = g_LLTracerStack[--g_LLTracerStackIndex];
    }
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
