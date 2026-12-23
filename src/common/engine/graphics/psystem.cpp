#include "target/game/level/psystem.h"
#include "common/engine/graphics/pool.h"
#include "common/engine/graphics/psystem.h"
#include "common/engine/graphics/particleprocess.h"
#include <string.h>

static const float kDegToRad = 0.0174532f;

static PVector4 g_PSystemGravity;
pool* g_pPSystemPool;
pool* g_pPEmitterPool;
pool* g_pParticlePool;
psystem* g_pParticleSystem;
psystem* g_pParticleWeatherSystem;
psystem* g_pParticleModelSystem;
PVector4* g_TurbulanceTable;

static inline void* LLGetTracerData(LL* pLL)
{
    LLNode* pNode = pLL->pTracer;
    if (pNode)
    {
        return pNode->pData;
    }
    return NULL;
}

#if !defined(EA_PLATFORM_PS2)
void ParticleProcess(pemitter* pEmitter, float fTDelta)
{
    particle* pParticle;
    PVector4 Vel;
    PVector4 Drag;
    PVector4 vGravity;
    PVector4 LocTurbulence;
    PVector4 Pos;
    PVector4 Color;

    pemitterinfo* pEmitterInfo = pEmitter->pInfo;
    PVector4* pColor = &Color;
    PVector4* pPos = &Pos;
    int bTurbulence = HasTurbulence(pEmitterInfo, fTDelta);

    pEmitter->pLL->pTracer = pEmitter->pLL->pHead;
    while ((pParticle = (particle*)pEmitter->pLL->pTracer) != NULL)
    {
        pEmitter->pLL->pTracer = pEmitter->pLL->pTracer->pNext;
        pParticle->Vel.vec.w += fTDelta;
        if (pParticle->Vel.vec.w >= pParticle->Pos.vec.w)
        {
            ParticleFree(pEmitter, pParticle);
            continue;
        }

        float fTRatio = pParticle->Vel.vec.w / pParticle->Pos.vec.w;
        pParticle->PPrevPos.Copy3(pParticle->PrevPos);
        pParticle->PrevPos.Copy3(pParticle->Pos);

        float fGravityScale = pEmitterInfo->fGravity * fTDelta;
        float fDragScale = pEmitterInfo->fDrag * fTDelta;
        vGravity.Scale3(pEmitter->vLocalGravity, fGravityScale);
        Drag.vec.x = pParticle->Vel.vec.x * fDragScale;
        Drag.vec.y = pParticle->Vel.vec.y * fDragScale;
        Drag.vec.z = pParticle->Vel.vec.z * fDragScale;

        pParticle->Vel.Add3(Drag);
        Vel.Scale3(pParticle->Vel, fTDelta);
        pParticle->Vel.Add3(vGravity);

        if (bTurbulence && pEmitter->fTurbulanceCtr >= pEmitterInfo->Turbulence.vec.w)
        {
            ApplyTurbulence(pParticle, pEmitterInfo, LocTurbulence);
        }

        pParticle->Pos.Add3(Vel);
        Pos.Copy3(pParticle->Pos);

        if (!(pEmitter->nFlags & PEMITTER_FLAG_SUBMIT) || pEmitter->iCullStatus != 0)
        {
            continue;
        }

        SetParticleColor(pColor, pEmitterInfo, fTRatio);
        float fScale = GetParticleScale(pEmitterInfo, fTRatio);

        float fSpin = GetParticleSpin(pParticle, pEmitterInfo);
        pEmitter->pSubmitCB(pParticle, pPos, fSpin, fScale, pColor, pEmitter->pCBData);
    }
}

