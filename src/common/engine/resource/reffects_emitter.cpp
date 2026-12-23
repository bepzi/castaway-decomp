#include "common/engine/resource/reffects_emitter.h"
#include "common/base/core/e_debug.h"
#include "common/base/e_standard_heap.h"
#include "common/base/core/e_typeinfo.h"
#include "common/engine/effects/fastparticlebirthdatangc.h"
#include "common/engine/effects/fastparticleemitterinitdata.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/base/core/e_dataheader.h"
#include "common/engine/resource/fastparticleemitterinitdatav1.h"
#include "common/base/core/e_file.h"
#include "common/base/e_standard_macros.h"

E_IMPLEMENT_TYPE(REffectsEmitter, 1);

REffectsEmitter::REffectsEmitter()
{
    m_pEmitterInitData = NULL;
    m_pParticleBirthData = NULL;
    m_pTexture = NULL;
    m_resourceFlags = 0;
}

REffectsEmitter::~REffectsEmitter() { Deallocate(); }

void REffectsEmitter::Deallocate()
{
    DelRefSubResources();
    if (m_pParticleBirthData)
    {
        MainHeap()->Free(m_pParticleBirthData);
        if (m_resourceFlags & kResourceFlagOwnsInitData)
        {
            MainHeap()->Free(m_pEmitterInitData);
        }
        m_pEmitterInitData = NULL;
        m_pParticleBirthData = NULL;
    }
}

void REffectsEmitter::DelRefSubResources()
{
    if (m_pTexture)
    {
        m_pTexture->DelRef();
        m_pTexture = NULL;
    }
}

void REffectsEmitter::AddRefSubResources()
{
    m_pTexture = NULL;
    if (m_pEmitterInitData && m_pEmitterInitData->m_textureID)
    {
        m_pTexture = _textureman.AddRef(m_pEmitterInitData->m_textureID, NULL, 0);
    }
}

bool REffectsEmitter::TryIncrementSubResources()
{
    EResource* pRes;
    if (m_pEmitterInitData && m_pEmitterInitData->m_textureID)
    {
        if (!_textureman.TryIncrementResource(m_pEmitterInitData->m_textureID, &pRes))
        {
            return false;
        }
        m_pTexture = (ERTexture*)pRes;
    }
    return true;
}

void CopyV1EmitterInitData(Effects::FastParticleEmitterInitData* pDest, FastParticleEmitterInitDataV1* pSrc)
{
    memcpy(pDest, pSrc, (char*)&pDest->m_hardLifetime - (char*)pDest);
    pDest->m_hardLifetime = pSrc->m_hardLifetime;
    pDest->m_burstParticleCount = pSrc->m_burstParticleCount;
    pDest->m_burstParticleCountRange = pSrc->m_burstParticleCountRange;
    pDest->m_RandomAlphaRange = pSrc->m_RandomAlphaRange;
    pDest->m_initialAngle = pSrc->m_initialAngle;
    pDest->m_arcAngle = pSrc->m_arcAngle;
    pDest->m_offsetPosition = pSrc->m_offsetPosition;
    pDest->m_angleLimit = pSrc->m_angleLimit;
    pDest->m_colorMixerBase = pSrc->m_colorMixerBase;
    pDest->m_burstPeriodRange = pSrc->m_burstPeriodRange;
    pDest->m_colorMixerRange = pSrc->m_colorMixerRange;
    pDest->m_seed = pSrc->m_seed;
    pDest->m_uvanimPeriod = pSrc->m_uvanimPeriod;
    pDest->m_uvanimOOPeriod = pSrc->m_uvanimOOPeriod;
    pDest->m_radiusSpeed = pSrc->m_radiusSpeed;
    pDest->m_radiusDrag = pSrc->m_radiusDrag;
    pDest->m_useEmitterVelocity = pSrc->m_useEmitterVelocity;
    pDest->m_iUVMirroring = pSrc->m_iUVMirroring;
    pDest->m_uiAlphaTestValue = pSrc->m_uiAlphaTestValue;
    pDest->m_textureID = pSrc->m_textureID;
    // POTENTIAL RETAIL BUG: m_delayBeforeStart stays uninitialized
    pDest->m_nudgeTowardsCamera = 0.0f;
}

