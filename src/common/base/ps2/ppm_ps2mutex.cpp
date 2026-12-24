#include "common/base/ppmalloc/eageneralallocator.h"
#include "common/base/ps2/e_ps2interrupt.h"
#include <EASTL/allocator.h>
#include <eekernel.h>

static const int kMaxSemaphoreCount = 10000;
static const unsigned int kSemaphoreOption = 0x69696969;

struct PPMMutexPS2
{
    int mSemaId;
    int mOwnerThreadId;
    volatile int mnLockCount;
    volatile int mnWaitCount;
};

void* PPMMutexCreate(void* pMutexData)
{
    PPMMutexPS2* const pMutex = (PPMMutexPS2*)pMutexData;
    pMutex->mnLockCount = 0;
    pMutex->mOwnerThreadId = 0;
    pMutex->mnWaitCount = 0;

    SemaParam param;
    param.maxCount = kMaxSemaphoreCount;
    param.initCount = 0;
    param.option = kSemaphoreOption;
    pMutex->mSemaId = CreateSema(&param);
    return pMutexData;
}

void PPMMutexDestroy(void* pMutex)
{
    if (((PPMMutexPS2*)pMutex)->mSemaId >= 0)
    {
        DeleteSema(((PPMMutexPS2*)pMutex)->mSemaId);
    }
}

int PPMMutexLock(void* pMutex)
{
    PPMMutexPS2* const pMutexPS2 = (PPMMutexPS2*)pMutex;
    const int threadId = GetThreadId();
    if (pMutexPS2->mnLockCount && pMutexPS2->mOwnerThreadId == threadId)
    {
        pMutexPS2->mnLockCount++;
        return pMutexPS2->mnLockCount;
    }

    DisableInterrupts();
    while (pMutexPS2->mnLockCount)
    {
        pMutexPS2->mnWaitCount++;
        EnableInterrupts();
        WaitSema(pMutexPS2->mSemaId);
        DisableInterrupts();
    }
    pMutexPS2->mOwnerThreadId = threadId;
    pMutexPS2->mnLockCount++;
    EnableInterrupts();
    return pMutexPS2->mnLockCount;
}

int PPMMutexUnlock(void* pMutex)
{
    PPMMutexPS2* const pMutexPS2 = (PPMMutexPS2*)pMutex;
    DisableInterrupts();
    pMutexPS2->mnLockCount--;
    const int nReturnValue = pMutexPS2->mnLockCount;
    if (nReturnValue == 0 && pMutexPS2->mnWaitCount)
    {
        pMutexPS2->mnWaitCount--;
        EnableInterrupts();
        SignalSema(pMutexPS2->mSemaId);
    }
    else
    {
        EnableInterrupts();
    }

    return nReturnValue;
}

int PPMMutexGetLockCount(const void* pMutex) { return ((PPMMutexPS2*)pMutex)->mnLockCount; }
