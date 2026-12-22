#include "target/external/apt/include/apt/AptValueGCAllocator.h"
#include "target/external/apt/include/apt/DogmaAllocator.h"
#include "target/external/apt/source/Apt/AptValue/AptValue_enums.h"
#include "target/external/apt/source/Apt/_Apt.h"

unsigned char AptValueGC_PoolManager::snOffsetToStoreNext;
unsigned char AptValueGC_PoolManager::snOffsetToStoreSize;
unsigned char AptValueGC_PoolManager::snOffsetToStorePrev;
unsigned char AptValueGC_PoolManager::snMinAllocation;
unsigned int AptValueGC_PoolManager::snMaxAllocation;

AptValueGC* AptValueGC_PoolManager::AllocateAptValueGC(size_t nSize)
{
    _AptValueGC_MemItem* pItem = (_AptValueGC_MemItem*)Allocate(nSize);
    pItem->SetIsAllocated(snOffsetToStoreSize, true);
    return (AptValueGC*)pItem;
}

void AptValueGC_PoolManager::DeallocateAptValueGC(AptValueGC* pValue, size_t nSize)
{
    if (Deallocate(pValue, nSize))
    {
        ((_AptValueGC_MemItem*)pValue)->SetIsAllocated(snOffsetToStoreSize, false);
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

    snOffsetToStoreNext = 0;
    snOffsetToStoreSize = 4;
    snOffsetToStorePrev = 8;

    unsigned int minSizeSoFar = 1000000;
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
    if (minSizeSoFar < 12)
    {
        minSizeSoFar = 12;
    }
    snMinAllocation = minSizeSoFar;
}
