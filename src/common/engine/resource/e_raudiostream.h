#ifndef COMMON_ENGINE_RESOURCE_E_RAUDIOSTREAM_H
#define COMMON_ENGINE_RESOURCE_E_RAUDIOSTREAM_H

#include "common/engine/resource/e_resource.h"

class EFile;

class ERAudioStream : public EResource
{
public:
    ERAudioStream(EFile* pFile, unsigned int start, unsigned int length)
        : m_pFile(pFile), m_uStartOffset(start), m_uEndOffset(start + length - 1)
    {
    }
    virtual ~ERAudioStream() {}

    EFile* const m_pFile;
    unsigned int m_uStartOffset;
    unsigned int m_uEndOffset;
};

#endif
