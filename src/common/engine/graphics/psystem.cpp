#include "target/game/level/psystem.h"
#include "common/engine/graphics/psystem.h"
#include "target/game/level/pvector4.h"
#include "target/game/level/pemitter.h"
#include "target/game/level/pemitterinfo.h"
#include "target/game/level/particle.h"
#include "target/game/level/llnode.h"
#include "common/engine/effects/effectsmath.h"


static LLNode* g_LLTracerStack[8];
static PVector4 g_PSystemGravity;
static pool* g_LLMemPool;
static pool* g_LLNodeMemPool;
static int g_LLTracerStackIndex;
pool* g_pPSystemPool;
pool* g_pPEmitterPool;
pool* g_pParticlePool;
psystem* g_pParticleSystem;
psystem* g_pParticleWeatherSystem;
psystem* g_pParticleModelSystem;
PVector4* g_TurbulanceTable;

static inline void LLPushTracer(LL* pLL)
{
    if (g_LLTracerStackIndex < 8)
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

static inline void LLDeleteNode(LL* pLL, LLNode* pNode)
{
    LLRemoveNode(pLL, pNode);
    if (pLL->pFreeCB && pNode->pData && !(pNode->nUsrFlags >> 30))
    {
        pLL->pFreeCB(&pNode->pData);
    }
    if (!(pNode->nUsrFlags >> 31))
    {
        PoolFree(g_LLNodeMemPool, pNode);
    }
}

static inline void LLCreate(LL** ppLL, const char* sName, void (*pFreeCB)(void*))
{
    pool* const pPool = g_LLMemPool;
    LL* pLL = (LL*)PoolAlloc(pPool);
    if (pLL)
    {
        LLInit(pLL, sName, pFreeCB);
        *ppLL = pLL;
    }
}

static inline void LLDestroy(LL** ppLL)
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

static inline float PSystemTurbulenceRand()
{
    Effects::gPrecomputedTableIndex = (Effects::gPrecomputedTableIndex & (Effects::kPreComputedTableSize - 1)) + 1;
    return 0.0f;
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

void ParticleProcess(pemitter* pEmitter, float fTDelta)
{
    float fClrRatio;
    float fSclRatio;
    float fScale;
    float fSpin;
    particle* pParticle;
    pemitterinfo* pEmitterInfo;
    PVector4 Vel;
    PVector4 Drag;
    PVector4 vGravity;
    PVector4 LocTurbulence;
    PVector4 Pos;
    PVector4 Color;

    pEmitterInfo = pEmitter->pInfo;
    PVector4* pColor = &Color;
    PVector4* pPos = &Pos;
    int bTurbulence = HasTurbulence(pEmitterInfo, fTDelta);
    pEmitter->pLL->pTracer = pEmitter->pLL->pHead;
    while ((pParticle = (particle*)pEmitter->pLL->pTracer) != NULL)
    {
        pEmitter->pLL->pTracer = pParticle->pNext;
        pParticle->Vel.vec.w += fTDelta;
        if (pParticle->Vel.vec.w >= pParticle->Pos.vec.w)
        {
            ParticleFree(pEmitter, pParticle);
            continue;
        }
        float fTRatio = pParticle->Vel.vec.w / pParticle->Pos.vec.w;
        pParticle->PPrevPos.vec.x = pParticle->PrevPos.vec.x;
        pParticle->PPrevPos.vec.y = pParticle->PrevPos.vec.y;
        pParticle->PPrevPos.vec.z = pParticle->PrevPos.vec.z;
        pParticle->PrevPos.vec.x = pParticle->Pos.vec.x;
        pParticle->PrevPos.vec.y = pParticle->Pos.vec.y;
        pParticle->PrevPos.vec.z = pParticle->Pos.vec.z;
        float fGravityScale = pEmitterInfo->fGravity * fTDelta;
        float fDragScale = pEmitterInfo->fDrag * fTDelta;
        vGravity.vec.x = pEmitter->vLocalGravity.vec.x * fGravityScale;
        vGravity.vec.y = pEmitter->vLocalGravity.vec.y * fGravityScale;
        vGravity.vec.z = pEmitter->vLocalGravity.vec.z * fGravityScale;
        Drag.vec.x = pParticle->Vel.vec.x * fDragScale;
        Drag.vec.y = pParticle->Vel.vec.y * fDragScale;
        Drag.vec.z = pParticle->Vel.vec.z * fDragScale;
        pParticle->Vel.vec.x += Drag.vec.x;
        pParticle->Vel.vec.y += Drag.vec.y;
        pParticle->Vel.vec.z += Drag.vec.z;
        Vel.vec.x = pParticle->Vel.vec.x * fTDelta;
        Vel.vec.y = pParticle->Vel.vec.y * fTDelta;
        Vel.vec.z = pParticle->Vel.vec.z * fTDelta;
        pParticle->Vel.vec.x += vGravity.vec.x;
        pParticle->Vel.vec.y += vGravity.vec.y;
        pParticle->Vel.vec.z += vGravity.vec.z;
        if (bTurbulence && pEmitter->fTurbulanceCtr >= pEmitterInfo->Turbulence.vec.w)
        {
            int iTurbulenceIndex = PSystemTurbulenceRand();
            const PVector4& turbulence = g_TurbulanceTable[iTurbulenceIndex];
            LocTurbulence.vec.x = turbulence.vec.x * pEmitterInfo->Turbulence.vec.x;
            LocTurbulence.vec.y = turbulence.vec.y * pEmitterInfo->Turbulence.vec.y;
            LocTurbulence.vec.z = turbulence.vec.z * pEmitterInfo->Turbulence.vec.z;
            pParticle->Vel.vec.x += LocTurbulence.vec.x;
            pParticle->Vel.vec.y += LocTurbulence.vec.y;
            pParticle->Vel.vec.z += LocTurbulence.vec.z;
        }
        pParticle->Pos.vec.x += Vel.vec.x;
        pParticle->Pos.vec.y += Vel.vec.y;
        pParticle->Pos.vec.z += Vel.vec.z;
        Pos.vec.x = pParticle->Pos.vec.x;
        Pos.vec.y = pParticle->Pos.vec.y;
        Pos.vec.z = pParticle->Pos.vec.z;
        if (pEmitter->nFlags & PEMITTER_FLAG_SUBMIT)
        {
            if (pEmitter->iCullStatus == 0)
            {
                if (fTRatio <= pEmitterInfo->fClrRatio)
                {
                    fClrRatio = fTRatio * pEmitterInfo->fOOCR;
                    Color.vec.x = pEmitterInfo->IColor.vec.x +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.x - pEmitterInfo->IColor.vec.x);
                    Color.vec.y = pEmitterInfo->IColor.vec.y +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.y - pEmitterInfo->IColor.vec.y);
                    Color.vec.z = pEmitterInfo->IColor.vec.z +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.z - pEmitterInfo->IColor.vec.z);
                    Color.vec.w = pEmitterInfo->IColor.vec.w +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.w - pEmitterInfo->IColor.vec.w);
                }
                else if (fTRatio <= pEmitterInfo->fClrRatio2)
                {
                    fClrRatio = pEmitterInfo->fOOCR2MinusCR * (fTRatio - pEmitterInfo->fClrRatio);
                    Color.vec.x = pEmitterInfo->TColor1.vec.x +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.x - pEmitterInfo->TColor1.vec.x);
                    Color.vec.y = pEmitterInfo->TColor1.vec.y +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.y - pEmitterInfo->TColor1.vec.y);
                    Color.vec.z = pEmitterInfo->TColor1.vec.z +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.z - pEmitterInfo->TColor1.vec.z);
                    Color.vec.w = pEmitterInfo->TColor1.vec.w +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.w - pEmitterInfo->TColor1.vec.w);
                }
                else
                {
                    fClrRatio = pEmitterInfo->fOOOneMinusCR2 * (fTRatio - pEmitterInfo->fClrRatio2);
                    Color.vec.x = pEmitterInfo->TColor2.vec.x +
                                  fClrRatio * (pEmitterInfo->FColor.vec.x - pEmitterInfo->TColor2.vec.x);
                    Color.vec.y = pEmitterInfo->TColor2.vec.y +
                                  fClrRatio * (pEmitterInfo->FColor.vec.y - pEmitterInfo->TColor2.vec.y);
                    Color.vec.z = pEmitterInfo->TColor2.vec.z +
                                  fClrRatio * (pEmitterInfo->FColor.vec.z - pEmitterInfo->TColor2.vec.z);
                    Color.vec.w = pEmitterInfo->TColor2.vec.w +
                                  fClrRatio * (pEmitterInfo->FColor.vec.w - pEmitterInfo->TColor2.vec.w);
                }
                if (fTRatio < pEmitterInfo->fSclRatio)
                {
                    fSclRatio = fTRatio * pEmitterInfo->fOOSR;
                    fScale = pEmitterInfo->fIScale + fSclRatio * (pEmitterInfo->fTScale - pEmitterInfo->fIScale);
                }
                else
                {
                    fSclRatio = pEmitterInfo->fOOOneMinusSR * (fTRatio - pEmitterInfo->fSclRatio);
                    fScale = pEmitterInfo->fTScale + fSclRatio * (pEmitterInfo->fFScale - pEmitterInfo->fTScale);
                }
                fSpin = pParticle->PrevPos.vec.w + pParticle->PrevPos.vec.w * pParticle->Vel.vec.w;
                fSpin += pEmitterInfo->fRot;
                pEmitter->pSubmitCB(pParticle, pPos, fSpin, fScale, pColor, pEmitter->pCBData);
            }
        }
    }
}

