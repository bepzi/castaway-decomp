#ifndef COMMON_ENGINE_RESOURCE_E_RESOURCE_H
#define COMMON_ENGINE_RESOURCE_E_RESOURCE_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/engine/manager/e_resourceman.h"
#include "common/base/core/e_storable.h"
#include "common/base/e_standard_heap.h"

class EFile;
class EResPrefetch;
class EResourceManager;
class EStream;
class ETypeInfo;

class EResource : public EStorable
{
private:
    friend class FreeResourceManager;
    friend class EResourceMap;
    friend class EResourceManager;

public:
    E_DECLARE_TYPE(EResource, EStorable);
    virtual ~EResource();
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Load(EFile& s);
    virtual bool IsSafeToDelete() { return true; }
    void* operator new(size_t size) { return MainHeap()->MallocWrapper(size, 0); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { MainHeap()->Free(p); }
    virtual void Init() {}
    virtual void Refresh(EFile*) {}
    virtual void DelRefSubResources() {}
    virtual void AddRefSubResources() {}
    virtual bool TryIncrementSubResources() { return true; }
    virtual void DetachClone() {}
    bool IsManaged() const { return m_pManager != NULL; }
    unsigned int GetResId() const { return m_resId; }
    void SetResId(unsigned int id) { m_resId = id; }
    int GetNumRefs() const { return m_nRefs; }
    bool IsReferenced() const { return GetNumRefs() != 0; }
    void SetResSize(unsigned int size) { m_size = size; }
    unsigned int GetResSize() const { return m_size; }
    const char* GetResName() const { return "N/A"; }
    void SetResName(const char*) {}
    EResource();
    void DelRef();
    void Detach();
    void AddRef();

protected:
    EResourceManager* m_pManager;

private:
    unsigned int m_resId;
    volatile signed short m_nRefs;

protected:
    volatile signed short m_loadingCount;

private:
    unsigned int m_size : 24;
    unsigned int m_loadable : 1;
    unsigned int m_flags : 7;
};

extern EResPrefetch _resPrefetch;

#endif
