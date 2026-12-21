#include "common/engine/utility/e_frag.h"
#include "common/base/core/e_globalmanagerclient.h"
#include "common/base/core/e_allocgroup.h"

EFrameAllocGroup _frag;

EFrameAllocGroup::~EFrameAllocGroup()
{
    if (!EGlobalManager::m_shutdownComplete)
    {
        EGlobalManager::Shutdown();
    }
}

void EFrameAllocGroup::ManagedShutdown()
{
    m_ag[0].DeallocateAll();
    m_ag[1].DeallocateAll();
}

void EFrameAllocGroup::Update()
{
    m_evenodd = (m_evenodd == 0);
    m_ag[m_evenodd].DeallocateAll();
}
