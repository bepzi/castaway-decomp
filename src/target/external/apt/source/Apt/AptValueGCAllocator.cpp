#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt.inl"

unsigned char AptValueGC_PoolManager::snOffsetToStoreNext;
unsigned char AptValueGC_PoolManager::snOffsetToStoreSize;
unsigned char AptValueGC_PoolManager::snOffsetToStorePrev;
unsigned char AptValueGC_PoolManager::snMinAllocation;
unsigned int AptValueGC_PoolManager::snMaxAllocation;

static const unsigned int kFreeItemPrevOffset = 2 * sizeof(unsigned int);
static const unsigned int kFreeItemSize = 3 * sizeof(unsigned int);
static const unsigned int kNoSizeYet = 1000000;

AptValueGC* AptValueGC_PoolManager::AllocateAptValueGC(size_t nSize)
{
    AptValueGC* pValue = (AptValueGC*)Allocate(nSize);
    ((_AptValueGC_MemItem*)pValue)->SetIsAllocated(snOffsetToStoreSize, true);
    return pValue;
}

void AptValueGC_PoolManager::DeallocateAptValueGC(AptValueGC* pValue, size_t nSize)
{
    _AptValueGC_MemItem* pItem = (_AptValueGC_MemItem*)pValue;
    if (Deallocate(pItem, nSize))
    {
        pItem->SetIsAllocated(snOffsetToStoreSize, false);
    }
}

AptValue* AptValueGC_PoolManager::GetNextAptValue(const AptValue* pPrevious)
{
    _DOGMA_MemPool* pPool = mpFirstPool;
    while (!pPool->PtrIsInThisPool(pPrevious) && (pPool = pPool->GetNextPool()) != NULL) {}
    if (!pPool)
    {
        return (AptValue*)GetNextOutsideAllocation(pPrevious);
    }

    _AptValueGC_MemItem* pItem = (_AptValueGC_MemItem*)pPrevious;
    unsigned int nItemSize;
    if (pItem->IsAllocated(snOffsetToStoreSize))
    {
        nItemSize = AptGetSizeOfAptValue((const AptValue*)pItem);
    }
    else
    {
        nItemSize = pItem->GetSize(snOffsetToStoreSize);
    }
    pItem = (_AptValueGC_MemItem*)((char*)pItem + nItemSize);

    if (!pPool->PtrIsInThisPool(pItem) && (pPool = pPool->GetNextPool()) != NULL)
    {
        pItem = (_AptValueGC_MemItem*)pPool->GetFirstItem();
    }

    while (pPool)
    {
        while (pPool->PtrIsInThisPool(pItem))
        {
            if (pItem->IsAllocated(snOffsetToStoreSize))
            {
                return (AptValue*)pItem;
            }
            unsigned int nItemSize = pItem->GetSize(snOffsetToStoreSize);
            pItem = (_AptValueGC_MemItem*)((char*)pItem + nItemSize);
        }

        pPool = pPool->GetNextPool();
        pItem = (_AptValueGC_MemItem*)pPool->GetFirstItem();
    }

    return (AptValue*)GetFirstOutsideAllocation();
}

AptValue* AptValueGC_PoolManager::GetFirstAptValue()
{
    _DOGMA_MemPool* pPool = mpFirstPool;
    do
    {
        _AptValueGC_MemItem* pItem = (_AptValueGC_MemItem*)pPool->GetFirstItem();
        while (pPool->PtrIsInThisPool(pItem))
        {
            if (pItem->IsAllocated(snOffsetToStoreSize))
            {
                return (AptValue*)pItem;
            }
            unsigned int nItemSize = pItem->GetSize(snOffsetToStoreSize);
            pItem = (_AptValueGC_MemItem*)((char*)pItem + nItemSize);
        }
    } while ((pPool = pPool->GetNextPool()) != NULL);

    return NULL;
}

void AptValueGC_PoolManager::StaticInitialize()
{
    unsigned int maxSizeSoFar;

    // A free item has its size where an AptValue has mbIsAllocated.
    snOffsetToStoreNext = offsetof(AptValue, mnValueData) == 0 ? 4 : 0;
    snOffsetToStoreSize = offsetof(AptValue, mnValueData);
    snOffsetToStorePrev = kFreeItemPrevOffset;

    unsigned int minSizeSoFar = kNoSizeYet;
    maxSizeSoFar = 0;
    for (int i = 1; i < AptVFT_NumVFTs; i++)
    {
        if (AptValueSizesByVType[i] > maxSizeSoFar)
        {
            maxSizeSoFar = AptValueSizesByVType[i];
        }
        if (AptValueSizesByVType[i] < minSizeSoFar)
        {
            minSizeSoFar = AptValueSizesByVType[i];
        }
    }

    snMaxAllocation = 0;
    if (minSizeSoFar < kFreeItemSize)
    {
        minSizeSoFar = kFreeItemSize;
    }
    snMinAllocation = minSizeSoFar;
}
