#include "common/base/core/e_thread.h"

TLinkedList<EThread, offsetof(EThread, m_pLastThread), offsetof(EThread, m_pNextThread)> _threadList;

void EThread::AttachToCallingThread() { Attach(GetCurrentThreadId()); }

bool EThread::SetupStack(int stackSize, void* pStack)
{
    DeallocateStack();
    if (pStack)
    {
        m_pStack = pStack;
        m_stackAutoAllocated = false;
    }
    else
    {
        m_pStack = MainHeap()->MallocAlignedWrapper(stackSize, 64, 0, 0);
        m_stackFilledWithDebugVal = false;
        if (!m_pStack)
        {
            return false;
        }

        m_stackAutoAllocated = true;
    }

    m_stackSize = stackSize;
    memset(m_pStack, kStackFillPattern, stackSize);
    m_stackFilledWithDebugVal = true;
    return true;
}

void EThread::ValidateStack() {}

void EThread::ValidateAllStacks() {}

void EThread::PrintAllThreads()
{
    for (EThread* pThread = _threadList.Head(); pThread; pThread = pThread->m_pNextThread) {}
}
