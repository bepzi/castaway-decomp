#include "common/engine/graphics/pool.h"
#include "common/base/e_standard_heap.h"
#include <stddef.h>

static const int kPoolAlign = 16;

extern "C" int PoolCreate(pool** ppPool, const char*, int nSize, int nNodes)
{
    int nNodeSize = nSize + sizeof(poolnodeheader);
    pool* p = (pool*)MainHeap()->MallocAlignedWrapper(sizeof(pool) + nNodes * nNodeSize, kPoolAlign, 0, 0);
    if (!p)
    {
        return -1;
    }

    p->nSize = nSize;
    p->nNodes = nNodes;
    p->nUsed = 0;
    p->pHead = NULL;
    p->pUsed = NULL;

    poolnodeheader* pNode = (poolnodeheader*)(p + 1);
    for (int i = 0; i < nNodes; i++)
    {
        pNode->pPrev = NULL;
        pNode->pNext = p->pHead;
        p->pHead = pNode;
        pNode = (poolnodeheader*)((char*)pNode + nNodeSize);
    }

    *ppPool = p;
    return 0;
}

extern "C" void PoolDestroy(pool** ppPool)
{
    if (*ppPool)
    {
        MainHeap()->Free(*ppPool);
        *ppPool = NULL;
    }
}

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
