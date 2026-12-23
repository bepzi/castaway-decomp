#ifndef COMMON_ENGINE_RESOURCE_E_RAUDIOSTREAM_H
#define COMMON_ENGINE_RESOURCE_E_RAUDIOSTREAM_H

#include "common/engine/resource/e_resource.h"

class EFile;

class ERAudioStream : public EResource
{
public:
    ERAudioStream(EFile* pFile, unsigned int startOffset, unsigned int endOffset)
        : m_pFile(pFile), m_uStartOffset(startOffset), m_uEndOffset(endOffset)
    {
    }
    virtual ~ERAudioStream() {}
    void operator delete(void* p) { MainHeap()->Free(p); }

    EFile* const m_pFile;
    unsigned int m_uStartOffset;
    unsigned int m_uEndOffset;
};

#endif