void ParticleProcessType0(pemitter* pEmitter, float fTDelta)
{
    float fTRatio;
    float fClrRatio;
    float fSclRatio;
    float fScale;
    float fSpin;
    particle* pParticle;
    pemitterinfo* pEmitterInfo;
    PVector4 Vel;
    PVector4 Drag;
    PVector4 vGravity;
    PVector4 LocTurbulence;
    PVector4 Pos;
    PVector4 Color;
    float fTDeltadt;
    float fTDeltaRate;

    pEmitterInfo = pEmitter->pInfo;
    PVector4* pColor = &Color;
    PVector4* pPos = &Pos;
    int bTurbulence = HasTurbulence(pEmitterInfo, fTDelta);
    pEmitter->pLL->pTracer = pEmitter->pLL->pHead;
    while ((pParticle = (particle*)pEmitter->pLL->pTracer) != NULL)
    {
        pEmitter->pLL->pTracer = pParticle->pNext;
        pParticle->Vel.vec.w += fTDelta;
        if (pParticle->Vel.vec.w >= pParticle->Pos.vec.w)
        {
            ParticleFree(pEmitter, pParticle);
            continue;
        }
        fTRatio = pParticle->Vel.vec.w / pParticle->Pos.vec.w;
        fTDeltadt = fTDelta;
        if (fTDelta <= 0.067f)
        {
            fTDeltaRate = fTDelta;
        }
        else
        {
            fTDeltaRate = 0.06666f;
        }
        float fTDeltadtIn = fTDeltaRate;
        bool bDone = false;
        bool didItOnce = false;
        while (!bDone)
        {
            if (fTDeltadt >= 0.06666f)
            {
                fTDeltadtIn = fTDeltaRate;
            }
            else if (fTDeltadt > 0.0006f)
            {
                fTDeltadtIn = fTDeltadt;
                bDone = true;
            }
            else if (fTDeltadt < 0.0f)
            {
                fTDeltadtIn = fTDeltaRate + fTDeltadt;
                bDone = true;
            }
            else
            {
                bDone = true;
                if (didItOnce)
                {
                    continue;
                }
            }
            fTDeltadt -= fTDeltaRate;
            didItOnce = true;
            pParticle->PPrevPos.vec.x = pParticle->PrevPos.vec.x;
            pParticle->PPrevPos.vec.y = pParticle->PrevPos.vec.y;
            pParticle->PPrevPos.vec.z = pParticle->PrevPos.vec.z;
            pParticle->PrevPos.vec.x = pParticle->Pos.vec.x;
            pParticle->PrevPos.vec.y = pParticle->Pos.vec.y;
            pParticle->PrevPos.vec.z = pParticle->Pos.vec.z;
            float fGravityScale = pEmitterInfo->fGravity * fTDeltadtIn;
            float fDragScale = pEmitterInfo->fDrag * fTDeltadtIn;
            vGravity.vec.x = pEmitter->vLocalGravity.vec.x * fGravityScale;
            vGravity.vec.y = pEmitter->vLocalGravity.vec.y * fGravityScale;
            vGravity.vec.z = pEmitter->vLocalGravity.vec.z * fGravityScale;
            Drag.vec.x = pParticle->Vel.vec.x * fDragScale;
            Drag.vec.y = pParticle->Vel.vec.y * fDragScale;
            Drag.vec.z = pParticle->Vel.vec.z * fDragScale;
            pParticle->Vel.vec.x += Drag.vec.x;
            pParticle->Vel.vec.y += Drag.vec.y;
            pParticle->Vel.vec.z += Drag.vec.z;
            Vel.vec.x = pParticle->Vel.vec.x * fTDeltadtIn;
            Vel.vec.y = pParticle->Vel.vec.y * fTDeltadtIn;
            Vel.vec.z = pParticle->Vel.vec.z * fTDeltadtIn;
            pParticle->Vel.vec.x += vGravity.vec.x;
            pParticle->Vel.vec.y += vGravity.vec.y;
            pParticle->Vel.vec.z += vGravity.vec.z;
            pParticle->Pos.vec.x += Vel.vec.x;
            pParticle->Pos.vec.y += Vel.vec.y;
            pParticle->Pos.vec.z += Vel.vec.z;
        }
        if (bTurbulence && pEmitter->fTurbulanceCtr >= pEmitterInfo->Turbulence.vec.w)
        {
            int iTurbulenceIndex = PSystemTurbulenceRand();
            const PVector4& turbulence = g_TurbulanceTable[iTurbulenceIndex];
            LocTurbulence.vec.x = turbulence.vec.x * pEmitterInfo->Turbulence.vec.x;
            LocTurbulence.vec.y = turbulence.vec.y * pEmitterInfo->Turbulence.vec.y;
            LocTurbulence.vec.z = turbulence.vec.z * pEmitterInfo->Turbulence.vec.z;
            pParticle->Vel.vec.x += LocTurbulence.vec.x;
            pParticle->Vel.vec.y += LocTurbulence.vec.y;
            pParticle->Vel.vec.z += LocTurbulence.vec.z;
        }
        Pos.vec.x = pParticle->Pos.vec.x;
        Pos.vec.y = pParticle->Pos.vec.y;
        Pos.vec.z = pParticle->Pos.vec.z;
        if (pEmitter->nFlags & PEMITTER_FLAG_SUBMIT)
        {
            if (pEmitter->iCullStatus == 0)
            {
                if (fTRatio <= pEmitterInfo->fClrRatio)
                {
                    fClrRatio = fTRatio * pEmitterInfo->fOOCR;
                    Color.vec.x = pEmitterInfo->IColor.vec.x +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.x - pEmitterInfo->IColor.vec.x);
                    Color.vec.y = pEmitterInfo->IColor.vec.y +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.y - pEmitterInfo->IColor.vec.y);
                    Color.vec.z = pEmitterInfo->IColor.vec.z +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.z - pEmitterInfo->IColor.vec.z);
                    Color.vec.w = pEmitterInfo->IColor.vec.w +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.w - pEmitterInfo->IColor.vec.w);
                }
                else if (fTRatio <= pEmitterInfo->fClrRatio2)
                {
                    fClrRatio = pEmitterInfo->fOOCR2MinusCR * (fTRatio - pEmitterInfo->fClrRatio);
                    Color.vec.x = pEmitterInfo->TColor1.vec.x +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.x - pEmitterInfo->TColor1.vec.x);
                    Color.vec.y = pEmitterInfo->TColor1.vec.y +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.y - pEmitterInfo->TColor1.vec.y);
                    Color.vec.z = pEmitterInfo->TColor1.vec.z +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.z - pEmitterInfo->TColor1.vec.z);
                    Color.vec.w = pEmitterInfo->TColor1.vec.w +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.w - pEmitterInfo->TColor1.vec.w);
                }
                else
                {
                    fClrRatio = pEmitterInfo->fOOOneMinusCR2 * (fTRatio - pEmitterInfo->fClrRatio2);
                    Color.vec.x = pEmitterInfo->TColor2.vec.x +
                                  fClrRatio * (pEmitterInfo->FColor.vec.x - pEmitterInfo->TColor2.vec.x);
                    Color.vec.y = pEmitterInfo->TColor2.vec.y +
                                  fClrRatio * (pEmitterInfo->FColor.vec.y - pEmitterInfo->TColor2.vec.y);
                    Color.vec.z = pEmitterInfo->TColor2.vec.z +
                                  fClrRatio * (pEmitterInfo->FColor.vec.z - pEmitterInfo->TColor2.vec.z);
                    Color.vec.w = pEmitterInfo->TColor2.vec.w +
                                  fClrRatio * (pEmitterInfo->FColor.vec.w - pEmitterInfo->TColor2.vec.w);
                }
                if (fTRatio < pEmitterInfo->fSclRatio)
                {
                    fSclRatio = fTRatio * pEmitterInfo->fOOSR;
                    fScale = pEmitterInfo->fIScale + fSclRatio * (pEmitterInfo->fTScale - pEmitterInfo->fIScale);
                }
                else
                {
                    fSclRatio = pEmitterInfo->fOOOneMinusSR * (fTRatio - pEmitterInfo->fSclRatio);
                    fScale = pEmitterInfo->fTScale + fSclRatio * (pEmitterInfo->fFScale - pEmitterInfo->fTScale);
                }
                fSpin = pParticle->PrevPos.vec.w + pParticle->PrevPos.vec.w * pParticle->Vel.vec.w;
                fSpin += pEmitterInfo->fRot;
                pEmitter->pSubmitCB(pParticle, pPos, fSpin, fScale, pColor, pEmitter->pCBData);
            }
        }
    }
}

