#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/egepackedparticle.h"
#include "common/engine/graphics/particleprocess.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_math.h"

static const int kParticlesPerBatch = 32;

extern "C" void PEmitterCalcBounds(pemitter* pEmitter)
{
    PVector4& vMin = pEmitter->pInfo->AABBMin;
    PVector4& vMax = pEmitter->pInfo->AABBMax;
    const particle* pParticle = (const particle*)pEmitter->pLL->pHead;
    if (!pParticle)
    {
        return;
    }

    vMin.Copy3(pParticle->Pos);
    vMax.Copy3(pParticle->Pos);
    for (; pParticle; pParticle = (const particle*)pParticle->pNext)
    {
        const PVector4& vPos = pParticle->Pos;
        if (vPos.vec.x < vMin.vec.x)
        {
            vMin.vec.x = vPos.vec.x;
        }
        if (vPos.vec.y < vMin.vec.y)
        {
            vMin.vec.y = vPos.vec.y;
        }
        if (vPos.vec.z < vMin.vec.z)
        {
            vMin.vec.z = vPos.vec.z;
        }
        if (vPos.vec.x > vMax.vec.x)
        {
            vMax.vec.x = vPos.vec.x;
        }
        if (vPos.vec.y > vMax.vec.y)
        {
            vMax.vec.y = vPos.vec.y;
        }
        if (vPos.vec.z > vMax.vec.z)
        {
            vMax.vec.z = vPos.vec.z;
        }
    }
}

extern "C" void PEmitterCull(pemitter* pEmitter, E3DWindow* pWin)
{
    const pemitterinfo* pInfo = pEmitter->pInfo;
    EBound3 box(*(const EVec3*)pEmitter->LcsWcs.m[3]);
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            float fMin = pInfo->AABBMin.v[j] * pEmitter->LcsWcs.m[j][i];
            float fMax = pInfo->AABBMax.v[j] * pEmitter->LcsWcs.m[j][i];
            box.vMin[i] += fMin < fMax ? fMin : fMax;
            box.vMax[i] += fMin < fMax ? fMax : fMin;
        }
    }
    pEmitter->iCullStatus = pWin->Test(box) == E_VIS_CULLED;
}

extern "C" particle* PEmitterCreateParticle(pemitter* pEmitter, const PVector4& vPos, const PVector4& vVel)
{
    particle* pParticle = (particle*)PoolAlloc(g_pParticlePool);
    if (!pParticle)
    {
        return NULL;
    }

    LLAddNode(pEmitter->pLL, (LLNode*)pParticle);
    pParticle->Pos.Copy3(vPos);
    pParticle->PrevPos.Copy3(vPos);
    pParticle->PPrevPos.Copy3(vPos);
    pParticle->Vel.Copy3(vVel);
    if (pEmitter->pCreateCB)
    {
        pEmitter->pCreateCB(pEmitter, &pParticle->Pos, &pParticle->Vel);
    }

    const pemitterinfo* pInfo = pEmitter->pInfo;
    pParticle->Pos.vec.w = pInfo->fLifeMin + Effects::Rand2f() * pInfo->fLifeVar;
    pParticle->Vel.vec.w = 0.0f;
    pParticle->PrevPos.vec.w = Effects::Rand2f() * pInfo->fSpinVar;
    if (pInfo->nFlags & PEMITTERINFO_FLAG_CELLS)
    {
        pParticle->PPrevPos.vec.w = (int)(Effects::Rand2f() * pInfo->DataSetMax);
    }
    else
    {
        pParticle->PPrevPos.vec.w = 0.0f;
    }
    return pParticle;
}

extern "C" void PEmitterEmitParticles(pemitter* pEmitter, float fTDelta)
{
    PVector4 vPos;
    PVector4 vVel;
    const pemitterinfo* pInfo = pEmitter->pInfo;

    if (pEmitter->fTurbulanceCtr >= pInfo->Turbulence.vec.w)
    {
        pEmitter->fTurbulanceCtr = 0.0f;
    }
    pEmitter->fTurbulanceCtr += fTDelta;

    pEmitter->fTime += fTDelta;
    if (pInfo->fELife > 0.0f && pEmitter->fTime > pInfo->fELife)
    {
        if (pEmitter->fTime < pInfo->fELife + pInfo->fEInterval)
        {
            return;
        }
        pEmitter->fTime = 0.0f;
        if (pEmitter->pIntervalCB)
        {
            pEmitter->pIntervalCB(pEmitter->pCBIntervalData);
        }
    }

    pEmitter->fFracP += pInfo->fERate * fTDelta;
    int nParticles = (int)pEmitter->fFracP;
    pEmitter->fFracP -= nParticles;
    for (int i = 0; i < nParticles && pEmitter->pLL->nNumElements < pInfo->nMaxParticles; i++)
    {
        float fSpeed = pInfo->fVelMin + Effects::Rand2f() * pInfo->fVelVar;
        vPos.vec.x = (Effects::Rand2f() - 0.5f) * pInfo->fPlaneW;
        vPos.vec.y = (Effects::Rand2f() - 0.5f) * pInfo->fPlaneH;
        vPos.vec.z = 0.0f;
        vVel.vec.x = (2.0f * Effects::Rand2f() - 1.0f) * pInfo->fConeRad * fSpeed;
        vVel.vec.y = (2.0f * Effects::Rand2f() - 1.0f) * pInfo->fConeRad * fSpeed;
        vVel.vec.z = fSpeed;
        if (!PEmitterCreateParticle(pEmitter, vPos, vVel))
        {
            return;
        }
    }
}

