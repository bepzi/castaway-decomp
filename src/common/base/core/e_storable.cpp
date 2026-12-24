#include "common/base/core/e_storable.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_vec3.h"

E_IMPLEMENT_TYPE(EStorable, 0);

EStorable* EStorable::CreateCopy() const
{
    unsigned char* pData;
    {
        EMemoryWriteStream writeStream;
        writeStream << (EStorable*)this;
        pData = writeStream.CopyData();
    }

    EStorable* pNewDataStructure;
    {
        // POTENTIAL RETAIL BUG: pData can be NULL
        EMemoryReadStream readStream(pData);
        readStream >> pNewDataStructure;
    }
    MainHeap()->Free(pData);
    return pNewDataStructure;
}

EStorable* EStorable::CreateNew() const
{
    if (this)
    {
        return GetTypeInfo()->m_pfnNew();
    }
    return NULL;
}

bool EStorable::IsExactType(ETypeInfo* pType) const
{
    if (this)
    {
        return GetTypeInfo() == pType;
    }
    return false;
}

inline bool EStorable::IsDerivedFrom(ETypeInfo* pType) const
{
    if (this)
    {
        return GetTypeInfo()->IsDerivedFrom(pType);
    }
    return false;
}

EStorable* EStorable::DynamicCast(ETypeInfo* pType)
{
    if (this)
    {
        if (IsDerivedFrom(pType))
        {
            return this;
        }
        return NULL;
    }
    return NULL;
}