void ParticleProcessType1(pemitter* pEmitter, float fTDelta)
{
    float fClrRatio;
    float fSclRatio;
    float fSpin;
    particle* pParticle;
    pemitterinfo* pEmitterInfo;
    PVector4 Vel;
    PVector4 vGravity;
    PVector4 Pos;
    PVector4 Color;

    pEmitterInfo = pEmitter->pInfo;
    PVector4* pColor = &Color;
    PVector4* pPos = &Pos;
    pEmitter->pLL->pTracer = pEmitter->pLL->pHead;
    while ((pParticle = (particle*)pEmitter->pLL->pTracer) != NULL)
    {
        pEmitter->pLL->pTracer = pParticle->pNext;
        pParticle->Vel.vec.w += fTDelta;
        if (pParticle->Vel.vec.w >= pParticle->Pos.vec.w)
        {
            ParticleFree(pEmitter, pParticle);
            continue;
        }
        if (pEmitter->nFlags & PEMITTER_FLAG_SUBMIT)
        {
            if (pEmitter->iCullStatus == 0)
            {
                float fTRatio = pParticle->Vel.vec.w / pParticle->Pos.vec.w;
                Pos.vec.x = pParticle->Pos.vec.x;
                Pos.vec.y = pParticle->Pos.vec.y;
                Pos.vec.z = pParticle->Pos.vec.z;
                float fScale = pParticle->Vel.vec.w;
                Vel.vec.x = pParticle->Vel.vec.x * fScale;
                Vel.vec.y = pParticle->Vel.vec.y * fScale;
                Vel.vec.z = pParticle->Vel.vec.z * fScale;
                Pos.vec.x += Vel.vec.x;
                Pos.vec.y += Vel.vec.y;
                Pos.vec.z += Vel.vec.z;
                vGravity.vec.x = pEmitter->vLocalGravity.vec.x *
                                 (0.5f * (pParticle->Vel.vec.w * (pEmitterInfo->fGravity * pParticle->Vel.vec.w)));
                vGravity.vec.y = pEmitter->vLocalGravity.vec.y *
                                 (0.5f * (pParticle->Vel.vec.w * (pEmitterInfo->fGravity * pParticle->Vel.vec.w)));
                vGravity.vec.z = pEmitter->vLocalGravity.vec.z *
                                 (0.5f * (pParticle->Vel.vec.w * (pEmitterInfo->fGravity * pParticle->Vel.vec.w)));
                Pos.vec.x += vGravity.vec.x;
                Pos.vec.y += vGravity.vec.y;
                Pos.vec.z += vGravity.vec.z;
                if (fTRatio <= pEmitterInfo->fClrRatio)
                {
                    fClrRatio = fTRatio * pEmitterInfo->fOOCR;
                    Color.vec.x = pEmitterInfo->IColor.vec.x +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.x - pEmitterInfo->IColor.vec.x);
                    Color.vec.y = pEmitterInfo->IColor.vec.y +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.y - pEmitterInfo->IColor.vec.y);
                    Color.vec.z = pEmitterInfo->IColor.vec.z +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.z - pEmitterInfo->IColor.vec.z);
                    Color.vec.w = pEmitterInfo->IColor.vec.w +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.w - pEmitterInfo->IColor.vec.w);
                }
                else if (fTRatio <= pEmitterInfo->fClrRatio2)
                {
                    fClrRatio = pEmitterInfo->fOOCR2MinusCR * (fTRatio - pEmitterInfo->fClrRatio);
                    Color.vec.x = pEmitterInfo->TColor1.vec.x +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.x - pEmitterInfo->TColor1.vec.x);
                    Color.vec.y = pEmitterInfo->TColor1.vec.y +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.y - pEmitterInfo->TColor1.vec.y);
                    Color.vec.z = pEmitterInfo->TColor1.vec.z +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.z - pEmitterInfo->TColor1.vec.z);
                    Color.vec.w = pEmitterInfo->TColor1.vec.w +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.w - pEmitterInfo->TColor1.vec.w);
                }
                else
                {
                    fClrRatio = pEmitterInfo->fOOOneMinusCR2 * (fTRatio - pEmitterInfo->fClrRatio2);
                    Color.vec.x = pEmitterInfo->TColor2.vec.x +
                                  fClrRatio * (pEmitterInfo->FColor.vec.x - pEmitterInfo->TColor2.vec.x);
                    Color.vec.y = pEmitterInfo->TColor2.vec.y +
                                  fClrRatio * (pEmitterInfo->FColor.vec.y - pEmitterInfo->TColor2.vec.y);
                    Color.vec.z = pEmitterInfo->TColor2.vec.z +
                                  fClrRatio * (pEmitterInfo->FColor.vec.z - pEmitterInfo->TColor2.vec.z);
                    Color.vec.w = pEmitterInfo->TColor2.vec.w +
                                  fClrRatio * (pEmitterInfo->FColor.vec.w - pEmitterInfo->TColor2.vec.w);
                }
                if (fTRatio < pEmitterInfo->fSclRatio)
                {
                    fSclRatio = fTRatio * pEmitterInfo->fOOSR;
                    fScale = pEmitterInfo->fIScale + fSclRatio * (pEmitterInfo->fTScale - pEmitterInfo->fIScale);
                }
                else
                {
                    fSclRatio = pEmitterInfo->fOOOneMinusSR * (fTRatio - pEmitterInfo->fSclRatio);
                    fScale = pEmitterInfo->fTScale + fSclRatio * (pEmitterInfo->fFScale - pEmitterInfo->fTScale);
                }
                fSpin = pParticle->PrevPos.vec.w + pParticle->PrevPos.vec.w * pParticle->Vel.vec.w;
                fSpin += pEmitterInfo->fRot;
                pEmitter->pSubmitCB(pParticle, pPos, fSpin, fScale, pColor, pEmitter->pCBData);
            }
        }
    }
}

