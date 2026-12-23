#include "common/engine/resource/rparticle.h"
#include "common/base/core/e_debug.h"
#include "common/engine/manager/particleman.h"
#include <EASTL/algorithm.h>
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include "common/base/core/e_array.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/resource/e_rcharacter.h"
#include "common/engine/resource/e_rambientscore.h"
#include "common/engine/resource/e_rsoundevent.h"
#include "common/engine/resource/e_rbinary.h"
#include "common/engine/resource/e_rdataset.h"
#include "common/engine/resource/e_redithtreeset.h"
#include "common/engine/resource/e_resprefetch.h"
#include "common/engine/resource/e_rflash.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/resource/e_rsocialanimationset.h"
#include "common/engine/resource/e_rsoundtrackdata.h"
#include "common/engine/resource/reffects_attachment.h"
#include "common/engine/resource/reffects_emitter.h"
#include "common/engine/resource/reffects_sequencer.h"
#include "common/base/core/e_typeinfo.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_shaderman.h"
#include "target/game/level/pemitterinfo.h"
#include "common/base/core/e_dataheader.h"
#include "common/base/stdio/ea_printf.h"

E_IMPLEMENT_TYPE(RParticle, 0);

struct ParticleHeader
{
    int version;
    int empty[3];
    int size;
};

static const int kParticleVersion = 14;

RParticle::RParticle()
{
    m_pData = NULL;
    m_iResource = 0;
    for (int i = 0; i < kMaxResources; i++)
    {
        m_pResource[i] = NULL;
    }
}

inline void RParticle::operator delete(void* p) { _particleman.Free(p); }
RParticle::~RParticle() { Deallocate(); }

void RParticle::Deallocate()
{
    DelRefSubResources();
    _particleman.Free(m_pData);
    m_pData = NULL;
}

void RParticle::DelRefSubResources()
{
    pemitterinfo* pInfo = (pemitterinfo*)m_pData;
    if (!pInfo)
    {
        return;
    }

    for (int i = 0; i < m_iResource; i++)
    {
        if (!m_pResource[i])
        {
            continue;
        }

        EResource* pRes = *(EResource**)pInfo->TableInfo[i].sName;
        unsigned int id = pRes->GetResId();
        pRes->DelRef();
        m_pResource[i] = NULL;
        *(unsigned int*)pInfo->TableInfo[i].sName = id;
    }
}

void RParticle::AddRefSubResources()
{
    pemitterinfo* pInfo = (pemitterinfo*)m_pData;
    if (!m_pData)
    {
        return;
    }

    if (pInfo->nFlags & PEMITTERINFO_FLAG_MODEL)
    {
        unsigned int* resId = (unsigned int*)pInfo->TableInfo[0].sName;
        m_pResource[0] = _modelman.AddRef(*resId, NULL, 0);
        *resId = (unsigned int)m_pResource[0];
    }
    else if (pInfo->nFlags & PEMITTERINFO_FLAG_MODELS)
    {
        for (int i = 0; i < m_iResource; i++)
        {
            unsigned int* resId = (unsigned int*)pInfo->TableInfo[i].sName;
            m_pResource[i] = _modelman.AddRef(*resId, NULL, 0);
            *resId = (unsigned int)m_pResource[i];
        }
    }
    else
    {
        unsigned int* resId = (unsigned int*)pInfo->TableInfo[0].sName;
        m_pResource[0] = _shaderman.AddRef(*resId, NULL, 0);
        *resId = (unsigned int)m_pResource[0];
    }
}

bool RParticle::TryIncrementSubResources()
{
    unsigned int* resId = NULL;
    pemitterinfo* pInfo = (pemitterinfo*)m_pData;

    if (m_pData)
    {
        if (pInfo->nFlags & PEMITTERINFO_FLAG_MODEL)
        {
            resId = (unsigned int*)pInfo->TableInfo[0].sName;
            if (!_modelman.TryIncrementResource(*resId, &m_pResource[0]))
            {
                return false;
            }
            *resId = (unsigned int)m_pResource[0];
        }
        else if (pInfo->nFlags & PEMITTERINFO_FLAG_MODELS)
        {
            for (int i = 0; i < m_iResource; i++)
            {
                resId = (unsigned int*)pInfo->TableInfo[i].sName;
                if (!_modelman.TryIncrementResource(*resId, &m_pResource[i]))
                {
                    for (int undo = i - 1; undo >= 0; undo--)
                    {
                        m_pResource[undo]->DelRef();
                        m_pResource[undo] = NULL;
                    }
                    return false;
                }
            }

            for (int i = 0; i < m_iResource; i++)
            {
                resId = (unsigned int*)pInfo->TableInfo[i].sName;
                *resId = (unsigned int)m_pResource[i];
            }
        }
        else
        {
            resId = (unsigned int*)pInfo->TableInfo[0].sName;
            if (!_shaderman.TryIncrementResource(*resId, &m_pResource[0]))
            {
                return false;
            }
            *resId = (unsigned int)m_pResource[0];
        }
    }

    return true;
}

