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
        unsigned char* p = (unsigned char*)MainHeap()->MallocWrapper(writeStream.GetPos(), 0);
        pData = p;
        if (p)
        {
            for (unsigned int i = 0; i < writeStream.GetPos(); i++)
            {
                *p++ = writeStream[i];
            }
        }
    }

    EStorable* pNewDataStructure;
    // POTENTIAL RETAIL BUG: pData can be NULL
    EMemoryReadStream readStream(pData);
    readStream >> pNewDataStructure;
    MainHeap()->Free(pData);
    return pNewDataStructure;
}

bool EStorable::IsExactType(ETypeInfo* pType) const { return this ? GetTypeInfo() == pType : false; }

EStorable* EStorable::DynamicCast(ETypeInfo* pType)
{
    if (this)
    {
        bool b;
        if (this)
        {
            b = GetTypeInfo()->IsDerivedFrom(pType);
        }
        else
        {
            b = false;
        }

        if (b)
        {
            return this;
        }
        return NULL;
    }
    return NULL;
}
