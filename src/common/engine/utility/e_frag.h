#ifndef COMMON_ENGINE_UTILITY_E_FRAG_H
#define COMMON_ENGINE_UTILITY_E_FRAG_H

#include "common/base/core/e_globalmanagerclient.h"
#include "common/base/core/e_allocgroup.h"

class EFrameAllocGroup : public EGlobalManagerClient
{
public:
    EFrameAllocGroup() : EGlobalManagerClient(2) { m_evenodd = 0; }
    virtual ~EFrameAllocGroup();
    virtual void ManagedShutdown();
    void Update();
    void* Alloc(size_t size, int align) { return m_ag[m_evenodd].Alloc(size, align); }

protected:
    EAllocGroup m_ag[2];
    int m_evenodd;
};

extern EFrameAllocGroup _frag;

#endif