void RParticle::Load(EFile* pFile, unsigned int)
{
    DelRefSubResources();
    _particleman.Free(m_pData);
    m_pData = NULL;
    m_pData = _particleman.Alloc(sizeof(pemitterinfo), 16);
    memset(m_pData, 0, sizeof(pemitterinfo));

    EDataHeader resourceHeader;
    if (resourceHeader.Read(*pFile, 'PART', kParticleVersion, kParticleVersion))
    {
        E_ASSERT(resourceHeader.GetName());
        SetResSize(resourceHeader.m_nSize);
        pFile->Read(m_pData, resourceHeader.m_nSize);
    }
    else
    {
        ParticleHeader header;
        pFile->Read(&header, sizeof(header));
        unsigned char* buffer = (unsigned char*)MainHeap()->MallocWrapper(header.size, 0);
        pFile->Read(buffer, header.size);

        unsigned char* ptr = buffer;
        int nameLen = strlen((char*)ptr) + 1;
        ptr += nameLen;
        int size = header.size - nameLen;
        SetResSize(size);
        memcpy(m_pData, ptr, size);
        MainHeap()->Free(buffer);
    }

    pemitterinfo* pInfo = (pemitterinfo*)m_pData;
    if (pInfo->nFlags & PEMITTERINFO_FLAG_MODEL)
    {
        m_iResource = 1;
        unsigned int iResId = AtoI(pInfo->sTexName);
        EResource** pResource = (EResource**)pInfo->sTexName;
        if (iResId)
        {
            m_pResource[0] = _modelman.AddRef(iResId, NULL, 0);
        }
        else
        {
            m_pResource[0] = NULL;
        }

        *pResource = m_pResource[0];
        pResource = (EResource**)pInfo->TableInfo[0].sName;
        *pResource = m_pResource[0];
    }
    else if (pInfo->nFlags & PEMITTERINFO_FLAG_MODELS)
    {
        m_iResource = pInfo->nTableInfo;
        for (int i = 0; i < (int)pInfo->nTableInfo; i++)
        {
            unsigned int iResId = AtoI(pInfo->TableInfo[i].sName);
            EResource** pResource = (EResource**)pInfo->TableInfo[i].sName;
            if (iResId)
            {
                m_pResource[i] = _modelman.AddRef(iResId, NULL, 0);
            }
            else
            {
                m_pResource[i] = NULL;
            }

            *pResource = m_pResource[i];
        }
    }
    else
    {
        m_iResource = 1;
        unsigned int iResId = AtoI(pInfo->sTexName);
        EResource** pResource = (EResource**)pInfo->sTexName;
        if (iResId)
        {
            m_pResource[0] = _shaderman.AddRef(iResId, NULL, 0);
        }
        else
        {
            m_pResource[0] = NULL;
        }

        *pResource = m_pResource[0];
        pResource = (EResource**)pInfo->TableInfo[0].sName;
        *pResource = m_pResource[0];
    }
}

void RParticle::Refresh(EFile* pFile)
{
    if (!pFile)
    {
        return;
    }

    pemitterinfo* pInfo = (pemitterinfo*)m_pData;
    EDataHeader resourceHeader;
    if (resourceHeader.Read(*pFile, 'PART', kParticleVersion, kParticleVersion))
    {
        SetResSize(resourceHeader.m_nSize);
        pFile->Read(m_pData, resourceHeader.m_nSize);
    }
    else
    {
        ParticleHeader header;
        pFile->Read(&header, sizeof(header));
        char* buffer = (char*)MainHeap()->MallocWrapper(header.size, 0);
        pFile->Read(buffer, header.size);

        int nameLen = strlen(buffer) + 1;
        int size = header.size - nameLen;
        SetResSize(size);
        memcpy(m_pData, buffer + nameLen, size);
        MainHeap()->Free(buffer);
    }

    for (int i = 0; i < m_iResource; i++)
    {
        unsigned int* resId = (unsigned int*)pInfo->TableInfo[i].sName;
        *resId = (unsigned int)m_pResource[i];
    }
}
