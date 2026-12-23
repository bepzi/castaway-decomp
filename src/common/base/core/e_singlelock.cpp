#include "common/base/core/e_singlelock.h"

bool ESingleLock::Acquire(unsigned int timeout)
{
    m_bAcquired = m_pObject->Acquire(timeout);
    return m_bAcquired;
}

bool ESingleLock::Release()
{
    if (m_bAcquired)
    {
        m_bAcquired = !m_pObject->Release();
    }

    return !m_bAcquired;
}
