#ifndef COMMON_ENGINE_GRAPHICS_PARTICLEPROCESS_H
#define COMMON_ENGINE_GRAPHICS_PARTICLEPROCESS_H

#include "common/engine/effects/effectsfunctions.h"
#include "common/engine/graphics/pool.h"
#include "common/engine/graphics/psystem.h"
#include "target/game/level/ll.h"
#include "target/game/level/llnode.h"
#include "target/game/level/particle.h"
#include "target/game/level/pemitter.h"
#include "target/game/level/pemitterinfo.h"
#include "target/game/level/pvector4.h"

static const int kTurbulenceTableSize = 0;
static const float kMaxSingleStepTime = 0.067f;
static const float kMaxStepTime = 0.06666f;
static const float kMinStepTime = 0.0006f;

extern pool* g_pPSystemPool;
extern pool* g_pPEmitterPool;
extern pool* g_pParticlePool;
extern int g_bPSystemStarted;
extern PVector4* g_TurbulanceTable;

void ParticleProcess(pemitter* pEmitter, float fTDelta);
void ParticleProcessType0(pemitter* pEmitter, float fTDelta);
void ParticleProcessType1(pemitter* pEmitter, float fTDelta);
void ParticleProcessType2(pemitter* pEmitter, float fTDelta);

static inline void LLUnlinkNode(LL* pLL, LLNode* pNode)
{
    if (pNode == pLL->pHead)
    {
        pLL->pHead = pNode->pNext;
        if (!pLL->pHead)
        {
            pLL->pTail = NULL;
        }
    }
    else if (pNode == pLL->pTail)
    {
        pLL->pTail = pNode->pPrev;
    }

    if (pNode->pPrev)
    {
        pNode->pPrev->pNext = pNode->pNext;
    }
    if (pNode->pNext)
    {
        pNode->pNext->pPrev = pNode->pPrev;
    }

    pLL->nNumElements--;
    pNode->pNext = NULL;
    pNode->pPrev = NULL;
}

static inline void ParticleFree(pemitter* pEmitter, particle* pParticle)
{
    LLUnlinkNode(pEmitter->pLL, (LLNode*)pParticle);
    poolnodeheader* pHdr = (poolnodeheader*)pParticle - 1;
    if (pHdr == g_pParticlePool->pUsed)
    {
        g_pParticlePool->pUsed = g_pParticlePool->pUsed->pNext;
    }
    if (pHdr->pPrev)
    {
        pHdr->pPrev->pNext = pHdr->pNext;
    }
    if (pHdr->pNext)
    {
        pHdr->pNext->pPrev = pHdr->pPrev;
    }

    pHdr->pPrev = NULL;
    pHdr->pNext = g_pParticlePool->pHead;
    g_pParticlePool->pHead = pHdr;
    g_pParticlePool->nUsed--;
}

static inline void ApplyTurbulence(particle* pParticle, const pemitterinfo* pEmitterInfo, PVector4& vTurbulence)
{
    int iTurbulenceIndex = (int)(Effects::Rand2f() * kTurbulenceTableSize);
    vTurbulence.Mult3(g_TurbulanceTable[iTurbulenceIndex], pEmitterInfo->Turbulence);
    pParticle->Vel.Add3(vTurbulence);
}

#if defined(EA_PLATFORM_PS2)
#include "common/engine/graphics/ps2/particleprocessps2.h"
#else
static inline void LerpColor(PVector4* pColor, const PVector4& from, const PVector4& to, float t)
{
    pColor->vec.x = from.vec.x + t * (to.vec.x - from.vec.x);
    pColor->vec.y = from.vec.y + t * (to.vec.y - from.vec.y);
    pColor->vec.z = from.vec.z + t * (to.vec.z - from.vec.z);
    pColor->vec.w = from.vec.w + t * (to.vec.w - from.vec.w);
}
#endif

static inline void SetParticleColor(PVector4* pColor, const pemitterinfo* pInfo, float fTRatio)
{
    float t;
    if (fTRatio <= pInfo->fClrRatio)
    {
        t = fTRatio * pInfo->fOOCR;
        LerpColor(pColor, pInfo->IColor, pInfo->TColor1, t);
    }
    else if (fTRatio <= pInfo->fClrRatio2)
    {
        t = (fTRatio - pInfo->fClrRatio) * pInfo->fOOCR2MinusCR;
        LerpColor(pColor, pInfo->TColor1, pInfo->TColor2, t);
    }
    else
    {
        t = (fTRatio - pInfo->fClrRatio2) * pInfo->fOOOneMinusCR2;
        LerpColor(pColor, pInfo->TColor2, pInfo->FColor, t);
    }
}

static inline float GetParticleScale(const pemitterinfo* pInfo, float fTRatio)
{
    float t;
    if (fTRatio < pInfo->fSclRatio)
    {
        t = fTRatio * pInfo->fOOSR;
        return pInfo->fIScale + (pInfo->fTScale - pInfo->fIScale) * t;
    }
    t = (fTRatio - pInfo->fSclRatio) * pInfo->fOOOneMinusSR;
    return pInfo->fTScale + (pInfo->fFScale - pInfo->fTScale) * t;
}

static inline float GetParticleSpin(const particle* pParticle, const pemitterinfo* pInfo)
{
    float fSpin = pParticle->PrevPos.vec.w + pParticle->PrevPos.vec.w * pParticle->Vel.vec.w;
    fSpin += pInfo->fRot;
    return fSpin;
}

static inline int HasTurbulence(pemitterinfo* pEmitterInfo, float fTDelta)
{
    int bTurbulence = 0;
    if (fTDelta > 0.0f &&
        pEmitterInfo->Turbulence.vec.x + pEmitterInfo->Turbulence.vec.y + pEmitterInfo->Turbulence.vec.z != 0.0f)
    {
        bTurbulence = 1;
    }
    return bTurbulence;
}

#endif
