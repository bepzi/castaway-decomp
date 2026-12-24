#ifndef COMMON_BASE_CORE_E_THREAD_H
#define COMMON_BASE_CORE_E_THREAD_H

#include <stddef.h>
#include "common/base/core/e_linkedlist.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include <revolution/OS/OSThread.h>
#endif

class EThread
{
public:
    static const unsigned int kStackFillPattern = 0xDBDBDBDB;

public:
    virtual ~EThread();
    virtual void Main() {}
    void AttachToCallingThread();
    bool SetupStack(int stackSize, void* pStack);
    void ValidateStack();
    static void ValidateAllStacks();
    static void PrintAllThreads();
    EThread();
    EThread(int id);
    void DeallocateStack();
    bool Create(int priority, int stackSize, void* pStack);
    static void* ThreadEntryPoint(void* pThis);
    void Attach(int id);
    void Destroy();
    void Start();
    void Suspend();
    void SetPriority(int priority);
    int GetPriority();
    bool IsCallingThread();
    void SetMainThread();
    bool IsMainThread();
    void* GetStack();
    int GetStackSize();
    static int GetCurrentThreadId();
    void SetName(const char* szName) { m_szName = szName; }

    EThread* m_pLastThread;
    EThread* m_pNextThread;

protected:
#if defined(EA_PLATFORM_REVOLUTION)
    OSThread m_osThread;
#endif
    int m_threadId;
    void* m_pStack;
    int m_stackSize;
    bool m_stackAutoAllocated;
    bool m_stackFilledWithDebugVal;
    const char* m_szName;
};
extern TLinkedList<EThread, offsetof(EThread, m_pLastThread), offsetof(EThread, m_pNextThread)> _threadList;

#endif
