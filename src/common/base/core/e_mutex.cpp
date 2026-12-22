#include "common/base/core/e_mutex.h"
#include "common/base/core/e_thread.h"

EMutex::EMutex() { m_sema.Create(1, -1); }

EMutex::~EMutex() {}

bool EMutex::Acquire(const char*, int, unsigned int timeout) { return Acquire(timeout); }

bool EMutex::Acquire(unsigned int timeout) { return m_sema.Acquire(timeout); }

bool EMutex::Release() { return m_sema.Release(); }

bool EMutex::Release(const char*, int) { return Release(); }

EThreadMutex::EThreadMutex()
{
    m_threadID = 0;
    m_count = 0;
}

bool EThreadMutex::Acquire(unsigned int)
{
    for (;;)
    {
        m_sema.Acquire(kWaitForever);
        if (m_count == 0 || m_threadID == EThread::GetCurrentThreadId())
        {
            if (m_count == 0)
            {
                m_waitMutex.Acquire(kWaitForever);
                m_threadID = EThread::GetCurrentThreadId();
            }
            m_count++;
            break;
        }

        m_sema.Release();
        m_waitMutex.Acquire(kWaitForever);
        m_waitMutex.Release();
    }

    m_sema.Release();
    return true;
}

bool EThreadMutex::Release()
{
    m_sema.Acquire(kWaitForever);
    if (m_count == 1)
    {
        m_waitMutex.Release();
        m_threadID = 0;
    }
    m_count--;
    m_sema.Release();
    return true;
}
