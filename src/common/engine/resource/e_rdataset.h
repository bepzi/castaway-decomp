#ifndef COMMON_ENGINE_RESOURCE_E_RDATASET_H
#define COMMON_ENGINE_RESOURCE_E_RDATASET_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_datasetman.h"

class EFile;
class EResource;
class EResourceManager;
class ETypeInfo;

class ERDataset : public EResource
{
public:
    struct ResourceInfo;
    struct ResourceInfo
    {
        unsigned int m_id;
        EResourceManager* m_manager;
        EResource* m_resource;
    };

    E_DECLARE_INSTANCE_TYPE(ERDataset, EResource);
    virtual ~ERDataset();
    virtual void Load(EFile& pFile) {}
    virtual void DelRefSubResources();
    virtual void AddRefSubResources();
    virtual bool TryIncrementSubResources();
    ERDataset();
    void Deallocate();
    void Load(EFile* pFile,
              unsigned int uLength,
              bool (*pFilterCheckCB)(unsigned int, unsigned int, void*, int),
              void* pFilterUserData,
              int meta);

protected:
    eastl::vector<ERDataset::ResourceInfo, eastl::allocator> m_resourceList;
};

#endif
