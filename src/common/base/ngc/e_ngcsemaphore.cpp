#include "common/base/ngc/e_ngcsemaphore.h"
#include "common/base/ngc/e_ngcsemaphore.h"

ESemaphore::ESemaphore() : m_id(0), m_maxCount(0) {}

ESemaphore::~ESemaphore()
{
    if (m_id)
    {
        Destroy();
    }
}

bool ESemaphore::Create(int maxCount, int initialCount)
{
    if (initialCount == -1)
    {
        initialCount = maxCount;
    }
    OSInitSemaphore(&m_osSemaphore, initialCount);
    m_id = (int)&m_osSemaphore;
    m_maxCount = maxCount;
    return true;
}

void ESemaphore::Destroy() { m_id = 0; }

bool ESemaphore::Acquire(unsigned int timeout)
{
    if (timeout == kWaitForever)
    {
        OSWaitSemaphore(&m_osSemaphore);
        return true;
    }

    int count = OSTryWaitSemaphore(&m_osSemaphore);
    return count != m_osSemaphore.count;
}

bool ESemaphore::Release()
{
    unsigned char enabled = OSDisableInterrupts() != 0;
    if (m_osSemaphore.count < m_maxCount)
    {
        OSSignalSemaphore(&m_osSemaphore);
    }
    OSRestoreInterrupts(enabled);
    return true;
}
