#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_DOGMAALLOCATOR_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_DOGMAALLOCATOR_H
#include <stddef.h>

struct _DOGMA_MemPool;

class DOGMA_PoolManager
{
public:
    struct _OutsideAllocationT;
    struct _OutsideAllocationT
    {
        void* GetReturnedPointer() { return returnedMemory; }
        static size_t GetStructOverHead() { return 8; }
        static DOGMA_PoolManager::_OutsideAllocationT* GetStructPointerFromReturnedPointer(const void* pReturned)
        { return (DOGMA_PoolManager::_OutsideAllocationT*)((char*)pReturned - GetStructOverHead()); }

        DOGMA_PoolManager::_OutsideAllocationT* pNext;
        DOGMA_PoolManager::_OutsideAllocationT* pPrev;

    private:
        unsigned char returnedMemory[1];
    };

    void* operator new(size_t nSize);
    void operator delete(void* p, size_t nSize);
    DOGMA_PoolManager(size_t mainPoolSizeBytes,
                      size_t overflowPoolSizeBytes,
                      size_t,
                      size_t maxSizeAllocation,
                      unsigned char nOffsetToStoreNextInFreeItem,
                      bool bStoreFreeBlockSize,
                      unsigned char nOffsetToStoreSizeInFreeItem,
                      bool bDoublyLinkFreeList,
                      unsigned char nOffsetToStorePrevInFreeItem,
                      bool bTrackOusideAllocations);
    ~DOGMA_PoolManager();
    void* GetFirstOutsideAllocation();
    void* GetNextOutsideAllocation(const void* pPrevious);
    void* Allocate(size_t nAllocatedSize);
    bool Deallocate(void* pNowFree, size_t nAllocatedSize);
    void* ConsumeFreeBlockBySize(size_t nSize);
    void AddFreeBlockBySize(void* pBlock, size_t nSize);
    size_t ToNextValidSize(size_t nSize);
    bool HasFreeBlockBySize(size_t nSize) { return mpaFirstFreeBySize[nSize / 4] != NULL; }

protected:
    unsigned int** mpaFirstFreeBySize;
    _DOGMA_MemPool* mpFirstPool;
    size_t mnOverflowPoolSize;
    size_t mnMaxSizeAllocation;
    unsigned int mnOffsetToStoreNext : 8;
    unsigned int mnOffsetToStoreSize : 8;
    unsigned int mnOffsetToStorePrev : 8;
    unsigned int mnMinimumAllocationSize : 4;
    unsigned int mbStoreFreeBlockSize : 1;
    unsigned int mbDoublyLinkFreeList : 1;
    unsigned int mbTrackOutsideAllocations : 1;
    DOGMA_PoolManager::_OutsideAllocationT* mpFirstOutSideAllocation;

public:
    unsigned int mnItemsAllocated;
    unsigned int mnItemsFreed;
};

struct _DOGMA_MemPool
{
    void SetupPool(_DOGMA_MemPool* pNextPool, size_t nPoolSize)
    {
        mpNextPool = pNextPool;
        mnPoolSize = nPoolSize - 15;
        mnPoolFree = nPoolSize - 15;
    }
    _DOGMA_MemPool* GetNextPool() const { return mpNextPool; }
    bool CanFitBytes(size_t nBytes) const { return nBytes <= mnPoolFree; }

    void* ConsumeBytes(size_t nBytes)
    {
        size_t mOldFree = mnPoolFree;
        mnPoolFree = mOldFree - nBytes;
        return &mPoolStart + (mnPoolSize - mOldFree);
    }

    void* GetFirstItem() { return &mPoolStart; }

    bool PtrIsInThisPool(const void* p) const
    {
        if (p >= &mPoolStart && p < &mPoolStart + (mnPoolSize - mnPoolFree))
        {
            return true;
        }
        return false;
    }

protected:
    _DOGMA_MemPool* mpNextPool;
    size_t mnPoolSize;
    size_t mnPoolFree;
    unsigned char mPoolStart;
};

#endif
