#include "common/base/core/e_thread.h"
#include "common/base/core/e_thread.h"
#include "common/base/e_standard_heap.h"
#include <string.h>

EThread::EThread()
    : m_pLastThread(NULL)
    , m_pNextThread(NULL)
    , m_threadId(0)
    , m_pStack(NULL)
    , m_stackSize(0)
    , m_stackAutoAllocated(false)
    , m_stackFilledWithDebugVal(false)
    , m_szName("")
{
}

EThread::~EThread()
{
    if (m_threadId)
    {
        Destroy();
    }
    DeallocateStack();
}

void EThread::DeallocateStack()
{
    if (m_stackAutoAllocated)
    {
        MainHeap()->Free(m_pStack);
        m_stackAutoAllocated = false;
    }
    m_pStack = NULL;
    m_stackSize = 0;
    m_stackFilledWithDebugVal = false;
}

bool EThread::Create(int priority, int stackSize, void* pStack)
{
    if (!SetupStack(stackSize, pStack))
    {
        return false;
    }

    unsigned char success = OSCreateThread(&m_osThread, ThreadEntryPoint, this, (unsigned char*)m_pStack + m_stackSize,
                                           m_stackSize, priority, OS_THREAD_DETACHED) != 0;
    if (success)
    {
        _threadList.AddTail(this);
        m_threadId = (int)&m_osThread;
        return true;
    }

    DeallocateStack();
    return false;
}

void* EThread::ThreadEntryPoint(void* pThis)
{
    ((EThread*)pThis)->Main();
    return NULL;
}

void EThread::Attach(int id)
{
    DeallocateStack();
    m_threadId = id;
    // POTENTIAL RETAIL BUG: always NULL here
    m_pStack = GetStack();
    m_stackSize = GetStackSize();
    m_stackAutoAllocated = false;
    m_stackFilledWithDebugVal = false;

    if (m_pStack)
    {
        memset(m_pStack, kStackFillPattern, 3072);
        m_stackFilledWithDebugVal = true;
    }

    _threadList.AddTail(this);
}

void EThread::Destroy()
{
    _threadList.Remove(this);
    if (IsCallingThread())
    {
        m_threadId = 0;
        OSExitThread(NULL);
    }
    else
    {
        OSCancelThread((OSThread*)m_threadId);
        DeallocateStack();
        m_threadId = 0;
    }
}

void EThread::Start() { OSResumeThread((OSThread*)m_threadId); }

void EThread::SetPriority(int priority) { OSSetThreadPriority((OSThread*)m_threadId, priority); }

bool EThread::IsCallingThread() { return GetCurrentThreadId() == m_threadId; }

void* EThread::GetStack() { return m_pStack; }

int EThread::GetStackSize() { return m_stackSize; }

inline int EThread::GetCurrentThreadId() { return (int)OSGetCurrentThread(); }
