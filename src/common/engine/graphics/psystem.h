#ifndef COMMON_ENGINE_GRAPHICS_PSYSTEM_H
#define COMMON_ENGINE_GRAPHICS_PSYSTEM_H

#include <string.h>
#include "target/game/level/ll.h"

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

static inline void* PoolAlloc(pool* p)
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

static inline void PoolFree(pool* p, void* pData)
{
    poolnodeheader* pNode = (poolnodeheader*)pData - 1;
    if (p->nUsed)
    {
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

struct pemitter;
struct psystem;

extern "C" void PEmitterReset(pemitter* pEmitter);
extern "C" void PEmitterDestroy(pemitter** pEmit);
extern "C" void PEmitterUnReg(psystem* pPSystem, pemitter* pEmitter);
extern "C" void PEmitterSubmitParticles(pemitter* pEmitter, float fTDelta);
extern "C" void PSystemIsEmpty(psystem* pPSystem);
extern "C" void PSystemClean(psystem* pPSystem);
extern "C" int PSystemCreate(psystem** pPSystem, const char* sName);
extern "C" void PSystemDestroy(psystem** pSys);
extern psystem* g_pParticleSystem;
extern psystem* g_pParticleWeatherSystem;
extern psystem* g_pParticleModelSystem;

#endif
