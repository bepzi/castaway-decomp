#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTINTEGER_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTINTEGER_H

#include <stddef.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"

#include "target/external/apt/include/apt/AptValue/AptValue.h"

class AptInteger : public AptValueNoGC
{
public:
    virtual void ForceDelete();
    virtual void DeleteThis();
    virtual ~AptInteger() {}
    static AptInteger* Create(int nValue);
    AptInteger(int nValue);
    int GetInt() const;
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void* operator new[](size_t nSize) { return AptNonGCAllocSaveSize(nSize); }
    void operator delete[](void* p) { AptNonGCFreeSavedSize(p); }
    static void ClearPool();
    void Destroy();

    static AptInteger* spFirstFree;

private:
    union
    {
        int mnValue;
        AptInteger* mpNextFree;
    };
};

#endif
