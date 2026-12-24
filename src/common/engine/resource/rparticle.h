#ifndef COMMON_ENGINE_RESOURCE_RPARTICLE_H
#define COMMON_ENGINE_RESOURCE_RPARTICLE_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/particleman.h"

class EFile;
class EResource;
class ETypeInfo;

class RParticle : public EResource
{
public:
    static const int kMaxResources = 8;

public:
    E_DECLARE_INSTANCE_TYPE(RParticle, EResource);
    virtual ~RParticle();
    void* operator new(size_t size) { return _particleman.Alloc(size, 8); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { _particleman.Free(p); }
    virtual void Refresh(EFile* pFile);
    virtual void DelRefSubResources();
    virtual void AddRefSubResources();
    virtual bool TryIncrementSubResources();
    RParticle();
    void Deallocate();
    void Load(EFile* pFile, unsigned int);

protected:
    void* m_pData;
    int m_iResource;
    EResource* m_pResource[kMaxResources];
};

#endif
