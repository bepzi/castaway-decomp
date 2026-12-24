#include "common/engine/graphics/particleprocess.h"
#include "common/base/core/e_math.h"
#include "common/base/core/e_vec4.h"

static const float kInvPi = 1.0f / PI;
static const float kPrevPosLifeScale = 0.5f;
static const float kPPrevPosLifeScale = 0.25f;

enum SpriteVector
{
    kSpritePos,
    kSpriteSpin,
    kSpriteUV,
    kVectorsPerSprite
};

static const int kVectorsPerPointSprite = 2;

struct ParticleSpin
{
    float fAngle;
    int bFlipped;
    int pad[2];
} __attribute__((aligned(16)));

#define COPY_QUAD(dest, src) *(long long*)&(dest) = *(const long long*)&(src)

static inline void AdvanceParticle(PVector4& vRatio,
                                   particle* pParticle,
                                   const pemitter* pEmitter,
                                   const pemitterinfo* pInfo,
                                   float fTDelta)
{
    int oldIntr = DIntr();
    PVector4* pPos = &pParticle->Pos;
    const PVector4* pGravity = &pEmitter->vLocalGravity;
    PVector4* pRatio = &vRatio;
    const float* pDrag = &pInfo->fDrag;
    __asm__ __volatile__(
        "qmtc2 %4, $vf2\n\t"
        "lqc2 $vf1, 0x0(%2)\n\t"
        "lqc2 $vf4, 0x0(%0)\n\t"
        "lqc2 $vf5, 0x10(%0)\n\t"
        "lqc2 $vf6, 0x20(%0)\n\t"
        "lqc2 $vf7, 0x30(%0)\n\t"
        "lqc2 $vf8, 0x0(%3)\n\t"
        "vdiv $Q, $vf5w, $vf4w\n\t"
        "vmulx.xyz $vf9, $vf5, $vf2x\n\t"
        "vmulx.xyz $vf8, $vf8, $vf2x\n\t"
        "vadd.xyz $vf7, $vf0, $vf6\n\t"
        "nop\n\t"
        "vmulx.xyz $vf9, $vf9, $vf1x\n\t"
        "vmulw.xyz $vf8, $vf8, $vf1w\n\t"
        "vadd.xyz $vf6, $vf0, $vf4\n\t"
        "vaddq.x $vf11, $vf0, $Q\n\t"
        "vadd.xyz $vf5, $vf5, $vf9\n\t"
        "nop\n\t"
        "sqc2 $vf6, 0x20(%0)\n\t"
        "sqc2 $vf7, 0x30(%0)\n\t"
        "vmulx.xyz $vf10, $vf5, $vf2x\n\t"
        "vadd.xyz $vf5, $vf5, $vf8\n\t"
        "nop\n\t"
        "nop\n\t"
        "vadd.xyz $vf4, $vf4, $vf10\n\t"
        "sqc2 $vf11, 0x0(%1)\n\t"
        "sqc2 $vf5, 0x10(%0)\n\t"
        "sqc2 $vf4, 0x0(%0)"
        :
        : "r"(pPos), "r"(pRatio), "r"(pDrag), "r"(pGravity), "r"(fTDelta)
        : "memory");
    if (oldIntr)
    {
        EIntr();
    }
}

void ParticleProcess(pemitter* pEmitter, float fTDelta)
{
    particle* pParticle;
    PVector4 vTurbulence;
    PVector4 vPos;
    PVector4 vColor;
    PVector4 vRatio;

    pemitterinfo* pEmitterInfo = pEmitter->pInfo;
    PVector4* pColor = &vColor;
    PVector4* pPos = &vPos;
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

        AdvanceParticle(vRatio, pParticle, pEmitter, pEmitterInfo, fTDelta);
        float fTRatio = vRatio.vec.x;

        if (bTurbulence && pEmitter->fTurbulanceCtr >= pEmitterInfo->Turbulence.vec.w)
        {
            ApplyTurbulence(pParticle, pEmitterInfo, vTurbulence);
        }

        if (!(pEmitter->nFlags & PEMITTER_FLAG_SUBMIT) || pEmitter->iCullStatus != 0)
        {
            continue;
        }

        SetParticleColor(pColor, pEmitterInfo, fTRatio);
        float fScale = GetParticleScale(pEmitterInfo, fTRatio);
        float fSpin = pParticle->PrevPos.vec.w + pParticle->PrevPos.vec.w * pParticle->Vel.vec.w;
        if (pEmitter->pSubmitCB)
        {
            fSpin += pEmitterInfo->fRot;
            // POTENTIAL RETAIL BUG: vPos is never set
            pEmitter->pSubmitCB(pParticle, pPos, fSpin, fScale, pColor, pEmitter->pCBData);
        }
    }
}

