#include "common/engine/graphics/pool.h"
#include <stddef.h>

extern "C" void* PoolAlloc(pool* p)
{
    if (!p)
    {
        return NULL;
    }

    poolnodeheader* pNode = p->pHead;
    if (!pNode)
    {
        return NULL;
    }

    p->pHead = pNode->pNext;
    pNode->pPrev = NULL;
    pNode->pNext = p->pUsed;
    if (p->pUsed)
    {
        p->pUsed->pPrev = pNode;
    }
    p->pUsed = pNode;
    p->nUsed++;
    return pNode + 1;
}

extern "C" int PoolFree(pool* p, void* pData)
{
    poolnodeheader* pNode = (poolnodeheader*)pData - 1;
    if (!p->nUsed)
    {
        return -1;
    }

    if (pNode == p->pUsed)
    {
        p->pUsed = p->pUsed->pNext;
    }
    if (pNode->pPrev)
    {
        pNode->pPrev->pNext = pNode->pNext;
    }
    if (pNode->pNext)
    {
        pNode->pNext->pPrev = pNode->pPrev;
    }

    pNode->pPrev = NULL;
    pNode->pNext = p->pHead;
    p->pHead = pNode;
    p->nUsed--;
    return 0;
}
