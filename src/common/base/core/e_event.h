#ifndef COMMON_BASE_CORE_E_EVENT_H
#define COMMON_BASE_CORE_E_EVENT_H

#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/e_ngcsemaphore.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2semaphore.h"
#endif

class EEvent
{
public:
    EEvent() { m_sema.Create(2, 0); }
    EEvent(int maxCount) { m_sema.Create(maxCount, 0); }
    ~EEvent() { m_sema.Destroy(); }
    void Signal() { m_sema.Release(); }
    void Wait() { m_sema.Acquire(ESyncObject::kWaitForever); }

protected:
    ESemaphore m_sema;
};

#endif