#define SET_SPIN(spin, fAngle)                       \
    float fWholeTurns = (int)(fAngle * kInvPi) * PI; \
    if (fAngle > 0.0f)                               \
    {                                                \
        fAngle -= fWholeTurns;                       \
    }                                                \
    else                                             \
    {                                                \
        fAngle += fWholeTurns;                       \
    }                                                \
    *(long long*)&(spin) = 0;                        \
    while (fAngle > PI)                              \
    {                                                \
        fAngle -= 2.0f * PI;                         \
    }                                                \
    while (fAngle < -PI)                             \
    {                                                \
        fAngle += 2.0f * PI;                         \
    }                                                \
    if (fAngle < -0.5f * PI)                         \
    {                                                \
        (spin).fAngle = fAngle + PI;                 \
        (spin).bFlipped = 1;                         \
    }                                                \
    else if (fAngle > 0.5f * PI)                     \
    {                                                \
        (spin).fAngle = fAngle - PI;                 \
        (spin).bFlipped = 1;                         \
    }                                                \
    else                                             \
    {                                                \
        (spin).fAngle = fAngle;                      \
    }

void ParticleProcessType0(pemitter* pEmitter, float fTDelta)
{
    particle* pParticle;
    PVector4 vTurbulence;
    ParticleSpin spin;
    float fAngle;
    PVector4 vRatio;
    PVector4* pSpin;
    PVector4* pUV;
    PVector4* pVector = g_pParticleVectors;
    pemitterinfo* pEmitterInfo = pEmitter->pInfo;
    int nExtraSprites = 0;
    float fTRatio = 0.0f;
    static EA_ALIGNED(EVec4, vFullUV(0.0f, 0.0f, 1.0f, 1.0f), 16);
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

        pSpin = pVector + kSpriteSpin;
        pUV = pVector + kSpriteUV;

        float fTDeltadt = fTDelta;
        float fTDeltaRate = kMaxStepTime;
        if (fTDelta <= kMaxSingleStepTime)
        {
            fTDeltaRate = fTDelta;
        }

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

            didItOnce = true;
            fTDeltadt -= fTDeltaRate;
            AdvanceParticle(vRatio, pParticle, pEmitter, pEmitterInfo, fTDeltadtIn);
        }

        if (bTurbulence && pEmitter->fTurbulanceCtr >= pEmitterInfo->Turbulence.vec.w)
        {
            ApplyTurbulence(pParticle, pEmitterInfo, vTurbulence);
        }

        if (!(pEmitter->nFlags & PEMITTER_FLAG_SUBMIT) || pEmitter->iCullStatus != 0)
        {
            continue;
        }

        fTRatio = vRatio.vec.x;
        COPY_QUAD(*pVector, pParticle->Pos);

        if (pEmitterInfo->nFlags & PEMITTERINFO_FLAG_ANIMATED_CELLS)
        {
            int nFrame = (int)(pParticle->Vel.vec.w / pEmitterInfo->fDataSetRate);
            pParticle->PPrevPos.vec.w = nFrame % pEmitterInfo->DataSetMax;
        }

        if (pEmitterInfo->nFlags & (PEMITTERINFO_FLAG_CELLS | PEMITTERINFO_FLAG_ANIMATED_CELLS))
        {
            float fCellU = pEmitterInfo->fCellU;
            float fCellV = pEmitterInfo->fCellV;
            float fCell = pParticle->PPrevPos.vec.w;
            int nColumns = (int)(1.0f / fCellU);
            if (nColumns == 0)
            {
                nColumns = 1;
            }
            int nRow = (int)(fCell / nColumns);
            int nColumn = (int)(fCell - nRow * nColumns);
            pUV->vec.x = nColumn * fCellU;
            pUV->vec.y = nRow * fCellV;
            pUV->vec.z = pUV->vec.x + fCellU;
            pUV->vec.w = pUV->vec.y + fCellV;
        }
        else
        {
            COPY_QUAD(*pUV, vFullUV);
        }

        fAngle = GetParticleSpin(pParticle, pEmitterInfo);
        SET_SPIN(spin, fAngle);
        COPY_QUAD(*pSpin, spin);
        pVector->vec.w = fTRatio;
        pVector += kVectorsPerSprite;

        if (pEmitterInfo->nFlags & PEMITTERINFO_FLAG_DRAW_PREV_POS)
        {
            const PVector4* pPrev = pVector - kVectorsPerSprite;
            COPY_QUAD(pVector[kSpriteUV], pPrev[kSpriteUV]);
            COPY_QUAD(pVector[kSpriteSpin], pPrev[kSpriteSpin]);
            COPY_QUAD(pVector[kSpritePos], pParticle->PrevPos);
            pVector->vec.w = fTRatio * kPrevPosLifeScale;
            pVector += kVectorsPerSprite;
            nExtraSprites++;
        }
        if (pEmitterInfo->nFlags & PEMITTERINFO_FLAG_DRAW_PPREV_POS)
        {
            const PVector4* pPrev = pVector - kVectorsPerSprite;
            COPY_QUAD(pVector[kSpriteUV], pPrev[kSpriteUV]);
            COPY_QUAD(pVector[kSpriteSpin], pPrev[kSpriteSpin]);
            COPY_QUAD(pVector[kSpritePos], pParticle->PPrevPos);
            pVector->vec.w = fTRatio * kPPrevPosLifeScale;
            pVector += kVectorsPerSprite;
            nExtraSprites++;
        }
    }

    g_nParticleSprites = (pEmitter->nFlags & PEMITTER_FLAG_SUBMIT) ? pEmitter->pLL->nNumElements + nExtraSprites : 0;
}

