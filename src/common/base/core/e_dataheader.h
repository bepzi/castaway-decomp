#ifndef COMMON_BASE_CORE_E_DATAHEADER_H
#define COMMON_BASE_CORE_E_DATAHEADER_H

#include "common/base/e_standard_heap.h"

class EFile;

class EDataHeader
{
public:
    EDataHeader();
    ~EDataHeader();
    void Clear();
    bool Read(EFile& f, unsigned int signature, unsigned int minVersion, unsigned int maxVersion);
    char* GetName();

private:
    char* m_name;

public:
    unsigned int m_nVersion;
    unsigned int m_nSignature;
    unsigned int m_reserved;
    unsigned int m_nSize;
};

#endif
