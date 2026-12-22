#include "common/base/core/e_typeinfo.h"

ETypeInfo* ETypeInfo::m_pTreeHead;
ETypeInfo* ETypeInfo::m_pListHead;
int ETypeInfo::m_count;
bool _enable_trace_log;

ETypeInfo* ETypeInfo::Register(EStorable* (*pfnNew)(void),
                               void (*pfnConstruct)(void*),
                               void (*pfnDestruct)(void*),
                               unsigned short version,
                               const char* name,
                               ETypeInfo* pBaseClass)
{
    m_pfnNew = pfnNew;
    m_pfnConstruct = pfnConstruct;
    m_pfnDestruct = pfnDestruct;
    m_name = name;
    m_key = EChecksum::Compute(name);
    m_version = version;
    m_readVersion = 0xFFFF;
    m_pBaseClass = (pBaseClass == this) ? NULL : pBaseClass;
    m_count++;
    Insert();
    return this;
}

void ETypeInfo::Insert()
{
    m_pListNext = m_pListHead;
    m_pListHead = this;

    ETypeInfo* pLast = NULL;
    ETypeInfo* pType = m_pTreeHead;
    while (pType)
    {
        if (pType->m_key == m_key)
        {
            return;
        }

        pLast = pType;
        if (m_key < pType->m_key)
        {
            pType = pType->m_pTreeLeft;
        }
        else
        {
            pType = pType->m_pTreeRight;
        }
    }

    if (pLast)
    {
        if (m_key < pLast->m_key)
        {
            pLast->m_pTreeLeft = this;
        }
        else
        {
            pLast->m_pTreeRight = this;
        }
    }
    else
    {
        m_pTreeHead = this;
    }

    m_pTreeRight = NULL;
    m_pTreeLeft = NULL;
}

ETypeInfo* ETypeInfo::Find(unsigned int key)
{
    ETypeInfo* pType = m_pTreeHead;
    while (pType)
    {
        if (key < pType->m_key)
        {
            pType = pType->m_pTreeLeft;
        }
        else if (key > pType->m_key)
        {
            pType = pType->m_pTreeRight;
        }
        else
        {
            break;
        }
    }
    return pType;
}

bool ETypeInfo::IsDerivedFrom(ETypeInfo* pType)
{
    ETypeInfo* pCompareType = this;
    do
    {
        if (pCompareType == pType)
        {
            return true;
        }
        pCompareType = pCompareType->m_pBaseClass;
    } while (pCompareType);
    return false;
}