void ParticleProcessType1(pemitter* pEmitter, float fTDelta)
{
    particle* pParticle;
    ParticleSpin spin;
    float fAngle;
    PVector4* pVector = g_pParticleVectors;
    pemitterinfo* pEmitterInfo = pEmitter->pInfo;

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

        PVector4* pPos = pVector + kSpritePos;
        PVector4* pSpin = pVector + kSpriteSpin;

        // POTENTIAL RETAIL BUG: the spin overwrites the constant
        static EA_ALIGNED(EVec4, vHalf(0.5f, 0.0f, 0.0f, 0.0f), 16);
        int oldIntr = DIntr();
        const PVector4* pParticlePos = &pParticle->Pos;
        const PVector4* pGravity = &pEmitter->vLocalGravity;
        const float* pDrag = &pEmitterInfo->fDrag;
        const PVector4* pPrevPos = &pParticle->PrevPos;
        const PVector4* pPPrevPos = &pParticle->PPrevPos;
        __asm__ __volatile__(
            "lqc2 $vf4, 0x0(%2)\n\t"
            "lqc2 $vf5, 0x10(%2)\n\t"
            "vdiv $Q, $vf5w, $vf4w\n\t"
            "lqc2 $vf1, 0x0(%5)\n\t"
            "lqc2 $vf8, 0x0(%4)\n\t"
            "vmulw.w $vf1, $vf1, $vf5w\n\t"
            "vmulw.xyz $vf12, $vf5, $vf5w\n\t"
            "vmulw.xyz $vf8, $vf8, $vf5w\n\t"
            "lqc2 $vf9, 0x0(%1)\n\t"
            "vmulq.w $vf11, $vf0, $Q\n\t"
            "vadda.xyz $ACC, $vf4, $vf12\n\t"
            "vmulw.xyz $vf8, $vf8, $vf1w\n\t"
            "lqc2 $vf13, 0x0(%3)\n\t"
            "vmulw.w $vf14, $vf13, $vf5w\n\t"
            "nop\n\t"
            "vmaddx.xyz $vf11, $vf8, $vf9x\n\t"
            "nop\n\t"
            "sqc2 $vf14, 0x0(%1)\n\t"
            "sqc2 $vf11, 0x0(%0)"
            :
            : "r"(pPos), "r"(&vHalf), "r"(pParticlePos), "r"(pPrevPos), "r"(pGravity), "r"(pDrag), "r"(pPPrevPos)
            : "memory");
        if (oldIntr)
        {
            EIntr();
        }
        fAngle = pParticle->PrevPos.vec.w + vHalf.w + pEmitterInfo->fRot;
        SET_SPIN(spin, fAngle);
        COPY_QUAD(*pSpin, spin);
        pVector += kVectorsPerPointSprite;
    }

    g_nParticleSprites = (pEmitter->nFlags & PEMITTER_FLAG_SUBMIT) ? pEmitter->pLL->nNumElements : 0;
}

void ParticleProcessType2(pemitter* pEmitter, float fTDelta)
{
    particle* pParticle;
    PVector4* pVector = g_pParticleVectors;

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

        if ((pEmitter->nFlags & PEMITTER_FLAG_SUBMIT) && pEmitter->iCullStatus == 0)
        {
            COPY_QUAD(pVector[0], pParticle->Pos);
            COPY_QUAD(pVector[1], pParticle->Vel);
            pVector += kVectorsPerPointSprite;
        }
    }

    g_nParticleSprites = (pEmitter->nFlags & PEMITTER_FLAG_SUBMIT) ? pEmitter->pLL->nNumElements : 0;
}
