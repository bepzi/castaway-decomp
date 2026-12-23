#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APTSHAREDPTR_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APTSHAREDPTR_H

#include <stddef.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"

struct AptFile;
struct AptLinkerThingy;
int AptSharedPtrIncRef(AptFile* p);
int AptSharedPtrDecRef(AptFile* p);
void AptSharedPtrDelete(AptFile* p);
int AptSharedPtrIncRef(AptLinkerThingy* p);
int AptSharedPtrDecRef(AptLinkerThingy* p);
void AptSharedPtrDelete(AptLinkerThingy* p);

template <class T>
class AptSharedPtr
{
public:
    AptSharedPtr(T* p = 0) : pData(p)
    {
        if (p)
        {
            AptSharedPtrIncRef(p);
        }
    }
    AptSharedPtr(const AptSharedPtr& other) : pData(other.pData)
    {
        if (pData)
        {
            AptSharedPtrIncRef(pData);
        }
    }
    ~AptSharedPtr() { Dispose(); }

    AptSharedPtr& operator=(const AptSharedPtr& r)
    {
        if (&r == this)
        {
            return *this;
        }
        Dispose();
        pData = r.pData;
        if (pData)
        {
            AptSharedPtrIncRef(pData);
        }
        return *this;
    }

    T* operator->() const { return pData; }
    T* Get() const { return pData; }
    operator bool() const { return pData != 0; }
    bool operator!() const { return pData == 0; }
    void Dispose()
    {
        if (pData && AptSharedPtrDecRef(pData) == 0)
        {
            AptSharedPtrDelete(pData);
        }
    }
    void* operator new[](size_t nSize) { return AptNonGCAllocSaveSize(nSize); }
    void operator delete[](void* p) { AptNonGCFreeSavedSize(p); }
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }

    T* pData;
};

template <class T, class U>
inline bool operator==(const AptSharedPtr<T>& a, const AptSharedPtr<U>& b)
{ return a.Get() == b.Get(); }

template <class T>
inline bool operator==(const AptSharedPtr<T>& p, int b)
{ return p.Get() == (T*)b; }

template <class T>
inline bool operator!=(const AptSharedPtr<T>& p, int b)
{ return p.Get() != (T*)b; }

#endif
