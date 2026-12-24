#ifndef COMMON_ENGINE_RESOURCE_E_RBINARY_H
#define COMMON_ENGINE_RESOURCE_E_RBINARY_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_binaryman.h"

class EFile;
class ETypeInfo;

class ERBinary : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(ERBinary, EResource);
    virtual ~ERBinary();
    void* GetData() { return m_pData; }
    unsigned int GetDataSize() { return m_dataSize; }
    ERBinary();
    void Deallocate();
    void Load(EFile* pFile, unsigned int);

protected:
    void* m_pData;
    unsigned int m_dataSize;
};

#endif