static const int kEmitterVersionV1 = 1;
static const int kEmitterVersionNoNudge = 2;
static const int kEmitterVersionMax = 3;

void REffectsEmitter::OldLoad(EFile* binaryFile)
{
    DelRefSubResources();
    if (m_pParticleBirthData)
    {
        MainHeap()->Free(m_pParticleBirthData);
        if (m_resourceFlags & kResourceFlagOwnsInitData)
        {
            MainHeap()->Free(m_pEmitterInitData);
        }
        m_pEmitterInitData = NULL;
        m_pParticleBirthData = NULL;
    }

    if (!binaryFile)
    {
        return;
    }

    EDataHeader resourceHeader;
    if (resourceHeader.Read(*binaryFile, 'EEMT', kEmitterVersionV1, kEmitterVersionV1))
    {
        E_ASSERT(resourceHeader.GetName());
        SetResSize(resourceHeader.m_nSize);

        m_pParticleBirthData =
            (FastParticleBirthDataNgc*)MainHeap()->MallocAlignedWrapper(resourceHeader.m_nSize, 64, 0, 0);
        m_pEmitterInitData = (Effects::FastParticleEmitterInitData*)MainHeap()->MallocAlignedWrapper(
            sizeof(*m_pEmitterInitData), 16, 0, 0);
        m_resourceFlags |= kResourceFlagOwnsInitData;

        FastParticleBirthDataNgc* pData = m_pParticleBirthData;
        binaryFile->Read(pData, resourceHeader.m_nSize);
        CopyV1EmitterInitData(m_pEmitterInitData, (FastParticleEmitterInitDataV1*)(pData + 1));
        AddRefSubResources();
    }
    else
    {
        return;
    }
}

void REffectsEmitter::Load(EFile* binaryFile)
{
    DelRefSubResources();
    if (m_pParticleBirthData)
    {
        MainHeap()->Free(m_pParticleBirthData);
        if (m_resourceFlags & kResourceFlagOwnsInitData)
        {
            MainHeap()->Free(m_pEmitterInitData);
        }
        m_pEmitterInitData = NULL;
        m_pParticleBirthData = NULL;
    }

    if (!binaryFile)
    {
        return;
    }

    EDataHeader resourceHeader;
    if (resourceHeader.Read(*binaryFile, 'EEMT', kEmitterVersionNoNudge, kEmitterVersionMax))
    {
        E_ASSERT(resourceHeader.GetName());
        SetResSize(resourceHeader.m_nSize);

        unsigned int allocSize = sizeof(*m_pParticleBirthData) + sizeof(*m_pEmitterInitData);
        if (resourceHeader.m_nSize >= allocSize)
        {
            allocSize = resourceHeader.m_nSize;
        }
        FastParticleBirthDataNgc* pData =
            (FastParticleBirthDataNgc*)MainHeap()->MallocAlignedWrapper(allocSize, 64, 0, 0);
        m_pParticleBirthData = pData;
        m_pEmitterInitData = (Effects::FastParticleEmitterInitData*)(pData + 1);

        binaryFile->Read(pData, resourceHeader.m_nSize);
        AddRefSubResources();
        if (resourceHeader.m_nVersion == kEmitterVersionNoNudge)
        {
            m_pEmitterInitData->m_nudgeTowardsCamera = 0.0f;
        }
    }
    else
    {
        OldLoad(binaryFile);
        return;
    }
}

void REffectsEmitter::Refresh(EFile* pFile)
{
    if (!pFile)
    {
        return;
    }

    DelRefSubResources();
    if (m_pParticleBirthData)
    {
        MainHeap()->Free(m_pParticleBirthData);
        if (m_resourceFlags & kResourceFlagOwnsInitData)
        {
            MainHeap()->Free(m_pEmitterInitData);
        }
        m_pEmitterInitData = NULL;
        m_pParticleBirthData = NULL;
    }

    Load(pFile);
    m_resourceFlags |= kResourceFlagRefreshed;
}
