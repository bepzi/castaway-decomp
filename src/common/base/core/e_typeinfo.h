#ifndef COMMON_BASE_CORE_E_TYPEINFO_H
#define COMMON_BASE_CORE_E_TYPEINFO_H

#include "common/base/core/e_checksum.h"

class EStorable;

class ETypeInfo
{
public:
    ETypeInfo* Register(EStorable* (*pfnNew)(void),
                        void (*pfnConstruct)(void*),
                        void (*pfnDestruct)(void*),
                        unsigned short version,
                        const char* name,
                        ETypeInfo* pBaseClass);
    static unsigned int ComputeKey(const char* name) { return EChecksum::Compute(name); }
    void Insert();
    static ETypeInfo* Find(unsigned int key);
    bool IsDerivedFrom(ETypeInfo* pType);

    EStorable* (*m_pfnNew)(void);
    void (*m_pfnConstruct)(void*);
    void (*m_pfnDestruct)(void*);
    const char* m_name;
    unsigned int m_key;
    unsigned short m_version;
    unsigned short m_readVersion;
    ETypeInfo* m_pBaseClass;
    ETypeInfo* m_pTreeLeft;
    ETypeInfo* m_pTreeRight;
    ETypeInfo* m_pListNext;

    static ETypeInfo* m_pTreeHead;
    static ETypeInfo* m_pListHead;
    static int m_count;
};

#endif