void ParticleProcessType2(pemitter* pEmitter, float fTDelta)
{
    float fClrRatio;
    float fSclRatio;
    particle* pParticle;
    pemitterinfo* pEmitterInfo;
    PVector4 Vel;
    PVector4 vGravity;
    PVector4 Pos;
    PVector4 Color;

    pEmitterInfo = pEmitter->pInfo;
    PVector4* pColor = &Color;
    PVector4* pPos = &Pos;
    pEmitter->pLL->pTracer = pEmitter->pLL->pHead;
    while ((pParticle = (particle*)pEmitter->pLL->pTracer) != NULL)
    {
        pEmitter->pLL->pTracer = pParticle->pNext;
        pParticle->Vel.vec.w += fTDelta;
        if (pParticle->Vel.vec.w >= pParticle->Pos.vec.w)
        {
            ParticleFree(pEmitter, pParticle);
            continue;
        }
        if (pEmitter->nFlags & PEMITTER_FLAG_SUBMIT)
        {
            if (pEmitter->iCullStatus == 0)
            {
                float fTRatio = pParticle->Vel.vec.w / pParticle->Pos.vec.w;
                Pos.vec.x = pParticle->Pos.vec.x;
                Pos.vec.y = pParticle->Pos.vec.y;
                Pos.vec.z = pParticle->Pos.vec.z;
                float fScale = pParticle->Vel.vec.w;
                Vel.vec.x = pParticle->Vel.vec.x * fScale;
                Vel.vec.y = pParticle->Vel.vec.y * fScale;
                Vel.vec.z = pParticle->Vel.vec.z * fScale;
                Pos.vec.x += Vel.vec.x;
                Pos.vec.y += Vel.vec.y;
                Pos.vec.z += Vel.vec.z;
                vGravity.vec.x = pEmitter->vLocalGravity.vec.x *
                                 (0.5f * (pParticle->Vel.vec.w * (pEmitterInfo->fGravity * pParticle->Vel.vec.w)));
                vGravity.vec.y = pEmitter->vLocalGravity.vec.y *
                                 (0.5f * (pParticle->Vel.vec.w * (pEmitterInfo->fGravity * pParticle->Vel.vec.w)));
                vGravity.vec.z = pEmitter->vLocalGravity.vec.z *
                                 (0.5f * (pParticle->Vel.vec.w * (pEmitterInfo->fGravity * pParticle->Vel.vec.w)));
                Pos.vec.x += vGravity.vec.x;
                Pos.vec.y += vGravity.vec.y;
                Pos.vec.z += vGravity.vec.z;
                float fSpin = 0.0f;
                if (fTRatio <= pEmitterInfo->fClrRatio)
                {
                    fClrRatio = fTRatio * pEmitterInfo->fOOCR;
                    Color.vec.x = pEmitterInfo->IColor.vec.x +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.x - pEmitterInfo->IColor.vec.x);
                    Color.vec.y = pEmitterInfo->IColor.vec.y +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.y - pEmitterInfo->IColor.vec.y);
                    Color.vec.z = pEmitterInfo->IColor.vec.z +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.z - pEmitterInfo->IColor.vec.z);
                    Color.vec.w = pEmitterInfo->IColor.vec.w +
                                  fClrRatio * (pEmitterInfo->TColor1.vec.w - pEmitterInfo->IColor.vec.w);
                }
                else if (fTRatio <= pEmitterInfo->fClrRatio2)
                {
                    fClrRatio = pEmitterInfo->fOOCR2MinusCR * (fTRatio - pEmitterInfo->fClrRatio);
                    Color.vec.x = pEmitterInfo->TColor1.vec.x +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.x - pEmitterInfo->TColor1.vec.x);
                    Color.vec.y = pEmitterInfo->TColor1.vec.y +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.y - pEmitterInfo->TColor1.vec.y);
                    Color.vec.z = pEmitterInfo->TColor1.vec.z +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.z - pEmitterInfo->TColor1.vec.z);
                    Color.vec.w = pEmitterInfo->TColor1.vec.w +
                                  fClrRatio * (pEmitterInfo->TColor2.vec.w - pEmitterInfo->TColor1.vec.w);
                }
                else
                {
                    fClrRatio = pEmitterInfo->fOOOneMinusCR2 * (fTRatio - pEmitterInfo->fClrRatio2);
                    Color.vec.x = pEmitterInfo->TColor2.vec.x +
                                  fClrRatio * (pEmitterInfo->FColor.vec.x - pEmitterInfo->TColor2.vec.x);
                    Color.vec.y = pEmitterInfo->TColor2.vec.y +
                                  fClrRatio * (pEmitterInfo->FColor.vec.y - pEmitterInfo->TColor2.vec.y);
                    Color.vec.z = pEmitterInfo->TColor2.vec.z +
                                  fClrRatio * (pEmitterInfo->FColor.vec.z - pEmitterInfo->TColor2.vec.z);
                    Color.vec.w = pEmitterInfo->TColor2.vec.w +
                                  fClrRatio * (pEmitterInfo->FColor.vec.w - pEmitterInfo->TColor2.vec.w);
                }
                if (fTRatio < pEmitterInfo->fSclRatio)
                {
                    fSclRatio = fTRatio * pEmitterInfo->fOOSR;
                    fScale = pEmitterInfo->fIScale + fSclRatio * (pEmitterInfo->fTScale - pEmitterInfo->fIScale);
                }
                else
                {
                    fSclRatio = pEmitterInfo->fOOOneMinusSR * (fTRatio - pEmitterInfo->fSclRatio);
                    fScale = pEmitterInfo->fTScale + fSclRatio * (pEmitterInfo->fFScale - pEmitterInfo->fTScale);
                }
                fSpin = fSpin + 0.0174532f * pEmitterInfo->fRot;
                pEmitter->pSubmitCB(pParticle, pPos, fSpin, fScale, pColor, pEmitter->pCBData);
            }
        }
    }
}

