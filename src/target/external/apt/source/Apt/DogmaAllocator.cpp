#include "target/external/apt/source/Apt/_Apt.h"
#include <stddef.h>
#include <string.h>
#include "target/external/apt/source/Apt/_Apt.inl"

void* DOGMA_PoolManager::operator new(size_t nSize) { return gAptFuncs.pfnMemAlloc(nSize); }

void DOGMA_PoolManager::operator delete(void* p, size_t nSize) { gAptFuncs.pfnMemFreeSize(p, nSize); }

void* DOGMA_PoolManager::operator new[](size_t nSize) { return gAptFuncs.pfnMemAlloc(nSize); }

void DOGMA_PoolManager::operator delete[](void* p, size_t nSize) { gAptFuncs.pfnMemFreeSize(p, nSize); }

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
    : mpaFirstFreeBySize(NULL)
    , mpFirstPool(NULL)
    , mnOverflowPoolSize(overflowPoolSizeBytes)
    , mnMaxSizeAllocation(maxSizeAllocation)
    , mbStoreFreeBlockSize(bStoreFreeBlockSize)
    , mbDoublyLinkFreeList(bDoublyLinkFreeList)
    , mbTrackOutsideAllocations(bTrackOusideAllocations)
    , mpFirstOutSideAllocation(NULL)
    , mnItemsAllocated(0)
    , mnItemsFreed(0)
{
    mpaFirstFreeBySize = (unsigned int**)gAptFuncs.pfnMemAlloc(maxSizeAllocation + sizeof(*mpaFirstFreeBySize));
    if (mainPoolSizeBytes < sizeof(_DOGMA_MemPool))
    {
        mainPoolSizeBytes = sizeof(_DOGMA_MemPool);
    }

    mpFirstPool = (_DOGMA_MemPool*)gAptFuncs.pfnMemAlloc(mainPoolSizeBytes);
    memset(mpaFirstFreeBySize, 0, mnMaxSizeAllocation + sizeof(*mpaFirstFreeBySize));

    mnOffsetToStoreNext = nOffsetToStoreNextInFreeItem / sizeof(unsigned int);
    mnOffsetToStoreSize = nOffsetToStoreSizeInFreeItem / sizeof(unsigned int);
    mnOffsetToStorePrev = nOffsetToStorePrevInFreeItem / sizeof(unsigned int);

    if (mpFirstPool)
    {
        mpFirstPool->SetupPool(NULL, mainPoolSizeBytes);
    }

    mnMinimumAllocationSize = maxSizeAllocation;
}

DOGMA_PoolManager::~DOGMA_PoolManager()
{
    gAptFuncs.pfnMemFreeSize(mpaFirstFreeBySize, mnMaxSizeAllocation + sizeof(*mpaFirstFreeBySize));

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
        _OutsideAllocationT* pNext = pCurrent->pNext;
        gAptFuncs.pfnMemFree(pCurrent);
        pCurrent = pNext;
    }
}

void* DOGMA_PoolManager::GetFirstOutsideAllocation()
{
    if (mpFirstOutSideAllocation == NULL)
    {
        return NULL;
    }
    return mpFirstOutSideAllocation->GetReturnedPointer();
}

void* DOGMA_PoolManager::GetNextOutsideAllocation(const void* pPrevious)
{
    _OutsideAllocationT* poa = _OutsideAllocationT::GetStructPointerFromReturnedPointer(pPrevious)->pNext;
    if (poa == NULL)
    {
        return NULL;
    }
    return poa->GetReturnedPointer();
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
    do
    {
        if (pPool->CanFitBytes(nSize))
        {
            return pPool->ConsumeBytes(nSize);
        }

        pPool = pPool->GetNextPool();
    } while (pPool);

    _DOGMA_MemPool* pNewPool = (_DOGMA_MemPool*)gAptFuncs.pfnMemAlloc(mnOverflowPoolSize);
    pNewPool->SetupPool(mpFirstPool, mnOverflowPoolSize);
    mpFirstPool = pNewPool;
    return pNewPool->ConsumeBytes(nSize);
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
    unsigned int* pReturn = mpaFirstFreeBySize[nSize / kSizeStep];
    unsigned int* pNextBuffer = ((unsigned int**)pReturn)[mnOffsetToStoreNext];
    mnItemsFreed--;
    mpaFirstFreeBySize[nSize / kSizeStep] = pNextBuffer;

    if (mbDoublyLinkFreeList && pNextBuffer)
    {
        ((unsigned int**)pNextBuffer)[mnOffsetToStorePrev] = NULL;
    }

    return pReturn;
}

void DOGMA_PoolManager::AddFreeBlockBySize(void* pBlock, size_t nSize)
{
    unsigned int* pNewHead = (unsigned int*)pBlock;
    unsigned int* pOldHead = mpaFirstFreeBySize[nSize / kSizeStep];
    mnItemsFreed++;
    mpaFirstFreeBySize[nSize / kSizeStep] = pNewHead;
    ((unsigned int**)pNewHead)[mnOffsetToStoreNext] = pOldHead;

    if (mbStoreFreeBlockSize)
    {
        pNewHead[mnOffsetToStoreSize] = nSize;
    }
    if (mbDoublyLinkFreeList)
    {
        if (pOldHead)
        {
            ((unsigned int**)pOldHead)[mnOffsetToStorePrev] = pNewHead;
        }
        ((unsigned int**)pNewHead)[mnOffsetToStorePrev] = NULL;
    }
}

size_t DOGMA_PoolManager::ToNextValidSize(size_t nSize)
{
    if (nSize & (kSizeStep - 1))
    {
        nSize &= ~(kSizeStep - 1);
        nSize += kSizeStep;
    }

    if (nSize < mnMinimumAllocationSize)
    {
        nSize = mnMinimumAllocationSize;
    }

    return nSize;
}

size_t DOGMA_PoolManager::GetBytesUsed() const
{
    size_t nBytesUsed = 0;
    _DOGMA_MemPool* pPool = mpFirstPool;
    do
    {
        nBytesUsed += pPool->GetBytesUsed();
        pPool = pPool->GetNextPool();
    } while (pPool);

    return nBytesUsed;
}
