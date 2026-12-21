#ifndef COMMON_BASE_CORE_E_THREAD_H
#define COMMON_BASE_CORE_E_THREAD_H

#include <revolution/OS/OSThread.h>
#include "common/base/core/e_linkedlist.h"
#include <revolution/OS.h>

class EThread
{
public:
    virtual ~EThread();
    virtual void Main() {}
    void AttachToCallingThread();
    bool SetupStack(int stackSize, void* pStack);
    void ValidateStack();
    static void ValidateAllStacks();
    static void PrintAllThreads();
    EThread();
    void DeallocateStack();
    bool Create(int priority, int stackSize, void* pStack);
    static void* ThreadEntryPoint(void* pThis);
    void Attach(int id);
    void Destroy();
    void Start();
    void SetPriority(int priority);
    bool IsCallingThread();
    void* GetStack();
    int GetStackSize();
    static int GetCurrentThreadId();
    void SetName(const char* szName) { m_szName = szName; }

    EThread* m_pLastThread;
    EThread* m_pNextThread;

protected:
    OSThread m_osThread;
    int m_threadId;
    void* m_pStack;
    int m_stackSize;
    bool m_stackAutoAllocated;
    bool m_stackFilledWithDebugVal;
    const char* m_szName;
};
extern TLinkedList<EThread, 4, 8> _threadList;

#endif