extern "C" void PEmitterSubmitParticles(pemitter* pEmitter, float fTDelta)
{
    float fERDelta;

    if (pEmitter->nFlags & PEMITTER_FLAG_PAUSED)
    {
        fERDelta = 0.0f;
    }
    else
    {
        fERDelta = fTDelta;
    }
    psystem* pPSystem = pEmitter->pParentPSystem;
    if (pEmitter->pPreProcessCB)
    {
        pEmitter->pPreProcessCB(pEmitter->pCBData);
    }
    if (pEmitter->pInfo->nFlags & PEMITTERINFO_FLAG_TYPE1)
    {
        ParticleProcessType1(pEmitter, fERDelta);
    }
    else if (pEmitter->pInfo->nFlags & PEMITTERINFO_FLAG_TYPE2)
    {
        ParticleProcessType2(pEmitter, fTDelta);
    }
    else if (pEmitter->pInfo->nFlags & PEMITTERINFO_FLAG_MODEL)
    {
        ParticleProcess(pEmitter, fERDelta);
    }
    else if (pEmitter->pInfo->nFlags & PEMITTERINFO_FLAG_MODELS)
    {
        ParticleProcess(pEmitter, fERDelta);
    }
    else
    {
        ParticleProcessType0(pEmitter, fERDelta);
    }
    if (pEmitter->pProcessCB)
    {
        pEmitter->pProcessCB(pEmitter->pCBData);
    }
    if ((pEmitter->nFlags & PEMITTER_FLAG_DEFERDELETE) && pEmitter->pLL->nNumElements == 0 &&
        --pEmitter->fDeferDeleteTimer <= 0)
    {
        if (pEmitter->pPostDestroyCB)
        {
            pEmitter->pPostDestroyCB(pEmitter->pCBPostDestroyData);
        }
        PEmitterUnReg(pPSystem, pEmitter);
        PEmitterDestroy(&pEmitter);
    }
}