void ParticleProcessType0(pemitter* pEmitter, float fTDelta)
{
    float fTRatio;
    particle* pParticle;
    PVector4 Vel;
    PVector4 Drag;
    PVector4 vGravity;
    PVector4 LocTurbulence;
    PVector4 Pos;
    PVector4 Color;

    pemitterinfo* pEmitterInfo = pEmitter->pInfo;
    PVector4* pColor = &Color;
    PVector4* pPos = &Pos;
    int bTurbulence = HasTurbulence(pEmitterInfo, fTDelta);

    pEmitter->pLL->pTracer = pEmitter->pLL->pHead;
    while ((pParticle = (particle*)pEmitter->pLL->pTracer) != NULL)
    {
        pEmitter->pLL->pTracer = pEmitter->pLL->pTracer->pNext;
        pParticle->Vel.vec.w += fTDelta;
        if (pParticle->Vel.vec.w >= pParticle->Pos.vec.w)
        {
            ParticleFree(pEmitter, pParticle);
            continue;
        }

        fTRatio = pParticle->Vel.vec.w / pParticle->Pos.vec.w;
        float fTDeltadt = fTDelta;
        float fTDeltaRate = fTDelta <= kMaxSingleStepTime ? fTDelta : kMaxStepTime;

        float fTDeltadtIn = fTDeltaRate;
        bool bDone = false;
        bool didItOnce = false;
        while (!bDone)
        {
            if (fTDeltadt >= kMaxStepTime)
            {
                fTDeltadtIn = fTDeltaRate;
            }
            else if (fTDeltadt > kMinStepTime)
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

            pParticle->PPrevPos.Copy3(pParticle->PrevPos);
            pParticle->PrevPos.Copy3(pParticle->Pos);

            float fGravityScale = pEmitterInfo->fGravity * fTDeltadtIn;
            float fDragScale = pEmitterInfo->fDrag * fTDeltadtIn;
            vGravity.Scale3(pEmitter->vLocalGravity, fGravityScale);
            Drag.vec.x = pParticle->Vel.vec.x * fDragScale;
            Drag.vec.y = pParticle->Vel.vec.y * fDragScale;
            Drag.vec.z = pParticle->Vel.vec.z * fDragScale;

            pParticle->Vel.Add3(Drag);
            Vel.Scale3(pParticle->Vel, fTDeltadtIn);
            pParticle->Vel.Add3(vGravity);
            pParticle->Pos.Add3(Vel);
        }

        if (bTurbulence && pEmitter->fTurbulanceCtr >= pEmitterInfo->Turbulence.vec.w)
        {
            ApplyTurbulence(pParticle, pEmitterInfo, LocTurbulence);
        }

        Pos.Copy3(pParticle->Pos);

        if (!(pEmitter->nFlags & PEMITTER_FLAG_SUBMIT) || pEmitter->iCullStatus != 0)
        {
            continue;
        }

        SetParticleColor(pColor, pEmitterInfo, fTRatio);
        float fScale = GetParticleScale(pEmitterInfo, fTRatio);

        float fSpin = GetParticleSpin(pParticle, pEmitterInfo);
        pEmitter->pSubmitCB(pParticle, pPos, fSpin, fScale, pColor, pEmitter->pCBData);
    }
}

void ParticleProcessType1(pemitter* pEmitter, float fTDelta)
{
    particle* pParticle;
    PVector4 Vel;
    PVector4 vGravity;
    PVector4 Pos;
    PVector4 Color;

    pemitterinfo* pEmitterInfo = pEmitter->pInfo;
    PVector4* pColor = &Color;
    PVector4* pPos = &Pos;

    pEmitter->pLL->pTracer = pEmitter->pLL->pHead;
    while ((pParticle = (particle*)pEmitter->pLL->pTracer) != NULL)
    {
        pEmitter->pLL->pTracer = pEmitter->pLL->pTracer->pNext;
        pParticle->Vel.vec.w += fTDelta;
        if (pParticle->Vel.vec.w >= pParticle->Pos.vec.w)
        {
            ParticleFree(pEmitter, pParticle);
            continue;
        }

        if (!(pEmitter->nFlags & PEMITTER_FLAG_SUBMIT) || pEmitter->iCullStatus != 0)
        {
            continue;
        }

        float fTRatio = pParticle->Vel.vec.w / pParticle->Pos.vec.w;
        Pos.Copy3(pParticle->Pos);

        Vel.Scale3(pParticle->Vel, pParticle->Vel.vec.w);
        Pos.Add3(Vel);

        float fGravityScale = 0.5f * (pParticle->Vel.vec.w * (pEmitterInfo->fGravity * pParticle->Vel.vec.w));
        vGravity.Scale3(pEmitter->vLocalGravity, fGravityScale);
        Pos.Add3(vGravity);

        SetParticleColor(pColor, pEmitterInfo, fTRatio);
        float fScale = GetParticleScale(pEmitterInfo, fTRatio);

        float fSpin = GetParticleSpin(pParticle, pEmitterInfo);
        pEmitter->pSubmitCB(pParticle, pPos, fSpin, fScale, pColor, pEmitter->pCBData);
    }
}

