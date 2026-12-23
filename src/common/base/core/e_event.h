#ifndef COMMON_BASE_CORE_E_EVENT_H
#define COMMON_BASE_CORE_E_EVENT_H

#include "common/base/core/e_semaphore.h"

class EEvent
{
public:
    EEvent() { m_sema.Create(2, 0); }
    EEvent(int maxCount) { m_sema.Create(maxCount, 0); }
    ~EEvent() { m_sema.Destroy(); }
    void Signal()
    {
#if defined(EA_PLATFORM_PS2)
        if (m_sema.GetCount() >= m_sema.GetMaxCount())
        {
            return;
        }
#endif
        m_sema.Release();
    }
#if defined(EA_PLATFORM_PS2)
    void InterruptSignal()
    {
        if (m_sema.InterruptGetCount() >= m_sema.InterruptGetMaxCount())
        {
            return;
        }
        m_sema.InterruptRelease();
    }
#endif
    void Wait() { m_sema.Acquire(ESyncObject::kWaitForever); }
    void Reset()
    {
        while (m_sema.Acquire(0)) {}
    }

protected:
    ESemaphore m_sema;
};

#endif
