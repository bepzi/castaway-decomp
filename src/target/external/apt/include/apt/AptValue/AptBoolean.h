#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTBOOLEAN_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTBOOLEAN_H

#include <stddef.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"

#include "target/external/apt/include/apt/AptValue/AptValue.h"

class AptBoolean : public AptValueNoGC
{
public:
    virtual void ForceDelete();
    virtual void DeleteThis();
    virtual ~AptBoolean() {}
    static AptBoolean* Create(bool bValue);
    AptBoolean(bool bValue);
    bool GetBool() const;
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void* operator new[](size_t nSize) { return AptNonGCAllocSaveSize(nSize); }
    void operator delete[](void* p) { AptNonGCFreeSavedSize(p); }
    static void ClearPool();
    void Destroy();

    static AptBoolean* spFirstFree;

private:
    union
    {
        bool mbValue;
        AptBoolean* mpNextFree;
    };
};

#endif
