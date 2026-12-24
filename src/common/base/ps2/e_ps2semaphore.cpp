#include "common/base/ps2/e_ps2semaphore.h"
#include "common/base/ps2/e_ps2interrupt.h"
#include <eekernel.h>

static ESemaphore* s_pTracedSemaphore;

ESemaphore::ESemaphore() { m_id = -1; }

ESemaphore::ESemaphore(int maxCount, int initialCount)
{
    m_id = -1;
    Create(maxCount, initialCount);
}

ESemaphore::~ESemaphore()
{
    if (m_id >= 0)
    {
        Destroy();
    }
}

void ESemaphore::Trace() { s_pTracedSemaphore = this; }

bool ESemaphore::Create(int maxCount, int initialCount)
{
    if (initialCount == -1)
    {
        initialCount = maxCount;
    }

    m_count = initialCount;
    m_numWaiting = 0;
    m_maxCount = maxCount;

    SemaParam param;
    param.initCount = 1;
    param.maxCount = 2;
    param.option = (unsigned int)this;

    int id = CreateSema(&param);
    if (id < 0)
    {
        return false;
    }

    m_id = id;
    return true;
}

void ESemaphore::Destroy()
{
    DeleteSema(m_id);
    m_id = -1;
}

bool ESemaphore::Acquire(unsigned int timeout)
{
    DisableInterrupts();
    if (timeout == kWaitForever)
    {
        while (m_count == 0)
        {
            m_numWaiting++;
            EnableInterrupts();
            WaitSema(m_id);
            DisableInterrupts();
        }
    }

    bool acquired = false;
    if (m_count)
    {
        m_count--;
        acquired = true;
    }

    EnableInterrupts();
    return acquired;
}

bool ESemaphore::Release()
{
    DisableInterrupts();
    if (m_count < m_maxCount)
    {
        m_count++;
    }

    if (m_numWaiting)
    {
        m_numWaiting--;
        EnableInterrupts();
        SignalSema(m_id);
    }
    else
    {
        EnableInterrupts();
    }

    return true;
}

void ESemaphore::InterruptRelease()
{
    if (m_count < m_maxCount)
    {
        m_count++;
    }

    if (m_numWaiting)
    {
        m_numWaiting--;
        iSignalSema(m_id);
    }
}

int ESemaphore::GetCount() { return m_count; }

int ESemaphore::GetMaxCount() { return m_maxCount; }

int ESemaphore::InterruptGetCount() { return m_count; }

int ESemaphore::InterruptGetMaxCount() { return m_maxCount; }
