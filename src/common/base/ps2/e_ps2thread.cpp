#include "common/base/core/e_thread.h"
#include "common/base/e_standard_heap.h"
#include <eekernel.h>
#include <string.h>

static const int kInvalidThreadId = -1;
static const int kAttachedStackFillSize = 3072;

extern unsigned char _gp[];

static int s_mainThreadId = kInvalidThreadId;

static void ThreadMain(void* pThis);

EThread::EThread()
    : m_pLastThread(NULL)
    , m_pNextThread(NULL)
    , m_threadId(kInvalidThreadId)
    , m_pStack(NULL)
    , m_stackSize(0)
    , m_stackAutoAllocated(false)
    , m_stackFilledWithDebugVal(false)
    , m_szName("")
{
}

EThread::EThread(int id)
    : m_pLastThread(NULL), m_pNextThread(NULL), m_threadId(id), m_stackAutoAllocated(false), m_szName("")
{ Attach(id); }

EThread::~EThread()
{
    if (m_threadId >= 0)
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

    // POTENTIAL RETAIL BUG: stays in the list when CreateThread fails
    _threadList.AddTail(this);

    ThreadParam param;
    param.entry = ThreadMain;
    param.stack = m_pStack;
    param.stackSize = m_stackSize;
    param.initPriority = priority;
    param.gpReg = _gp;
    param.option = (unsigned int)this;

    int id = CreateThread(&param);
    if (id >= 0)
    {
        m_threadId = id;
        return true;
    }

    DeallocateStack();
    return false;
}

static void ThreadMain(void* pThis) { ((EThread*)pThis)->Main(); }

void EThread::Attach(int id)
{
    DeallocateStack();
    m_threadId = id;
    m_pStack = GetStack();
    m_stackSize = GetStackSize();
    m_stackAutoAllocated = false;

    if (m_pStack)
    {
        memset(m_pStack, kStackFillPattern, kAttachedStackFillSize);
        m_stackFilledWithDebugVal = true;
    }

    _threadList.AddTail(this);
}

void EThread::Destroy()
{
    _threadList.Remove(this);
    if (IsCallingThread())
    {
        m_threadId = kInvalidThreadId;
        ExitDeleteThread();
    }
    else
    {
        TerminateThread(m_threadId);
        DeleteThread(m_threadId);
        m_threadId = kInvalidThreadId;
        DeallocateStack();
    }
}

void EThread::Start()
{
    ThreadParam param;
    ReferThreadStatus(m_threadId, &param);
    switch (param.status)
    {
        case THS_RUN:
        case THS_READY:
            break;
        case THS_DORMANT:
            StartThread(m_threadId, this);
            break;
        case THS_SUSPEND:
            ResumeThread(m_threadId);
            break;
        case THS_WAIT:
            WakeupThread(m_threadId);
            break;
        case THS_WAITSUSPEND:
            WakeupThread(m_threadId);
            ResumeThread(m_threadId);
            break;
    }
}

void EThread::Suspend()
{
    if (IsCallingThread())
    {
        SleepThread();
    }
    else
    {
        SuspendThread(m_threadId);
    }
}

void EThread::SetPriority(int priority) { ChangeThreadPriority(m_threadId, priority); }

int EThread::GetPriority()
{
    ThreadParam param;
    ReferThreadStatus(m_threadId, &param);
    return param.currentPriority;
}

bool EThread::IsCallingThread() { return m_threadId == GetCurrentThreadId(); }

void EThread::SetMainThread() { s_mainThreadId = m_threadId; }

bool EThread::IsMainThread() { return m_threadId == s_mainThreadId; }

void* EThread::GetStack()
{
    ThreadParam param;
    ReferThreadStatus(m_threadId, &param);
    return param.stack;
}

int EThread::GetStackSize()
{
    if (!m_stackSize)
    {
        ThreadParam param;
        ReferThreadStatus(m_threadId, &param);
        m_stackSize = param.stackSize;
    }

    return m_stackSize;
}

int EThread::GetCurrentThreadId() { return GetThreadId(); }