extern "C" void PSystemClean(psystem* pPSystem)
{
    pemitter* pEmitter;

    if (pPSystem)
    {
        pPSystem->pLL->pTracer = pPSystem->pLL->pHead;
        while ((pEmitter = (pemitter*)(pPSystem->pLL->pTracer ? pPSystem->pLL->pTracer->pData : NULL)) != NULL)
        {
            pPSystem->pLL->pTracer = pPSystem->pLL->pTracer->pNext;
            PEmitterReset(pEmitter);
            if (pEmitter->pPostDestroyCB)
            {
                pEmitter->pPostDestroyCB(pEmitter->pCBPostDestroyData);
            }
            PEmitterUnReg(pPSystem, pEmitter);
            PEmitterDestroy(&pEmitter);
        }
    }
}

extern "C" void PSystemIsEmpty(psystem* pPSystem)
{
    if (pPSystem)
    {
        pPSystem->pLL->pTracer = pPSystem->pLL->pHead;
        while ((pPSystem->pLL->pTracer ? pPSystem->pLL->pTracer->pData : NULL) != NULL)
        {
            pPSystem->pLL->pTracer = pPSystem->pLL->pTracer->pNext;
        }
    }
}

extern "C" void PEmitterReset(pemitter* pEmitter)
{
    particle* pParticle;

    pEmitter->pLL->pTracer = pEmitter->pLL->pHead;
    while ((pParticle = (particle*)pEmitter->pLL->pTracer) != NULL)
    {
        pEmitter->pLL->pTracer = pEmitter->pLL->pTracer->pNext;
        LLRemoveNode(pEmitter->pLL, (LLNode*)pParticle);
        PoolFree(g_pParticlePool, pParticle);
    }
    pEmitter->fTime = 0.0f;
    pEmitter->fTurbulanceCtr = 0.0f;
    pEmitter->nFlags |= PEMITTER_FLAG_UNKNOWN1 | PEMITTER_FLAG_SUBMIT;
}

