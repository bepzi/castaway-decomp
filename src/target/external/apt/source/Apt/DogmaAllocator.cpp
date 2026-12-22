#include <stddef.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"
#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include <string.h>

void* DOGMA_PoolManager::operator new(size_t nSize) { return gAptFuncs.pfnMemAlloc(nSize); }

void DOGMA_PoolManager::operator delete(void* p, size_t nSize) { gAptFuncs.pfnMemFreeSize(p, nSize); }

DOGMA_PoolManager::DOGMA_PoolManager(size_t mainPoolSizeBytes,
                                     size_t overflowPoolSizeBytes,
                                     size_t,
                                     size_t maxSizeAllocation,
                                     unsigned char nOffsetToStoreNextInFreeItem,
                                     bool bStoreFreeBlockSize,
                                     unsigned char nOffsetToStoreSizeInFreeItem,
                                     bool bDoublyLinkFreeList,
                                     unsigned char nOffsetToStorePrevInFreeItem,
                                     bool bTrackOusideAllocations)
{
    mpaFirstFreeBySize = NULL;
    mpFirstPool = NULL;
    mnOverflowPoolSize = overflowPoolSizeBytes;
    mnMaxSizeAllocation = maxSizeAllocation;
    mbStoreFreeBlockSize = bStoreFreeBlockSize;
    mbDoublyLinkFreeList = bDoublyLinkFreeList;
    mbTrackOutsideAllocations = bTrackOusideAllocations;
    mpFirstOutSideAllocation = NULL;
    mnItemsAllocated = 0;
    mnItemsFreed = 0;

    mpaFirstFreeBySize = (unsigned int**)gAptFuncs.pfnMemAlloc(maxSizeAllocation + 4);
    if (mainPoolSizeBytes < 16)
    {
        mainPoolSizeBytes = 16;
    }
    mpFirstPool = (_DOGMA_MemPool*)gAptFuncs.pfnMemAlloc(mainPoolSizeBytes);
    memset(mpaFirstFreeBySize, 0, mnMaxSizeAllocation + 4);

    mnOffsetToStoreNext = nOffsetToStoreNextInFreeItem / 4;
    mnOffsetToStoreSize = nOffsetToStoreSizeInFreeItem / 4;
    mnOffsetToStorePrev = nOffsetToStorePrevInFreeItem / 4;

    if (mpFirstPool)
    {
        mpFirstPool->SetupPool(NULL, mainPoolSizeBytes);
    }
    mnMinimumAllocationSize = maxSizeAllocation;
}

DOGMA_PoolManager::~DOGMA_PoolManager()
{
    gAptFuncs.pfnMemFreeSize(mpaFirstFreeBySize, mnMaxSizeAllocation + 4);

    _DOGMA_MemPool* pPool = mpFirstPool;
    do
    {
        _DOGMA_MemPool* pNextPool = pPool->GetNextPool();
        gAptFuncs.pfnMemFree(pPool);
        pPool = pNextPool;
    } while (pPool);

    _OutsideAllocationT* pCurrent = mpFirstOutSideAllocation;
    while (pCurrent)
    {
        _OutsideAllocationT* pNextPool = pCurrent->pNext;
        gAptFuncs.pfnMemFree(pCurrent);
        pCurrent = pNextPool;
    }
}

void* DOGMA_PoolManager::GetFirstOutsideAllocation()
{ return mpFirstOutSideAllocation == NULL ? NULL : mpFirstOutSideAllocation->GetReturnedPointer(); }

void* DOGMA_PoolManager::GetNextOutsideAllocation(const void* pPrevious)
{
    _OutsideAllocationT* poa = _OutsideAllocationT::GetStructPointerFromReturnedPointer(pPrevious)->pNext;
    return poa == NULL ? NULL : poa->GetReturnedPointer();
}

