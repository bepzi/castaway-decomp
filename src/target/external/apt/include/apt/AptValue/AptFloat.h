#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTFLOAT_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTFLOAT_H

#include <stddef.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"

#include "target/external/apt/include/apt/AptValue/AptValue.h"

class AptFloat : public AptValueNoGC
{
public:
    virtual void ForceDelete();
    virtual void DeleteThis();
    virtual ~AptFloat() {}
    static AptFloat* Create(float fValue);
    AptFloat(float fValue);
    float GetFloat() const;
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    void* operator new[](size_t nSize) { return AptNonGCAllocSaveSize(nSize); }
    void operator delete[](void* p) { AptNonGCFreeSavedSize(p); }
    static void ClearPool();
    void Destroy();

    static AptFloat* spFirstFree;

private:
    union
    {
        float mfValue;
        AptFloat* mpNextFree;
    };
};

#endif
