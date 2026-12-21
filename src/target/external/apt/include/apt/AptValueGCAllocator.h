#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUEGCALLOCATOR_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUEGCALLOCATOR_H

#include <stddef.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"
#include "target/external/apt/source/Apt/AptUserFunctions.h"

class AptValue;
class AptValueGC;

class AptValueGC_PoolManager : public DOGMA_PoolManager
{
public:
    void* operator new(size_t nSize) { return gAptFuncs.pfnMemAlloc(nSize); }
    void operator delete(void* p, size_t nSize) { gAptFuncs.pfnMemFreeSize(p, nSize); }
    AptValueGC_PoolManager(unsigned int mainPoolSizeBytes, unsigned int overflowPoolSizeBytes)
        : DOGMA_PoolManager(mainPoolSizeBytes,
                            overflowPoolSizeBytes,
                            snMinAllocation,
                            snMaxAllocation,
                            snOffsetToStoreNext,
                            true,
                            snOffsetToStoreSize,
                            false,
                            snOffsetToStorePrev,
                            true)
    {
    }
    AptValueGC* AllocateAptValueGC(size_t nSize);
    void DeallocateAptValueGC(AptValueGC* pValue, size_t nSize);
    AptValue* GetNextAptValue(const AptValue* pPrevious);
    AptValue* GetFirstAptValue();
    static void StaticInitialize();

public:
    static unsigned char snOffsetToStoreNext;
    static unsigned char snOffsetToStoreSize;
    static unsigned char snOffsetToStorePrev;
    static unsigned char snMinAllocation;
    static unsigned int snMaxAllocation;
};

struct _AptValueGC_MemItem
{
    bool IsAllocated(unsigned int nOffsetToSize)
    {
        if (nOffsetToSize == 4)
        {
            return Type1.bIsAllocated;
        }
        else if (nOffsetToSize == 0)
        {
            return Type2.bIsAllocated;
        }
        return false;
    }
    void SetIsAllocated(unsigned int nOffsetToSize, bool bAllocated)
    {
        if (nOffsetToSize == 4)
        {
            Type1.bIsAllocated = bAllocated;
        }
        else if (nOffsetToSize == 0)
        {
            Type2.bIsAllocated = bAllocated;
        }
    }
    unsigned int GetSize(unsigned int nOffsetToSize)
    {
        if (nOffsetToSize == 4)
        {
            return Type1.nSize;
        }
        else if (nOffsetToSize == 0)
        {
            return Type2.nSize;
        }
        return 0;
    }

    union
    {
        struct
        {
            _AptValueGC_MemItem* pNextItem;
            unsigned int bIsAllocated : 1;
            unsigned int nSize : 31;
            _AptValueGC_MemItem* pPrevItem;
        } Type1;
        struct
        {
            unsigned int bIsAllocated : 1;
            unsigned int nSize : 31;
            _AptValueGC_MemItem* pNextItem;
            _AptValueGC_MemItem* pPrevItem;
        } Type2;
    };
};

#endif