void* DOGMA_PoolManager::Allocate(size_t nAllocatedSize)
{
    size_t nSize = ToNextValidSize(nAllocatedSize);
    mnItemsAllocated++;

    if (nSize > mnMaxSizeAllocation)
    {
        _OutsideAllocationT* poa =
            (_OutsideAllocationT*)gAptFuncs.pfnMemAlloc(nAllocatedSize + _OutsideAllocationT::GetStructOverHead());
        poa->pPrev = NULL;
        poa->pNext = mpFirstOutSideAllocation;
        if (mpFirstOutSideAllocation)
        {
            mpFirstOutSideAllocation->pPrev = poa;
        }
        mpFirstOutSideAllocation = poa;
        return poa->GetReturnedPointer();
    }

    if (HasFreeBlockBySize(nSize))
    {
        return ConsumeFreeBlockBySize(nSize);
    }

    _DOGMA_MemPool* pPool = mpFirstPool;
    for (;;)
    {
        if (pPool->CanFitBytes(nSize))
        {
            return pPool->ConsumeBytes(nSize);
        }

        pPool = pPool->GetNextPool();
        if (!pPool)
        {
            _DOGMA_MemPool* pNewPool = (_DOGMA_MemPool*)gAptFuncs.pfnMemAlloc(mnOverflowPoolSize);
            pNewPool->SetupPool(mpFirstPool, mnOverflowPoolSize);
            mpFirstPool = pNewPool;
            return pNewPool->ConsumeBytes(nSize);
        }
    }
}

bool DOGMA_PoolManager::Deallocate(void* pNowFree, size_t nAllocatedSize)
{
    size_t nSize = ToNextValidSize(nAllocatedSize);
    mnItemsAllocated--;

    if (nSize > mnMaxSizeAllocation)
    {
        nAllocatedSize += _OutsideAllocationT::GetStructOverHead();
        _OutsideAllocationT* poa = _OutsideAllocationT::GetStructPointerFromReturnedPointer(pNowFree);

        if (poa->pNext)
        {
            poa->pNext->pPrev = poa->pPrev;
        }
        if (poa->pPrev)
        {
            poa->pPrev->pNext = poa->pNext;
        }
        if (mpFirstOutSideAllocation == poa)
        {
            mpFirstOutSideAllocation = poa->pNext;
        }

        gAptFuncs.pfnMemFreeSize(poa, nAllocatedSize);
        return false;
    }

    AddFreeBlockBySize(pNowFree, nSize);
    return true;
}

void* DOGMA_PoolManager::ConsumeFreeBlockBySize(size_t nSize)
{
    unsigned int* pReturn = mpaFirstFreeBySize[nSize / 4];
    unsigned int* pNextBuffer = ((unsigned int**)pReturn)[mnOffsetToStoreNext];
    mnItemsFreed--;
    mpaFirstFreeBySize[nSize / 4] = pNextBuffer;
    if (mbDoublyLinkFreeList && pNextBuffer)
    {
        ((unsigned int**)pNextBuffer)[mnOffsetToStorePrev] = NULL;
    }
    return pReturn;
}

void DOGMA_PoolManager::AddFreeBlockBySize(void* pBlock, size_t nSize)
{
    unsigned int* pOldHead = mpaFirstFreeBySize[nSize / 4];
    mnItemsFreed++;
    mpaFirstFreeBySize[nSize / 4] = (unsigned int*)pBlock;
    ((unsigned int**)pBlock)[mnOffsetToStoreNext] = pOldHead;

    if (mbStoreFreeBlockSize)
    {
        ((unsigned int*)pBlock)[mnOffsetToStoreSize] = nSize;
    }
    if (mbDoublyLinkFreeList)
    {
        if (pOldHead)
        {
            ((unsigned int**)pOldHead)[mnOffsetToStorePrev] = (unsigned int*)pBlock;
        }
        ((unsigned int**)pBlock)[mnOffsetToStorePrev] = NULL;
    }
}

size_t DOGMA_PoolManager::ToNextValidSize(size_t nSize)
{
    if (nSize & 3)
    {
        nSize = (nSize & ~3) + 4;
    }
    if (nSize < mnMinimumAllocationSize)
    {
        nSize = mnMinimumAllocationSize;
    }
    return nSize;
}