static inline void TransformPosition(PVector4& vOut, const PMatrix4& mat, const PVector4& v)
{
    vOut.vec.x = v.vec.x * mat.mat.m00 + v.vec.y * mat.mat.m10 + v.vec.z * mat.mat.m20 + mat.mat.m30;
    vOut.vec.y = v.vec.x * mat.mat.m01 + v.vec.y * mat.mat.m11 + v.vec.z * mat.mat.m21 + mat.mat.m31;
    vOut.vec.z = v.vec.x * mat.mat.m02 + v.vec.y * mat.mat.m12 + v.vec.z * mat.mat.m22 + mat.mat.m32;
}

extern "C" void PEmitterDrawParticles(ERC* prc, const pemitter* pEmitter)
{
    EGEPackedParticle batch[kParticlesPerBatch];
    PVector4 vPos;
    PVector4 vColor;
    const pemitterinfo* pInfo = pEmitter->pInfo;
    int nParticles = 0;

    if (pEmitter->iCullStatus != 0)
    {
        return;
    }

    const particle* pParticle = (const particle*)pEmitter->pLL->pHead;
    for (; pParticle; pParticle = (const particle*)pParticle->pNext)
    {
        EGEPackedParticle* pPacked = &batch[nParticles];
        float fTRatio = pParticle->Vel.vec.w / pParticle->Pos.vec.w;
        float fScale = GetParticleScale(pInfo, fTRatio) * pEmitter->fScale;
        SetParticleColor(&vColor, pInfo, fTRatio);

        TransformPosition(vPos, pEmitter->LcsWcs, pParticle->Pos);
        pPacked->x = vPos.vec.x;
        pPacked->y = vPos.vec.y;
        pPacked->z = vPos.vec.z;
        float fSpin = GetParticleSpin(pParticle, pInfo);
        while (fSpin > PI)
        {
            fSpin -= 2.0f * PI;
        }
        while (fSpin < -PI)
        {
            fSpin += 2.0f * PI;
        }
        pPacked->rot180 = 0;
        if (fSpin < -0.5f * PI)
        {
            fSpin += PI;
            pPacked->rot180 = 1;
        }
        else if (fSpin > 0.5f * PI)
        {
            fSpin -= PI;
            pPacked->rot180 = 1;
        }
        pPacked->rot = fSpin;
        pPacked->width = fScale * pInfo->fScaleMulX;
        pPacked->height = fScale * pInfo->fScaleMulY;
        pPacked->r = (unsigned int)vColor.vec.x;
        pPacked->g = (unsigned int)vColor.vec.y;
        pPacked->b = (unsigned int)vColor.vec.z;
        pPacked->a = (unsigned int)vColor.vec.w;

        if (pInfo->nFlags & (PEMITTERINFO_FLAG_CELLS | PEMITTERINFO_FLAG_ANIMATED_CELLS))
        {
            int nColumns = (int)(1.0f / pInfo->fCellU);
            int nCell = (int)pParticle->PPrevPos.vec.w;
            if (pInfo->nFlags & PEMITTERINFO_FLAG_ANIMATED_CELLS)
            {
                nCell = (int)(pParticle->Vel.vec.w / pInfo->fDataSetRate) % pInfo->DataSetMax;
            }
            pPacked->u1 = pInfo->fCellOrgU + (nCell % nColumns) * pInfo->fCellU;
            pPacked->v1 = pInfo->fCellOrgV + (nCell / nColumns) * pInfo->fCellV;
            pPacked->u2 = pPacked->u1 + pInfo->fCellU;
            pPacked->v2 = pPacked->v1 + pInfo->fCellV;
        }
        else
        {
            pPacked->u1 = 0.0f;
            pPacked->v1 = 0.0f;
            pPacked->u2 = 1.0f;
            pPacked->v2 = 1.0f;
        }

        nParticles++;
        if (nParticles == kParticlesPerBatch)
        {
            prc->ParticleListRot(nParticles, batch);
            nParticles = 0;
        }
    }
    prc->ParticleListRot(nParticles, batch);
}
