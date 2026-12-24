#ifndef COMMON_ENGINE_GRAPHICS_POOL_H
#define COMMON_ENGINE_GRAPHICS_POOL_H

struct poolnodeheader
{
    poolnodeheader* pNext;
    poolnodeheader* pPrev;
    void* pad[2];
};

struct pool
{
    int nSize;
    int nNodes;
    int nUsed;
    poolnodeheader* pHead;
    poolnodeheader* pUsed;
    int pad[3];
};

extern "C" int PoolCreate(pool** ppPool, const char* sName, int nSize, int nNodes);
extern "C" void PoolDestroy(pool** ppPool);
extern "C" void* PoolAlloc(pool* p);
extern "C" int PoolFree(pool* p, void* pData);

#endif
