#include "common/engine/resource/e_resource.h"
#include "common/engine/resource/e_resprefetch.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_string.h"

E_IMPLEMENT_TYPE(EResource, 0);
EResPrefetch _resPrefetch;

inline EResource::EResource()
{
    m_pManager = NULL;
    m_resId = 0;
    m_nRefs = 1;
    m_loadingCount = 0;
    m_size = 0;
    m_loadable = 1;
    m_flags = 0;
}

EResource::~EResource()
{
    if (m_pManager)
    {
        m_pManager->ResourceDestructing(this);
    }
}

void EResource::Write(EStream& s)
{
    EString temp(GetResName());
    s << temp;
}

void EResource::Read(EStream& s)
{
    EString temp;
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
            s >> temp;
            break;
    }
}

void EResource::Load(EFile& s)
{
    EString temp;
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
            s >> temp;
            break;
    }
}

inline void EResource::DelRef()
{
    if (m_pManager)
    {
        m_pManager->DelRef(this, EResourceManager::ENABLE_CACHING);
    }
    else
    {
        m_nRefs--;
        if (GetNumRefs() == 0)
        {
            SafeDelete();
        }
    }
}

void EResource::Detach() { m_pManager->Detach(this); }

void EResource::AddRef()
{
    if (m_pManager)
    {
        m_pManager->AddRef(this);
    }
    else
    {
        m_nRefs++;
    }
}
