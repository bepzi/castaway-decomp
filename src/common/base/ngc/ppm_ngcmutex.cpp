#include "common/base/ppmalloc/eageneralallocator.h"
#include <revolution/OS/OSMutex.h>

void* PPMMutexCreate(void* pMutexData)
{
    if (pMutexData)
    {
        OSInitMutex((OSMutex*)pMutexData);
    }
    return pMutexData;
}

void PPMMutexDestroy(void*) {}

int PPMMutexLock(void* pMutex)
{
    OSLockMutex((OSMutex*)pMutex);
    return ((OSMutex*)pMutex)->count;
}

int PPMMutexUnlock(void* pMutex)
{
    int nReturnValue = ((OSMutex*)pMutex)->count - 1;
    OSUnlockMutex((OSMutex*)pMutex);
    return nReturnValue;
}

int PPMMutexGetLockCount(const void* pMutex) { return ((const OSMutex*)pMutex)->count; }