extern "C" void PEmitterDestroy(pemitter** pEmit)
{
    particle* pParticle;

    pemitter* pEmitter = *pEmit;
    if (pEmitter->pParentNode)
    {
        PEmitterUnReg(pEmitter->pParentPSystem, pEmitter);
    }
    pEmitter->pLL->pTracer = pEmitter->pLL->pHead;
    while ((pParticle = (particle*)pEmitter->pLL->pTracer) != NULL)
    {
        pEmitter->pLL->pTracer = pEmitter->pLL->pTracer->pNext;
        LLRemoveNode(pEmitter->pLL, (LLNode*)pParticle);
        PoolFree(g_pParticlePool, pParticle);
    }
    LLDestroy(&pEmitter->pLL);
    strcpy(pEmitter->sName, "DELETED");
    PoolFree(g_pPEmitterPool, pEmitter);
    *pEmit = NULL;
}

extern "C" void PEmitterUnReg(psystem* pPSystem, pemitter* pEmitter)
{
    if (pEmitter->pParentNode)
    {
        pEmitter->pParentNode->nUsrFlags |= LLNode::kUsrFlagKeepData;
        LLDeleteNode(pEmitter->pParentPSystem->pLL, pEmitter->pParentNode);
        pEmitter->pParentNode = NULL;
        pEmitter->pParentPSystem = NULL;
    }
}

extern "C" int PSystemCreate(psystem** pPSystem, const char* sName)
{
    psystem* pSys = (psystem*)PoolAlloc(g_pPSystemPool);
    if (!pSys)
    {
        return -1;
    }
    LLCreate(&pSys->pLL, sName, (void (*)(void*))PEmitterDestroy);
    *pPSystem = pSys;
    return 0;
}

extern "C" void PSystemDestroy(psystem** pSys)
{
    LLDestroy(&(*pSys)->pLL);
    PoolFree(g_pPSystemPool, *pSys);
    *pSys = NULL;
}
