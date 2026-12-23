#include "common/base/core/e_msgqueue.h"
#include "common/base/e_standard_heap.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include <revolution/OS.h>
#elif defined(EA_PLATFORM_PS2)
#include <eekernel.h>
#endif

EMsgQueue::EMsgQueue() : m_size(0), m_autoAllocated(false), m_totalSent(0), m_maxSent(0) {}

EMsgQueue::~EMsgQueue()
{
    if (m_size)
        Destroy();
}

bool EMsgQueue::Create(int size)
{
    m_pMsgs = (unsigned int*)MainHeap()->MallocWrapper((size + 1) * sizeof(*m_pMsgs), 0);
    m_autoAllocated = true;

    bool inRet = m_inSema.Create(size, size);
    bool outRet = m_outSema.Create(size, 0);
    if (m_pMsgs && inRet && outRet)
    {
        m_cOut = 0;
        m_cIn = 0;
        m_size = size + 1;
        return true;
    }

    if (m_autoAllocated)
    {
        MainHeap()->Free(m_pMsgs);
        m_pMsgs = NULL;
        m_autoAllocated = false;
    }

    if (inRet)
        m_inSema.Destroy();
    if (outRet)
        m_outSema.Destroy();
    return false;
}

void EMsgQueue::Destroy()
{
    m_size = 0;
    m_inSema.Destroy();
    m_outSema.Destroy();
    if (m_autoAllocated)
    {
        MainHeap()->Free(m_pMsgs);
        m_pMsgs = NULL;
        m_autoAllocated = false;
    }
}

bool EMsgQueue::Send(unsigned int msg, bool bWait)
{
    bool success = m_inSema.Acquire(bWait ? ESyncObject::kWaitForever : 0);
    if (!success)
        return false;

#if defined(EA_PLATFORM_REVOLUTION)
    OSDisableInterrupts();
#elif defined(EA_PLATFORM_PS2)
    DIntr();
#endif
    m_pMsgs[m_cIn] = msg;
    m_cIn = (m_cIn + 1) % m_size;
    m_totalSent++;
#if defined(EA_PLATFORM_REVOLUTION)
    OSEnableInterrupts();
#elif defined(EA_PLATFORM_PS2)
    EIntr();
#endif
    m_outSema.Release();

    if (GetCount() > m_maxSent)
        m_maxSent = GetCount();
    return true;
}

bool EMsgQueue::Receive(unsigned int* pMsgOut, bool bWait)
{
    bool success = m_outSema.Acquire(bWait ? ESyncObject::kWaitForever : 0);
    if (!success)
        return false;

#if defined(EA_PLATFORM_REVOLUTION)
    OSDisableInterrupts();
#elif defined(EA_PLATFORM_PS2)
    DIntr();
#endif
    if (pMsgOut)
        *pMsgOut = m_pMsgs[m_cOut];
    m_cOut = (m_cOut + 1) % m_size;
#if defined(EA_PLATFORM_REVOLUTION)
    OSEnableInterrupts();
#elif defined(EA_PLATFORM_PS2)
    EIntr();
#endif
    m_inSema.Release();
    return true;
}

int EMsgQueue::GetCount()
{
    int in = m_cIn;
    int out = m_cOut;
    if (in < out)
        in += m_size;
    return in - out;
}