void ParticleProcessType2(pemitter* pEmitter, float fTDelta)
{
    particle* pParticle;
    PVector4 Vel;
    PVector4 vGravity;
    PVector4 Pos;
    PVector4 Color;

    pemitterinfo* pEmitterInfo = pEmitter->pInfo;
    PVector4* pColor = &Color;
    PVector4* pPos = &Pos;

    pEmitter->pLL->pTracer = pEmitter->pLL->pHead;
    while ((pParticle = (particle*)pEmitter->pLL->pTracer) != NULL)
    {
        pEmitter->pLL->pTracer = pEmitter->pLL->pTracer->pNext;
        pParticle->Vel.vec.w += fTDelta;
        if (pParticle->Vel.vec.w >= pParticle->Pos.vec.w)
        {
            ParticleFree(pEmitter, pParticle);
            continue;
        }

        if (!(pEmitter->nFlags & PEMITTER_FLAG_SUBMIT) || pEmitter->iCullStatus != 0)
        {
            continue;
        }

        float fTRatio = pParticle->Vel.vec.w / pParticle->Pos.vec.w;
        Pos.Copy3(pParticle->Pos);

        Vel.Scale3(pParticle->Vel, pParticle->Vel.vec.w);
        Pos.Add3(Vel);

        float fGravityScale = 0.5f * (pParticle->Vel.vec.w * (pEmitterInfo->fGravity * pParticle->Vel.vec.w));
        vGravity.Scale3(pEmitter->vLocalGravity, fGravityScale);
        Pos.Add3(vGravity);
        float fSpin = 0.0f;

        SetParticleColor(pColor, pEmitterInfo, fTRatio);
        float fScale = GetParticleScale(pEmitterInfo, fTRatio);

        fSpin = fSpin + kDegToRad * pEmitterInfo->fRot;
        pEmitter->pSubmitCB(pParticle, pPos, fSpin, fScale, pColor, pEmitter->pCBData);
    }
}
#endif

extern "C" void PEmitterSubmitParticles(pemitter* pEmitter, float fTDelta)
{
    float fERDelta = (pEmitter->nFlags & PEMITTER_FLAG_PAUSED) ? 0.0f : fTDelta;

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

    if (!pPSystem)
    {
        return;
    }

    pPSystem->pLL->pTracer = pPSystem->pLL->pHead;
    while ((pEmitter = (pemitter*)LLGetTracerData(pPSystem->pLL)) != NULL)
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

// POTENTIAL RETAIL BUG: returns nothing
extern "C" void PSystemIsEmpty(psystem* pPSystem)
{
    if (!pPSystem)
    {
        return;
    }
    pPSystem->pLL->pTracer = pPSystem->pLL->pHead;
    while (LLGetTracerData(pPSystem->pLL) != NULL)
    {
        pPSystem->pLL->pTracer = pPSystem->pLL->pTracer->pNext;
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
    if (!pEmitter->pParentNode)
    {
        return;
    }
    pEmitter->pParentNode->nUsrFlags |= LLNode::kUsrFlagKeepData;
    LLDeleteNode(pEmitter->pParentPSystem->pLL, pEmitter->pParentNode);
    pEmitter->pParentNode = NULL;
    pEmitter->pParentPSystem = NULL;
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
